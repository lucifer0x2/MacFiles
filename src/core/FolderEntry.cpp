#include "FolderEntry.h"

#include "FileIcons.h"
#include "Packages.h"

#include <QHash>
#include <QMimeDatabase>
#include <QMutex>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>

namespace core {

namespace {

const QMimeDatabase &database()
{
    static const QMimeDatabase instance;
    return instance;
}

// Names the type database matches by more than their last extension: whole
// names ("Makefile", "CMakeLists.txt"), longer extensions ("*.tar.gz") and
// other patterns ("a_*.txt", "README*"). Such a name can have another type
// than other names with the same extension, so it is never answered from the
// per-extension cache. The check is loose on purpose: a name it flags that
// matches nothing special only costs a full lookup.
class SpecialNames
{
public:
    SpecialNames()
    {
        const QList<QMimeType> types = database().allMimeTypes();
        for (const QMimeType &type : types) {
            const QStringList globs = type.globPatterns();
            for (const QString &glob : globs)
                add(glob.toLower());
        }
    }

    bool matches(const QString &fileName) const
    {
        const QString name = fileName.toLower();
        if (m_names.contains(name))
            return true;
        for (const Pattern &pattern : m_patterns) {
            if (name.size() >= pattern.head.size() + pattern.tail.size() && name.startsWith(pattern.head)
                && name.endsWith(pattern.tail) && containsAll(name, pattern.inner))
                return true;
        }
        return false;
    }

private:
    // The literal parts of a glob, in lower case. `head` and `tail` are empty
    // when the glob starts or ends with a wildcard.
    struct Pattern {
        QString head;
        QString tail;
        QStringList inner;
    };

    static bool isWildcard(QChar c) { return c == QLatin1Char('*') || c == QLatin1Char('?') || c == QLatin1Char('['); }

    static bool containsAll(const QString &name, const QStringList &parts)
    {
        for (const QString &part : parts) {
            if (!name.contains(part))
                return false;
        }
        return true;
    }

    void add(const QString &glob)
    {
        // "*.ext" is what the cache is keyed by: the answer for it depends on the extension alone.
        const QStringView extension = QStringView(glob).mid(2);
        if (glob.startsWith(QLatin1String("*.")) && !extension.isEmpty() && !extension.contains(QLatin1Char('.'))
            && std::none_of(extension.begin(), extension.end(), isWildcard))
            return;
        QStringList parts{QString()};
        for (qsizetype i = 0; i < glob.size(); ++i) {
            if (!isWildcard(glob.at(i))) {
                parts.last().append(glob.at(i));
                continue;
            }
            if (glob.at(i) == QLatin1Char('[')) { // a set of characters: skip to its end
                // A ']' first in the set, after any '!', is one of its characters.
                const qsizetype first = i + (glob.mid(i + 1, 1) == QLatin1String("!") ? 2 : 1);
                const qsizetype end = glob.indexOf(QLatin1Char(']'), first + 1);
                i = end < 0 ? glob.size() : end;
            }
            parts.append(QString());
        }
        if (parts.size() == 1) {
            m_names.insert(parts.first());
            return;
        }
        Pattern pattern{parts.takeFirst(), parts.takeLast(), {}};
        parts.removeAll(QString());
        pattern.inner = parts;
        m_patterns.append(pattern);
    }

