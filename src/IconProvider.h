#pragma once

#include <QQuickImageProvider>

#include <memory>

namespace core {
class IconThemeLibrary;
}

// Serves `image://icon/<kind>/<theme key>/<name>`: the icon `name` from the
// icon theme the key names (IconThemes::keyFor), or the bundled Adwaita icon
// `assets/icons/<name>.svg` when that theme and what it inherits lack it.
// `kind` is `s` for a symbolic icon (tinted later by Icon.qml) or `c` for a
// full-color one. Full-color SVGs, and symbolic ones that use masks, are drawn
// by the platform's SVG renderer (see platform::renderSvg for why); other
// symbolic SVGs by Qt's, because AppKit draws nothing of GTK's "grappa" icons.
// A bare `image://icon/<name>` is the bundled full-color icon.
class IconProvider : public QQuickImageProvider
{
public:
    explicit IconProvider(std::shared_ptr<const core::IconThemeLibrary> library = nullptr);

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

private:
    std::shared_ptr<const core::IconThemeLibrary> m_library;
};
