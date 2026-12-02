#pragma once

#include <QFileInfo>
#include <QString>
#include <QStringList>

#include <functional>

namespace core {

// What folders with a given extension are: a package (a folder macOS shows
// and opens as a single item, such as an application) or a plain folder, and
// what such a package is called ("Application").
struct PackageKind {
    bool package = false;
    QString description;
};

// Answers for one extension, in lower case. The app sets the
// platform's, which asks the system's type database; without one the
// extensions in `knownPackageExtensions` are packages. It is called from
// worker threads too.
using PackageKindFunction = std::function<PackageKind(const QString &extension)>;
void setPackageKindFunction(PackageKindFunction function); // also forgets earlier answers

// The kind of the folder `info` (a link to a folder counts as the folder).
// Files and folders without an extension are never packages. The answer is remembered per
// extension, so a listing asks once per extension. Safe from any thread.
PackageKind packageKindOf(const QFileInfo &info);
inline bool isPackage(const QFileInfo &info) { return packageKindOf(info).package; }

// Extensions of packages common enough that search never walks into them,
// whatever the platform says (fd is told before any folder is listed).
const QStringList &knownPackageExtensions();

// The icon shown for a package until the platform's own picture has loaded.
QString packageIconName(const QFileInfo &info);

} // namespace core
