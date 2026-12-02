#pragma once

#include <QString>
#include <QStringList>

class QFileInfo;

// Small file-system helpers shared by the file operations.
namespace core::fs {

bool exists(const QString &path); // true for dangling symlinks too

// Absolute, cleaned paths without a trailing slash; empty, relative and root
// entries are dropped, and so are duplicates. Callers hand over what the
// clipboard or a drop gave them; "/a/b/" must mean the item "b", never the
// contents of "b" or an item with an empty name.
QStringList normalized(const QStringList &paths);

// "report.txt" -> "report (copy).txt", then "report (copy 2).txt", ...
QString uniqueSibling(const QString &path);

// True when `path` is `ancestor` or lies inside it, comparing the text only.
bool isInside(const QString &path, const QString &ancestor);

// True when `path` is the folder `ancestor` or lies inside it on disk. Folders
// are compared by device and inode, so a symbolic-link alias ("/tmp" for
// "/private/tmp") or another letter case on a case-insensitive volume is
// caught. `path` need not exist yet; its nearest existing parent is checked.
bool isInsideOnDisk(const QString &path, const QString &ancestor);

// True when both paths name the same folder on disk (symbolic links followed).
bool isSameDirectory(const QString &a, const QString &b);

// The size of the entry itself: a symbolic link counts as the link, not as
// what it points to.
qint64 ownSize(const QFileInfo &info);

// Copies a file, symlink or directory tree to `to`, which must not exist. The
// copy is built under a temporary name next to `to` and renamed into place
// only when every entry was copied; any entry that cannot be read fails the
// whole copy, and nothing is left behind then. `error` names the failure.
bool copyRecursively(const QString &from, const QString &to, QString *error);

enum class MoveResult {
    Failed,       // nothing changed
    Moved,
    OriginalLeft, // `to` is complete, but part of the original is still at `from`
};

// Renames. Only when `from` and `to` are on different volumes does it fall
// back to moveByCopying; any other failure leaves everything in place.
MoveResult movePath(const QString &from, const QString &to, QString *error);

// The cross-volume half of movePath: a complete copy first, and only then the
// removal of the original. Public so that tests can reach it on one volume.
MoveResult moveByCopying(const QString &from, const QString &to, QString *error);

} // namespace core::fs
