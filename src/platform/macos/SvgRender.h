#pragma once

#include <QByteArray>
#include <QImage>
#include <QSize>

namespace platform {

// Draws an SVG document with AppKit at `pixels`. Qt's own SVG renderer paints
// a black box behind icons that use masks, as several Adwaita icons do.
// Returns a null image when the data is not an image AppKit can read.
QImage renderSvg(const QByteArray &svg, const QSize &pixels);

} // namespace platform
