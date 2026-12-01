#pragma once

#include <QString>
#include <QStringList>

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

// True when `path` is `ancestor` or lies inside it.
bool isInside(const QString &path, const QString &ancestor);

// Copies a file, symlink or directory tree. `error` names the first failure.
bool copyRecursively(const QString &from, const QString &to, QString *error);

// Renames, falling back to copy and delete across volumes.
bool movePath(const QString &from, const QString &to, QString *error);

} // namespace core::fs
