#include "IconProvider.h"

#include "platform/macos/SvgRender.h"

#include <QFile>

IconProvider::IconProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

QImage IconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    QFile file(QStringLiteral(":/icons/%1.svg").arg(id));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QSize pixels = requestedSize.isValid() && !requestedSize.isEmpty() ? requestedSize : QSize(128, 128);
    const QImage image = platform::renderSvg(file.readAll(), pixels);
    if (size)
        *size = image.size();
    return image;
}
