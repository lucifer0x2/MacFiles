#include "Location.h"

#include "FileSystem.h"

#include <QDir>
#include <QFileInfo>
#include <QUrl>

namespace core {

namespace {

QVariantMap crumb(const QString &name, const QString &path)
{
    return {{QStringLiteral("name"), name}, {QStringLiteral("path"), path}};
}

} // namespace

QVariantList pathCrumbs(const QString &path, const QList<PathRoot> &roots)
{
    const QString clean = QDir::cleanPath(path);
    PathRoot start{QStringLiteral("File System"), QStringLiteral("/")};
    for (const PathRoot &root : roots) {
        const QString rootPath = QDir::cleanPath(root.path);
        if (rootPath.size() > start.path.size() && fs::isInside(clean, rootPath))
            start = {root.name, rootPath};
    }

    QVariantList crumbs{crumb(start.name, start.path)};
    QString walked = start.path == QLatin1String("/") ? QString() : start.path;
    const QStringList names = clean.mid(walked.size()).split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (const QString &name : names) {
        walked += QLatin1Char('/') + name;
        crumbs.append(crumb(name, walked));
    }
    return crumbs;
}

QString resolveLocation(const QString &text, const QString &current, const QString &home)
{
    QString typed = text.trimmed();
    if (typed.isEmpty())
        return {};
    if (typed.startsWith(QLatin1String("file://")))
        typed = QUrl(typed).toLocalFile();
    if (typed == QLatin1String("~") || typed.startsWith(QLatin1String("~/")))
        typed = home + typed.mid(1);

    const QFileInfo info(QDir(current), typed); // an absolute `typed` ignores `current`
    if (!info.exists())
        return {};
    return QDir::cleanPath(info.isDir() ? info.absoluteFilePath() : info.absolutePath());
}

} // namespace core