    QSet<QString> m_names;
    QList<Pattern> m_patterns;
};

const SpecialNames &specialNames()
{
    static const SpecialNames instance;
    return instance;
}

// Looking a type up by name and reading its description are the costliest
// parts of a listing: QMimeDatabase matches every glob for each name and
// parses the description each time; the icon rules are matched per type. A
// folder holds few distinct extensions, so all three are remembered. Search
// workers use this too, hence the lock.
// What a file name says about the type. `known` is false when no pattern
// matched it; the type is then the default one.
struct NameType {
    QMimeType type;
    bool known = false;
};

struct TypeCache {
    QMutex lock;
    QHash<QString, NameType> byExtension; // by last extension, case kept: globs tell "*.C" from "*.c"
    QHash<QString, QString> descriptions; // by type name
    QHash<QString, QString> icons; // by type name, for files of a known type
};

// Odd names ("2024.01.05 notes") give odd extensions; past this many the
// remembered extensions start over.
constexpr qsizetype kMaxExtensions = 1024;

TypeCache &cache()
{
    static TypeCache instance;
    return instance;
}

QString describe(const QMimeType &type)
{
    TypeCache &types = cache();
    const QMutexLocker locker(&types.lock);
    auto found = types.descriptions.constFind(type.name());
    if (found == types.descriptions.cend())
        found = types.descriptions.insert(type.name(), type.comment());
    return *found;
}

QString iconOf(const QFileInfo &info, const QMimeType &type)
{
    if (type.isDefault()) // settled by size and permissions, not by type
        return iconNameFor(info, type);
    TypeCache &types = cache();
    {
        const QMutexLocker locker(&types.lock);
        const auto found = types.icons.constFind(type.name());
        if (found != types.icons.cend())
            return *found;
    }
    const QString icon = iconNameFor(info, type);
    const QMutexLocker locker(&types.lock);
    types.icons.insert(type.name(), icon);
    return icon;
}

NameType byName(const QFileInfo &info)
{
    // "inode/fifo" and the like come from what a file is, not from its name.
    if (!info.isFile()) {
        const QMimeType type = database().mimeTypeForFile(info, QMimeDatabase::MatchExtension);
        return {type, !type.isDefault()};
    }
    const QList<QMimeType> matches = database().mimeTypesForFileName(info.fileName());
    if (matches.isEmpty())
        return {database().mimeTypeForName(QStringLiteral("application/octet-stream")), false};
    return {matches.first(), true}; // the one QMimeDatabase::MatchExtension picks
}

// Qt's database knows "*.so" only as "some bytes", and versioned names
// ("libz.so.1.3") not at all; their content tells a shared library.
bool isSharedLibraryName(const QString &fileName)
{
    static const QRegularExpression pattern(QStringLiteral("\\.so(\\.[0-9]+)*$"));
    return pattern.match(fileName).hasMatch();
}

// Reading a file is far slower than matching its name, and listing runs on
// the GUI thread: the content is read only for names that give no type at
// all, and for shared libraries. Other names that give only "some bytes"
// (".bin", ".dat", disk images) stay that.
QMimeType settle(const QFileInfo &info, const NameType &name)
{
    if (!name.known || (name.type.isDefault() && isSharedLibraryName(info.fileName())))
        return database().mimeTypeForFile(info, QMimeDatabase::MatchContent);
    return name.type;
}

} // namespace

QMimeType fileTypeOf(const QFileInfo &info)
{
    if (info.isDir())
        return database().mimeTypeForName(QStringLiteral("inode/directory"));
    // A regular file whose name matches no more than "*.ext" has what its
    // extension says, so that is remembered; what its content says is not.
    // Other names are looked up each time.
    const QString extension = info.suffix();
    const bool cacheable = !extension.isEmpty() && info.isFile() && !specialNames().matches(info.fileName());
    TypeCache &known = cache();
    if (cacheable) {
        QMutexLocker locker(&known.lock);
        const auto found = known.byExtension.constFind(extension);
        if (found != known.byExtension.cend()) {
            const NameType name = *found;
            locker.unlock();
            return settle(info, name);
        }
    }
    const NameType name = byName(info);
    if (cacheable) {
        const QMutexLocker locker(&known.lock);
        if (known.byExtension.size() >= kMaxExtensions)
            known.byExtension.clear();
        known.byExtension.insert(extension, name);
    }
    return settle(info, name);
}

void forgetFileTypes()
{
    TypeCache &known = cache();
    const QMutexLocker locker(&known.lock);
    known.byExtension.clear();
}

FolderEntry makeEntry(const QFileInfo &info, const QMimeType &type, bool hiddenShown)
{
    FolderEntry entry{info, {}, {}, false};
    if (const PackageKind kind = packageKindOf(info); kind.package) {
        // Its own picture comes from the platform, as a thumbnail.
        entry.package = true;
        entry.iconName = packageIconName(info);
        entry.typeName = kind.description;
    } else if (info.isDir()) {
        entry.iconName = iconNameFor(info, {});
    } else {
        entry.iconName = iconOf(info, type);
        entry.typeName = describe(type);
        entry.image = type.name().startsWith(QLatin1String("image/"));
    }
    // A directory listing's own QFileInfo does not report dot files as hidden;
    // files hidden by a flag need a fresh look at the file.
    entry.hidden = hiddenShown
        && (info.fileName().startsWith(QLatin1Char('.')) || QFileInfo(info.absoluteFilePath()).isHidden());
    return entry;
}

} // namespace core
