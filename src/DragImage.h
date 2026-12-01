#pragma once

#include <QImage>
#include <QPixmap>
#include <QSizeF>

// Turns a grab of an item (in device pixels) into the picture shown under the
// pointer during a drag: translucent, and exactly `itemSize` large on screen.
QPixmap makeDragPixmap(const QImage &grab, const QSizeF &itemSize);
