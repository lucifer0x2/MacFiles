#include "FileSystem.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>

namespace core::fs {

bool exists(const QString &path)
{
    const QFileInfo info(path);
    return info.exists() || info.isSymLink();
}

QStringList normalized(const QStringList &paths)
{
    QStringList result;
    for (const QString &path : paths) {
        if (!QDir::isAbsolutePath(path))
            continue;
        const QString clean = QDir::cleanPath(path);
        if (QFileInfo(clean).fileName().isEmpty() || result.contains(clean))
            continue;
        result.append(clean);
    }
    return result;
}

QString uniqueSibling(const QString &path)
{
    const QFileInfo info(path);
    const bool directory = info.isDir() && !info.isSymLink();
    const QString base = directory ? info.fileName() : info.completeBaseName();
    const QString suffix = directory || info.suffix().isEmpty() ? QString() : QLatin1Char('.') + info.suffix();
    // A dot file such as ".profile" has an empty base name; keep the name whole.
    const QString stem = base.isEmpty() ? info.fileName() : base;
    const QString tail = base.isEmpty() ? QString() : suffix;

    for (int n = 1;; ++n) {
        const QString marker = n == 1 ? QStringLiteral(" (copy)") : QStringLiteral(" (copy %1)").arg(n);
        const QString candidate = info.dir().filePath(stem + marker + tail);
        if (!exists(candidate))
            return candidate;
    }
}

bool isInside(const QString &path, const QString &ancestor)
{
    const QString child = QDir::cleanPath(path);
    const QString parent = QDir::cleanPath(ancestor);
    return child == parent || child.startsWith(parent + QLatin1Char('/'));
}

namespace {

bool copyEntry(const QString &from, const QString &to, QString *error)
{
    const QFileInfo info(from);
    bool ok = false;
    if (info.isSymLink())
        ok = QFile::link(info.symLinkTarget(), to);
    else if (info.isDir())
        ok = QDir().mkpath(to);
    else
        ok = QFile::copy(from, to);
    if (!ok && error && error->isEmpty())
        *error = QStringLiteral("Could not copy \"%1\"").arg(info.fileName());
    return ok;
}

} // namespace

bool copyRecursively(const QString &from, const QString &to, QString *error)
{
    if (!copyEntry(from, to, error))
        return false;
    const QFileInfo info(from);
    if (info.isSymLink() || !info.isDir())
        return true;

    bool ok = true;
    const QDir source(from);
    QDirIterator it(from, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString entry = it.next();
        ok = copyEntry(entry, QDir(to).filePath(source.relativeFilePath(entry)), error) && ok;
    }
    return ok;
}

bool movePath(const QString &from, const QString &to, QString *error)
{
    if (QFile::rename(from, to))
        return true;
    // Different volume: copy, then remove the original only if the copy is complete.
    if (!copyRecursively(from, to, error))
        return false;
    const QFileInfo info(from);
    const bool removed = info.isDir() && !info.isSymLink() ? QDir(from).removeRecursively() : QFile::remove(from);
    if (!removed && error && error->isEmpty())
        *error = QStringLiteral("Copied \"%1\" but could not remove the original").arg(info.fileName());
    return removed;
}

} // namespace core::fs
