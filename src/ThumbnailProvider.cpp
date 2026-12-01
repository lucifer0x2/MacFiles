#include "ThumbnailProvider.h"

#include <QImageReader>
#include <QUrl>

ThumbnailProvider::ThumbnailProvider()
    : QQuickImageProvider(QQuickImageProvider::Image, QQuickImageProvider::ForceAsynchronousImageLoading)
{
}

QString ThumbnailProvider::pathFromId(const QString &id)
{
    // The id arrives the way the URL carried it; reserved characters are still encoded.
    const QString decoded = QUrl::fromPercentEncoding(id.toUtf8());
    return decoded.mid(decoded.indexOf(QLatin1Char('/')) + 1);
}

QImage ThumbnailProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    QImageReader reader(pathFromId(id));
    reader.setAutoTransform(true); // honor the camera's orientation tag
    const QSize full = reader.size();
    if (full.isValid() && requestedSize.isValid() && !requestedSize.isEmpty()) {
        // Scale while decoding, and never up: small pictures stay as they are.
        const QSize bounded = full.scaled(requestedSize, Qt::KeepAspectRatio);
        if (bounded.width() < full.width())
            reader.setScaledSize(bounded);
    }
    const QImage image = reader.read();
    if (size)
        *size = image.size();
    return image;
}
