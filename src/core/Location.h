#pragma once

#include <QList>
#include <QString>
#include <QVariantList>

// Paths as the path bar shows them and as a person types them.
namespace core {

// A folder the path bar starts at, under its own name: Home, a mounted volume.
struct PathRoot {
    QString name;
    QString path;
};

// The folders from the start of `path` down to it, as {name, path} maps. The
// path starts at the innermost of `roots` it lies in, else at "File System",
// the root folder.
QVariantList pathCrumbs(const QString &path, const QList<PathRoot> &roots);

// The folder a typed location names: "~" is `home`, a relative path starts at
// `current`, a file URL is its path, and a file stands for the folder it is
// in. Empty when nothing exists there.
QString resolveLocation(const QString &text, const QString &current, const QString &home);

} // namespace core
