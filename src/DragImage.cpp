#include "DragImage.h"

#include <QPainter>

QPixmap makeDragPixmap(const QImage &grab, const QSizeF &itemSize)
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
    painter.end();

    QPixmap pixmap = QPixmap::fromImage(image);
    pixmap.setDevicePixelRatio(image.width() / qMax<qreal>(1.0, itemSize.width()));
    return pixmap;
}
