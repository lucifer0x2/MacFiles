#include "IconProvider.h"

#include "IconThemes.h"
#include "core/IconTheme.h"
#include "platform/macos/SvgRender.h"

#include <QBuffer>
#include <QFile>
#include <QImageReader>

namespace {

QImage renderWithQt(const QByteArray &data, const QSize &pixels)
{
    QBuffer buffer;
    buffer.setData(data);
    QImageReader reader(&buffer, "svg");
    reader.setScaledSize(pixels);
    return reader.read();
}

} // namespace

IconProvider::IconProvider(std::shared_ptr<const core::IconThemeLibrary> library)
    : QQuickImageProvider(QQuickImageProvider::Image), m_library(std::move(library))
{
}

QImage IconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    const QStringList parts = id.split(QLatin1Char('/'));
    if (parts.size() != 1 && parts.size() != 3)
        return {};
    const QString name = parts.constLast();
    const bool symbolic = parts.size() == 3 && parts.at(0) == QLatin1String("s");
    const QString themeId = parts.size() == 3 ? IconThemes::parseKey(parts.at(1)) : QString();
    const QSize pixels = requestedSize.isValid() && !requestedSize.isEmpty() ? requestedSize : QSize(128, 128);

    QString path;
    if (m_library && !themeId.isEmpty())
        path = m_library->lookup(themeId, name, std::max(pixels.width(), pixels.height()));
    if (path.isEmpty())
        path = QStringLiteral(":/icons/%1.svg").arg(name);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QByteArray data = file.readAll();

    QImage image;
    if (!path.endsWith(QLatin1String(".svg"), Qt::CaseInsensitive))
        image = QImage::fromData(data).scaled(pixels, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    else if (symbolic && !data.contains("<mask"))
        image = renderWithQt(data, pixels);
    else
        image = platform::renderSvg(data, pixels);
    if (size)
        *size = image.size();
    return image;
}
