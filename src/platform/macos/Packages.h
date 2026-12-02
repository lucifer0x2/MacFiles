#pragma once

#include <QImage>
#include <QSize>
#include <QString>

namespace platform {

// True when folders named with `extension` are packages, folders the system
// shows and opens as one item ("app", "rtfd", "photoslibrary"; not
// "framework"), going by the system's type database. `description` receives
// what such an item is called, capitalized as Finder's Kind ("Application").
// Safe from any thread.
bool isPackageExtension(const QString &extension, QString *description = nullptr);

// The icon Finder shows for the item at `path`, drawn at `pixels`. Null when
// there is nothing there. Safe from any thread.
QImage fileIcon(const QString &path, const QSize &pixels);

} // namespace platform
