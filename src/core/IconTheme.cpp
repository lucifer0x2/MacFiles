#include "IconTheme.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutexLocker>
#include <QSet>

#include <algorithm>
#include <climits>
#include <cstdlib>

namespace core {

namespace {

constexpr qint64 kMaxIndexSize = 1024 * 1024;
const QString kIndexFile = QStringLiteral("index.theme");
const QString kHicolor = QStringLiteral("hicolor");

using Group = QHash<QString, QString>;

// Desktop-entry style: `[Group]` headers, `Key=Value` lines, `#` comments.
// Localized keys (`Name[de]`) are skipped; the plain key is what is shown.
QHash<QString, Group> parseGroups(const QByteArray &text)
{
    QHash<QString, Group> groups;
    QString current;
    const QList<QByteArray> lines = text.split('\n');
    for (const QByteArray &raw : lines) {
        const QString line = QString::fromUtf8(raw).trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
            continue;
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            current = line.mid(1, line.size() - 2).trimmed();
            groups[current]; // a group with no keys still exists
            continue;
        }
        const qsizetype equals = line.indexOf(QLatin1Char('='));
        if (equals <= 0 || current.isEmpty())
            continue;
        const QString key = line.left(equals).trimmed();
        if (key.contains(QLatin1Char('[')))
            continue;
        groups[current].insert(key, line.mid(equals + 1).trimmed());
    }
    return groups;
}

QStringList splitList(const QString &value)
{
    QStringList items;
    const QStringList parts = value.split(QLatin1Char(','));
    for (const QString &part : parts) {
        const QString item = part.trimmed();
        if (!item.isEmpty() && !items.contains(item))
            items.append(item);
    }
    return items;
}

int intValue(const Group &group, const QString &key, int fallback)
{
    bool ok = false;
    const int value = group.value(key).toInt(&ok);
    return ok ? value : fallback;
}

std::optional<IconDirectory> directoryFrom(const QString &path, const Group &group)
{
    IconDirectory dir;
    dir.path = path;
    dir.size = intValue(group, QStringLiteral("Size"), 0);
    if (dir.size <= 0)
        return std::nullopt;
    dir.scale = std::max(1, intValue(group, QStringLiteral("Scale"), 1));
    dir.minSize = intValue(group, QStringLiteral("MinSize"), dir.size);
    dir.maxSize = intValue(group, QStringLiteral("MaxSize"), dir.size);
    dir.threshold = intValue(group, QStringLiteral("Threshold"), 2);
    const QString type = group.value(QStringLiteral("Type"));
    if (type.compare(QLatin1String("Fixed"), Qt::CaseInsensitive) == 0)
        dir.type = IconDirectory::Type::Fixed;
    else if (type.compare(QLatin1String("Scalable"), Qt::CaseInsensitive) == 0)
        dir.type = IconDirectory::Type::Scalable;
    return dir;
}

} // namespace

bool IconDirectory::matchesSize(int iconSize, int iconScale) const
{
    if (scale != iconScale)
        return false;
    switch (type) {
    case Type::Fixed:
        return size == iconSize;
    case Type::Scalable:
        return minSize <= iconSize && iconSize <= maxSize;
    case Type::Threshold:
        return size - threshold <= iconSize && iconSize <= size + threshold;
    }
    return false;
}

int IconDirectory::sizeDistance(int iconSize, int iconScale) const
{
    const int wanted = iconSize * iconScale;
    switch (type) {
    case Type::Fixed:
        return std::abs(size * scale - wanted);
    case Type::Scalable:
        if (wanted < minSize * scale)
            return minSize * scale - wanted;
        if (wanted > maxSize * scale)
            return wanted - maxSize * scale;
        return 0;
    case Type::Threshold:
        if (wanted < (size - threshold) * scale)
            return minSize * scale - wanted;
        if (wanted > (size + threshold) * scale)
            return wanted - maxSize * scale;
        return 0;
    }
    return INT_MAX;
}

std::optional<IconThemeIndex> parseIconThemeIndex(const QByteArray &text, const QString &id, QString *problem)
{
    const QHash<QString, Group> groups = parseGroups(text);
    const auto fail = [problem](const QString &reason) -> std::optional<IconThemeIndex> {
        if (problem)
            *problem = reason;
        return std::nullopt;
    };
    if (!groups.contains(QStringLiteral("Icon Theme")))
        return fail(QStringLiteral("no [Icon Theme] group"));

    const Group &main = groups.value(QStringLiteral("Icon Theme"));
    IconThemeIndex theme;
    theme.id = id;
    theme.name = main.value(QStringLiteral("Name"), id);
    if (theme.name.isEmpty())
        theme.name = id;
    theme.comment = main.value(QStringLiteral("Comment"));
    theme.inherits = splitList(main.value(QStringLiteral("Inherits")));
    theme.inherits.removeAll(id);
    theme.hidden = main.value(QStringLiteral("Hidden")).compare(QLatin1String("true"), Qt::CaseInsensitive) == 0;

    QStringList paths = splitList(main.value(QStringLiteral("Directories")));
    for (const QString &scaled : splitList(main.value(QStringLiteral("ScaledDirectories")))) {
        if (!paths.contains(scaled))
            paths.append(scaled);
    }
    for (const QString &path : paths) {
        if (const auto dir = directoryFrom(path, groups.value(path)))
            theme.directories.append(*dir);
    }
    if (theme.directories.isEmpty() && theme.inherits.isEmpty())
        return fail(QStringLiteral("no icon directories"));
    return theme;
}

