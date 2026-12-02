#include "ThemeColor.h"

#include <QRegularExpression>

namespace theme {

namespace {

std::optional<QColor> parseHex(const QString &hex)
{
    static const QRegularExpression valid(QStringLiteral("^[0-9a-fA-F]+$"));
    if (!valid.match(hex).hasMatch())
        return std::nullopt;

    QString digits = hex;
    if (digits.size() == 3) {
        digits = QString();
        for (const QChar c : hex)
            digits += QString(2, c);
    }
    if (digits.size() != 6 && digits.size() != 8)
        return std::nullopt;

    const auto channel = [&digits](int index) { return digits.mid(index * 2, 2).toInt(nullptr, 16); };
    return QColor(channel(0), channel(1), channel(2), digits.size() == 8 ? channel(3) : 255);
}

std::optional<QColor> parseFunction(const QString &text)
{
    static const QRegularExpression pattern(QStringLiteral(
        R"(^rgba?\(\s*(\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3})\s*(?:,\s*([0-9]*\.?[0-9]+)\s*)?\)$)"));
    const QRegularExpressionMatch match = pattern.match(text);
    if (!match.hasMatch())
        return std::nullopt;

    const int r = match.captured(1).toInt();
    const int g = match.captured(2).toInt();
    const int b = match.captured(3).toInt();
    const double a = match.captured(4).isEmpty() ? 1.0 : match.captured(4).toDouble();
    if (r > 255 || g > 255 || b > 255 || a < 0.0 || a > 1.0)
        return std::nullopt;

    QColor color(r, g, b);
    color.setAlphaF(static_cast<float>(a));
    return color;
}

} // namespace

std::optional<QColor> parseColor(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.startsWith(QLatin1Char('#')))
        return parseHex(trimmed.mid(1));
    return parseFunction(trimmed.toLower());
}

QString formatColor(const QColor &color)
{
    if (color.alpha() == 255)
        return color.name(QColor::HexRgb);
    return QStringLiteral("rgba(%1, %2, %3, %4)")
        .arg(color.red())
        .arg(color.green())
        .arg(color.blue())
        .arg(QString::number(color.alphaF(), 'g', 3));
}

} // namespace theme
