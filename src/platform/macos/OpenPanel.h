#pragma once

#include <QString>
#include <QStringList>

namespace platform {

// Asks for one file or folder with the system Open panel, modal to the app.
// Folders can always be chosen; files only with one of `extensions` (no dot).
// Returns the chosen path, or an empty string when the user cancels.
QString chooseFileOrFolder(const QString &message, const QString &prompt, const QStringList &extensions);

} // namespace platform