IconThemeLibrary::IconThemeLibrary(const QString &baseDirectory) : m_base(baseDirectory) {}

void IconThemeLibrary::rescan(QStringList *problems)
{
    QHash<QString, IconThemeIndex> themes;
    const QDir base(m_base);
    const QStringList folders = base.exists() ? base.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name) : QStringList();
    for (const QString &folder : folders) {
        const QFileInfo index(base.filePath(folder + QLatin1Char('/') + kIndexFile));
        QString problem;
        if (!index.isFile()) {
            problem = QStringLiteral("no index.theme");
        } else if (index.size() > kMaxIndexSize) {
            problem = QStringLiteral("index.theme is larger than 1 MB");
        } else {
            QFile file(index.absoluteFilePath());
            if (!file.open(QIODevice::ReadOnly)) {
                problem = QStringLiteral("index.theme cannot be read");
            } else if (const auto theme = parseIconThemeIndex(file.readAll(), folder, &problem)) {
                themes.insert(folder, *theme);
                continue;
            }
        }
        if (problems)
            problems->append(QStringLiteral("%1: %2, icon theme skipped").arg(folder, problem));
    }

    const QMutexLocker lock(&m_mutex);
    m_themes = themes;
    m_cache.clear();
}

QList<IconThemeIndex> IconThemeLibrary::themes() const
{
    const QMutexLocker lock(&m_mutex);
    QList<IconThemeIndex> list = m_themes.values();
    std::sort(list.begin(), list.end(), [](const IconThemeIndex &a, const IconThemeIndex &b) {
        const int byName = a.name.compare(b.name, Qt::CaseInsensitive);
        return byName != 0 ? byName < 0 : a.id < b.id;
    });
    return list;
}

QString IconThemeLibrary::resolveId(const QString &idOrName) const
{
    const QMutexLocker lock(&m_mutex);
    if (idOrName.isEmpty())
        return {};
    if (m_themes.contains(idOrName))
        return idOrName;
    for (const IconThemeIndex &theme : m_themes) {
        if (theme.id.compare(idOrName, Qt::CaseInsensitive) == 0)
            return theme.id;
    }
    for (const IconThemeIndex &theme : m_themes) {
        if (theme.name.compare(idOrName, Qt::CaseInsensitive) == 0)
            return theme.id;
    }
    return {};
}

QString IconThemeLibrary::lookup(const QString &themeId, const QString &icon, int size, int scale) const
{
    if (themeId.isEmpty() || icon.isEmpty() || icon.contains(QLatin1Char('/')) || size <= 0)
        return {};
    const QMutexLocker lock(&m_mutex);
    const QString key = themeId + QLatin1Char('\n') + icon + QLatin1Char('\n') + QString::number(size)
                        + QLatin1Char('@') + QString::number(scale);
    const auto cached = m_cache.constFind(key);
    if (cached != m_cache.constEnd())
        return *cached;
    QString file = lookupInChain(themeId, icon, size, scale);
    if (file.isEmpty() && themeId != kHicolor && m_themes.contains(kHicolor))
        file = lookupIn(m_themes.value(kHicolor), icon, size, scale);
    m_cache.insert(key, file);
    return file;
}

// The theme, then its parents depth first, each theme once.
QString IconThemeLibrary::lookupInChain(const QString &themeId, const QString &icon, int size, int scale) const
{
    QSet<QString> visited;
    QStringList pending{themeId};
    while (!pending.isEmpty()) {
        const QString id = pending.takeFirst();
        if (visited.contains(id) || !m_themes.contains(id))
            continue;
        visited.insert(id);
        const IconThemeIndex &theme = m_themes[id];
        const QString file = lookupIn(theme, icon, size, scale);
        if (!file.isEmpty())
            return file;
        pending = theme.inherits + pending;
    }
    return {};
}

// The spec's LookupIcon: a directory made for the size, else the closest one.
QString IconThemeLibrary::lookupIn(const IconThemeIndex &theme, const QString &icon, int size, int scale) const
{
    static const QStringList extensions{QStringLiteral(".png"), QStringLiteral(".svg")};
    const QString root = m_base + QLatin1Char('/') + theme.id + QLatin1Char('/');
    const auto fileIn = [&](const IconDirectory &dir) -> QString {
        for (const QString &extension : extensions) {
            const QString path = root + dir.path + QLatin1Char('/') + icon + extension;
            if (QFileInfo(path).isFile())
                return path;
        }
        return {};
    };

    for (const IconDirectory &dir : theme.directories) {
        if (!dir.matchesSize(size, scale))
            continue;
        const QString file = fileIn(dir);
        if (!file.isEmpty())
            return file;
    }
    QString closest;
    int best = INT_MAX;
    for (const IconDirectory &dir : theme.directories) {
        const int distance = dir.sizeDistance(size, scale);
        if (distance >= best)
            continue;
        const QString file = fileIn(dir);
        if (!file.isEmpty()) {
            closest = file;
            best = distance;
        }
    }
    return closest;
}

} // namespace core
