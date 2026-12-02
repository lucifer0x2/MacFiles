#pragma once

#include <QString>
#include <QStringList>

#include <functional>

class QObject;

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
// control Finder. Returns at once; `finished` is called on the thread of
// `context` when Finder answers (`error` says why it did not empty), and not at
// all once `context` is destroyed. Finder carries on with an emptying it began.
void emptyTrashThroughFinder(QObject *context, std::function<void(bool emptied, const QString &error)> finished);

// What tells an item from another that later takes its path: its volume, file
// number and creation time; a symlink is itself. Empty when nothing is there or
// it cannot be looked at; `missing` then tells which.
QString fileIdentity(const QString &path, bool *missing = nullptr);

} // namespace platform
