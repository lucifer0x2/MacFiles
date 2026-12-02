#include "FileSystem.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRandomGenerator>
#include <QScopeGuard>

#include <cerrno>
#include <cstdio>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

namespace core::fs {

namespace {

QByteArray native(const QString &path)
{
    return QFile::encodeName(path);
}

QString nameOf(const QString &path)
{
    return QFileInfo(path).fileName();
}

// Keeps the first failure: it is the one the user can act on.
bool fail(QString *error, const QString &text)
{
    if (error && error->isEmpty())
        *error = text;
    return false;
}

bool sameObject(const struct stat &a, const struct stat &b)
{
    return a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}

// rename() that never replaces an existing `to`; errno tells why it failed.
bool renameNoReplace(const QString &from, const QString &to)
{
#if defined(Q_OS_DARWIN)
    if (::renamex_np(native(from).constData(), native(to).constData(), RENAME_EXCL) == 0)
        return true;
    if (errno != ENOTSUP)
        return false;
#endif
    // The file system cannot refuse atomically; check just before instead.
    if (exists(to)) {
        errno = EEXIST;
        return false;
    }
    return ::rename(native(from).constData(), native(to).constData()) == 0;
}

// Removes a file, symlink (not its target) or directory tree. True when
// nothing is left.
bool removeEntry(const QString &path)
{
    struct stat st;
    if (::lstat(native(path).constData(), &st) != 0)
        return errno == ENOENT;
    return S_ISDIR(st.st_mode) ? QDir(path).removeRecursively() : QFile::remove(path);
}

QString temporarySibling(const QString &path)
{
    // Not derived from the name, which may already use up the 255 bytes a name may have.
    const QDir folder = QFileInfo(path).dir();
    for (;;) {
        const QString candidate = folder.filePath(
            QStringLiteral(".macfiles-partial-%1").arg(QRandomGenerator::global()->generate64(), 16, 16, QLatin1Char('0')));
        if (!exists(candidate))
            return candidate;
    }
}

// Copies `from` to `to`, which must not exist. Every directory is read with
// opendir/readdir, which report errors that QDirIterator skips silently, so
// true means the copy is complete.
bool copyTree(const QString &from, const QString &to, QString *error)
{
    const QString readError = QStringLiteral("\"%1\" could not be read.").arg(nameOf(from));
    const QString writeError = QStringLiteral("\"%1\" could not be copied.").arg(nameOf(from));
    struct stat st;
    if (::lstat(native(from).constData(), &st) != 0)
        return fail(error, readError);

    if (S_ISLNK(st.st_mode)) {
        // The link text as it is: a relative link must stay relative.
        const QString target = QFileInfo(from).readSymLink();
        if (target.isEmpty())
            return fail(error, readError);
        return ::symlink(native(target).constData(), native(to).constData()) == 0 || fail(error, writeError);
    }
    if (S_ISREG(st.st_mode))
        return QFile::copy(from, to) || fail(error, writeError);
    if (!S_ISDIR(st.st_mode)) // a pipe, socket or device: reading it could block forever
        return fail(error, QStringLiteral("\"%1\" is a special file and cannot be copied.").arg(nameOf(from)));

    if (::mkdir(native(to).constData(), 0777) != 0)
        return fail(error, writeError);
    // Read the whole listing before going deeper, so a deep tree does not
    // hold one open directory per level.
    QList<QByteArray> names;
    {
        DIR *dir = ::opendir(native(from).constData());
        if (!dir)
            return fail(error, readError);
        const auto close = qScopeGuard([dir] { ::closedir(dir); });
        for (;;) {
            errno = 0;
            const dirent *entry = ::readdir(dir);
            if (!entry) {
                if (errno != 0)
                    return fail(error, readError);
                break;
            }
            const QByteArray name(entry->d_name);
            if (name != "." && name != "..")
                names.append(name);
        }
    }
    for (const QByteArray &name : std::as_const(names)) {
        const QString child = QFile::decodeName(name);
        if (!copyTree(from + QLatin1Char('/') + child, to + QLatin1Char('/') + child, error))
            return false;
    }
    return true;
}

} // namespace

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

bool isInsideOnDisk(const QString &path, const QString &ancestor)
{
    if (isInside(path, ancestor))
        return true;
    struct stat folder;
    if (::stat(native(ancestor).constData(), &folder) != 0)
        return false;

    // The nearest existing part of `path`, with its symbolic links resolved,
    // so that walking up its parents walks up the real tree.
    QString current = QDir::cleanPath(path);
    while (!exists(current)) {
        const QString up = QFileInfo(current).path();
        if (up == current)
            return false;
        current = up;
    }
    if (const QString real = QFileInfo(current).canonicalFilePath(); !real.isEmpty())
        current = real;
    for (;;) {
        struct stat st;
        if (::stat(native(current).constData(), &st) == 0 && sameObject(st, folder))
            return true;
        const QString up = QFileInfo(current).path();
        if (up == current)
            return false;
        current = up;
    }
}

bool isSameDirectory(const QString &a, const QString &b)
{
    struct stat first, second;
    if (::stat(native(a).constData(), &first) != 0 || ::stat(native(b).constData(), &second) != 0)
        return QDir::cleanPath(a) == QDir::cleanPath(b);
    return sameObject(first, second);
}

qint64 ownSize(const QFileInfo &info)
{
    if (!info.isSymLink())
        return info.size(); // QFileInfo follows links for the size
    struct stat st;
    return ::lstat(native(info.absoluteFilePath()).constData(), &st) == 0 ? qint64(st.st_size) : 0;
}

bool copyRecursively(const QString &from, const QString &to, QString *error)
{
    const QString partial = temporarySibling(to);
    if (!copyTree(from, partial, error)) {
        removeEntry(partial); // our own unfinished copy
        return false;
    }
    if (!renameNoReplace(partial, to)) {
        removeEntry(partial);
        return fail(error, QStringLiteral("\"%1\" could not be copied.").arg(nameOf(from)));
    }
    return true;
}

MoveResult movePath(const QString &from, const QString &to, QString *error)
{
    if (renameNoReplace(from, to))
        return MoveResult::Moved;
    if (errno == EXDEV)
        return moveByCopying(from, to, error);
    fail(error, QStringLiteral("\"%1\" could not be moved.").arg(nameOf(from)));
    return MoveResult::Failed;
}

MoveResult moveByCopying(const QString &from, const QString &to, QString *error)
{
    if (!copyRecursively(from, to, error))
        return MoveResult::Failed;
    if (removeEntry(from))
        return MoveResult::Moved;
    fail(error, QStringLiteral("\"%1\" was moved, but the original could not be fully removed.").arg(nameOf(from)));
    return MoveResult::OriginalLeft;
}

} // namespace core::fs
