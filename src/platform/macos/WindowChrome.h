#pragma once

class QWindow;

namespace platform {

// Makes the title bar as tall as a GNOME header bar and centers the native
// close/minimize/zoom buttons in it. The window must already use
// Qt::ExpandedClientAreaHint so QML draws underneath.
// Returns the height a header bar needs for the buttons to sit on its
// vertical center, or 0 when the window has no native counterpart yet.
double installUnifiedTitleBar(QWindow *window);

// Zooms the window, as a double-click on a native title bar does.
void zoomWindow(QWindow *window);

} // namespace platform
