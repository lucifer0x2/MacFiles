#include "DragImage.h"

#include <QPainter>

QImage makeDragImage(const QImage &grab)
{
    // Copy pixel for pixel: the grab's own pixel ratio would otherwise shrink
    // it while painting and leave the picture a fraction of the item's size.
    QImage source = grab;
    source.setDevicePixelRatio(1.0);
    QImage image(source.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setOpacity(0.8);
    painter.drawImage(0, 0, source);
    return image;
}
