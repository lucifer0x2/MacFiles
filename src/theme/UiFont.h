#pragma once

#include <QString>

namespace theme {

// Registers the bundled Adwaita Sans (assets/fonts) and makes it the
// application's default font, which every QML Text uses unless it names
// another; the QML `Theme.fontFamily` token reads it back. Call it once, after
// the application object exists and before the UI loads. Returns the family,
// or an empty string when the font could not be loaded and the system font stays.
QString installUiFont();

} // namespace theme
