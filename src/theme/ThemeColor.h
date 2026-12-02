#pragma once

#include <QColor>
#include <QString>

#include <optional>

namespace theme {

// Accepts #RGB, #RRGGBB, #RRGGBBAA (alpha last, as in CSS), rgb(r, g, b) and
// rgba(r, g, b, a) with a in 0..1. Returns nullopt for anything else.
std::optional<QColor> parseColor(const QString &text);

// The form parseColor reads back: #rrggbb when opaque, else rgba(r, g, b, a).
QString formatColor(const QColor &color);

} // namespace theme
