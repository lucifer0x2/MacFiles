#pragma once

#include <QImage>
#include <QRectF>
#include <QStringList>

#include <functional>

class QWindow;

namespace platform {

// Call once at startup. Remembers the mouse events of the press in progress,
// which AppKit wants handed over when a drag starts.
void prepareFileDrags();

// Starts a native drag of `paths` from `window` and returns at once; the
// session runs on its own, so a new drag can start while an earlier one is
// still sliding back. `image` is drawn over `itemRect` (window coordinates,
// top-left origin), which is also where it slides back to when the drop is
// refused. `ended` runs when the session is over. Returns false if the drag
// could not start.
bool beginFileDrag(QWindow *window, const QRectF &itemRect, const QImage &image, const QStringList &paths,
                   std::function<void()> ended);

// Call when the mouse button goes up after beginFileDrag. During a native
// drag AppKit swallows the mouse-up, and Qt's view would go on believing the
// left button is held: a later right-click would then arrive as "left and
// right" and be taken for a drag.
void finishFileDragPress(QWindow *window);

} // namespace platform
