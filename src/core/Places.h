#pragma once

#include <QString>
#include <QVariantList>

namespace core {

// Sidebar entries that exist on this machine: {name, icon, path}. The Trash
// of `home` comes last.
QVariantList standardPlaces(const QString &home);

// Where macOS keeps the Trash of the user whose home folder is `home`.
QString trashPath(const QString &home);

} // namespace core
