#pragma once

#include <QImage>

// Turns a grab of an item into the picture shown under the pointer during a
// drag: the same pixels, translucent. The platform layer gives it the item's
// size on screen.
QImage makeDragImage(const QImage &grab);
