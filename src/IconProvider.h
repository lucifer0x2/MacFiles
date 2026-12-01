#pragma once

#include <QQuickImageProvider>

// Serves `image://icon/<name>`: the full-color icon `assets/icons/<name>.svg`
// at the requested size, drawn by the platform's SVG renderer (see
// platform::renderSvg for why Qt's is not used).
class IconProvider : public QQuickImageProvider
{
public:
    IconProvider();

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};
