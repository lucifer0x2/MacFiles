#pragma once

#include <QString>
#include <QStringList>

namespace platform {

// Opens Finder windows with the given files or folders selected.
void revealInFinder(const QStringList &paths);

// True when the volume mounted at `path` is one the user may take away: a
// removable or external disk, a disk image, a network share.
bool isEjectable(const QString &path);

// Unmounts the volume mounted at `path` and ejects its device where there is
// one. Waits for the disk; `error` says why it could not be done.
bool ejectVolume(const QString &path, QString *error);

// The home folder of the logged-in user, whatever HOME says.
QString userHomePath();

// Asks Finder to empty the Trash, as its own Empty Trash does: every volume,
// for good. The first use makes macOS ask the user whether this app may
// control Finder. Call it on the main thread; it waits for Finder.
bool emptyTrashThroughFinder(QString *error);

} // namespace platform
