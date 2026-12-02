#include "GnomeCss.h"

#include <QRegularExpression>

#include <algorithm>
#include <cmath>

namespace theme::gnome {

namespace {

QString stripComments(const QString &css)
{
    QString out;
    out.reserve(css.size());
    QChar quote;
    for (qsizetype i = 0; i < css.size(); ++i) {
        const QChar c = css.at(i);
        if (!quote.isNull()) {
            out += c;
            if (c == QLatin1Char('\\') && i + 1 < css.size())
                out += css.at(++i);
            else if (c == quote)
                quote = QChar();
            continue;
        }
        if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
            quote = c;
            out += c;
        } else if (c == QLatin1Char('/') && i + 1 < css.size() && css.at(i + 1) == QLatin1Char('*')) {
            const qsizetype end = css.indexOf(QLatin1String("*/"), i + 2);
            if (end < 0)
                break;
            i = end + 1;
            out += QLatin1Char(' ');
        } else {
            out += c;
        }
    }
    return out;
}

// Index of the first `stops` character outside quotes, parentheses and
// braces opened after `from`; the text's size when there is none.
qsizetype findTopLevel(const QString &text, qsizetype from, const QString &stops)
{
    int parens = 0;
    QChar quote;
    for (qsizetype i = from; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (!quote.isNull()) {
            if (c == QLatin1Char('\\'))
                ++i;
            else if (c == quote)
                quote = QChar();
        } else if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
            quote = c;
        } else if (c == QLatin1Char('(')) {
            ++parens;
        } else if (c == QLatin1Char(')')) {
            parens = std::max(0, parens - 1);
        } else if (parens == 0 && stops.contains(c)) {
            return i;
        }
    }
    return text.size();
}

// Index just past the brace that closes the one at `open`.
qsizetype skipBlock(const QString &text, qsizetype open)
{
    int depth = 0;
    QChar quote;
    for (qsizetype i = open; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (!quote.isNull()) {
            if (c == QLatin1Char('\\'))
                ++i;
            else if (c == quote)
                quote = QChar();
        } else if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
            quote = c;
        } else if (c == QLatin1Char('{')) {
            ++depth;
        } else if (c == QLatin1Char('}') && --depth == 0) {
            return i + 1;
        }
    }
    return text.size();
}

QString importTarget(QString text)
{
    text = text.trimmed();
    if (text.startsWith(QLatin1String("url("), Qt::CaseInsensitive) && text.endsWith(QLatin1Char(')')))
        text = text.mid(4, text.size() - 5).trimmed();
    if (text.size() >= 2 && (text.front() == QLatin1Char('"') || text.front() == QLatin1Char('\''))
        && text.back() == text.front())
        text = text.mid(1, text.size() - 2);
    return text;
}

void parseBlock(const QString &text, Sheet &sheet, Defines *target, bool topLevel)
{
    static const QRegularExpression atWord(QStringLiteral(R"(\G@([A-Za-z-]+))"));
    qsizetype pos = 0;
    while (pos < text.size()) {
        if (text.at(pos).isSpace() || text.at(pos) == QLatin1Char('}') || text.at(pos) == QLatin1Char(';')) {
            ++pos;
            continue;
        }
        const QRegularExpressionMatch at = atWord.match(text, pos);
        const QString keyword = at.hasMatch() ? at.captured(1).toLower() : QString();
        if (keyword == QLatin1String("define-color") || keyword == QLatin1String("import")) {
            const qsizetype start = at.capturedEnd();
            const qsizetype end = findTopLevel(text, start, QStringLiteral(";}"));
            const QString body = text.mid(start, end - start).trimmed();
            pos = end < text.size() && text.at(end) == QLatin1Char(';') ? end + 1 : end;
            if (keyword == QLatin1String("import")) {
                if (topLevel)
                    sheet.imports.append(importTarget(body));
                else
                    ++sheet.ignoredRules;
                continue;
            }
            const qsizetype space = body.indexOf(QRegularExpression(QStringLiteral("\\s")));
            if (space > 0)
                target->append({body.left(space), body.mid(space + 1).trimmed()});
            continue;
        }
        const qsizetype brace = findTopLevel(text, pos, QStringLiteral("{;"));
        if (brace >= text.size()) {
            ++sheet.ignoredRules;
            break;
        }
        if (text.at(brace) == QLatin1Char(';')) { // an at-rule without a block (@charset, …)
            ++sheet.ignoredRules;
            pos = brace + 1;
            continue;
        }
        const qsizetype close = skipBlock(text, brace);
        if (keyword == QLatin1String("media") && topLevel) {
            QString condition = text.mid(at.capturedEnd(), brace - at.capturedEnd()).toLower();
            condition.remove(QRegularExpression(QStringLiteral("\\s")));
            const QString inner = text.mid(brace + 1, std::max<qsizetype>(0, close - brace - 2));
            if (condition.contains(QLatin1String("prefers-color-scheme:dark")))
                parseBlock(inner, sheet, &sheet.darkDefines, false);
            else if (condition.contains(QLatin1String("prefers-color-scheme:light")))
                parseBlock(inner, sheet, &sheet.lightDefines, false);
            else
                ++sheet.ignoredRules;
        } else {
            ++sheet.ignoredRules;
        }
        pos = close;
    }
}

QStringList splitArgs(const QString &text)
{
    QStringList args;
    qsizetype start = 0;
    while (start <= text.size()) {
        const qsizetype comma = findTopLevel(text, start, QStringLiteral(","));
        args.append(text.mid(start, comma - start).trimmed());
        start = comma + 1;
    }
    return args;
}

// A number, or a percentage of `percentOf`.
std::optional<double> number(QString text, double percentOf)
{
    text = text.trimmed();
    bool percent = false;
    if (text.endsWith(QLatin1Char('%'))) {
        percent = true;
        text.chop(1);
    }
    bool ok = false;
    const double value = text.toDouble(&ok);
    if (!ok)
        return std::nullopt;
    return percent ? value / 100.0 * percentOf : value;
}

double clamp01(double value) { return std::clamp(value, 0.0, 1.0); }

std::optional<QColor> parseHex(const QString &digits)
{
    static const QRegularExpression valid(QStringLiteral("^[0-9a-fA-F]+$"));
    if (!valid.match(digits).hasMatch())
        return std::nullopt;
    QString full = digits;
    if (digits.size() == 3 || digits.size() == 4) {
        full.clear();
        for (const QChar c : digits)
            full += QString(2, c);
    }
    if (full.size() != 6 && full.size() != 8)
        return std::nullopt;
    const auto channel = [&full](int index) { return full.mid(index * 2, 2).toInt(nullptr, 16); };
    return QColor(channel(0), channel(1), channel(2), full.size() == 8 ? channel(3) : 255);
}

// rgb(1, 2, 3), rgba(1, 2, 3, .5) and the space form rgb(1 2 3 / 50%).
QStringList channelArgs(const QStringList &args)
{
    if (args.size() != 1)
        return args;
    QString text = args.constFirst();
    text.replace(QLatin1Char('/'), QLatin1Char(' '));
    return text.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
}

// GTK's shade(): lightness and saturation scaled by `factor`.
QColor shade(const QColor &color, double factor)
{
    const QColor hsl = color.toHsl();
    const float hue = std::max(0.0f, hsl.hslHueF());
    return QColor::fromHslF(hue, clamp01(hsl.hslSaturationF() * factor), clamp01(hsl.lightnessF() * factor),
                            color.alphaF());
}

} // namespace

Sheet parseSheet(const QString &css)
{
    Sheet sheet;
    parseBlock(stripComments(css), sheet, &sheet.defines, true);
    return sheet;
}

std::optional<QColor> paletteColor(const QString &name)
{
    static const QHash<QString, QString> palette = {
        {"blue_1", "#99c1f1"},   {"blue_2", "#62a0ea"},   {"blue_3", "#3584e4"},   {"blue_4", "#1c71d8"},
        {"blue_5", "#1a5fb4"},   {"green_1", "#8ff0a4"},  {"green_2", "#57e389"},  {"green_3", "#33d17a"},
        {"green_4", "#2ec27e"},  {"green_5", "#26a269"},  {"yellow_1", "#f9f06b"}, {"yellow_2", "#f8e45c"},
        {"yellow_3", "#f6d32d"}, {"yellow_4", "#f5c211"}, {"yellow_5", "#e5a50a"}, {"orange_1", "#ffbe6f"},
        {"orange_2", "#ffa348"}, {"orange_3", "#ff7800"}, {"orange_4", "#e66100"}, {"orange_5", "#c64600"},
        {"red_1", "#f66151"},    {"red_2", "#ed333b"},    {"red_3", "#e01b24"},    {"red_4", "#c01c28"},
        {"red_5", "#a51d2d"},    {"purple_1", "#dc8add"}, {"purple_2", "#c061cb"}, {"purple_3", "#9141ac"},
        {"purple_4", "#813d9c"}, {"purple_5", "#613583"}, {"brown_1", "#cdab8f"},  {"brown_2", "#b5835a"},
        {"brown_3", "#986a44"},  {"brown_4", "#865e3c"},  {"brown_5", "#63452c"},  {"light_1", "#ffffff"},
        {"light_2", "#f6f5f4"},  {"light_3", "#deddda"},  {"light_4", "#c0bfbc"},  {"light_5", "#9a9996"},
        {"dark_1", "#77767b"},   {"dark_2", "#5e5c64"},   {"dark_3", "#3d3846"},   {"dark_4", "#241f31"},
        {"dark_5", "#000000"},
    };
    const auto it = palette.constFind(name);
    if (it == palette.constEnd())
        return std::nullopt;
    return QColor::fromString(*it);
}

Resolver::Resolver(const Defines &defines, Fallback fallback) : m_fallback(std::move(fallback))
{
    for (const auto &[name, value] : defines)
        m_values.insert(name, value);
}

std::optional<QColor> Resolver::resolve(const QString &name, QString *why)
{
    return reference(name, why);
}

std::optional<QColor> Resolver::reference(const QString &name, QString *why)
{
    if (!m_values.contains(name)) {
        if (m_fallback) {
            if (const auto color = m_fallback(name))
                return color;
        }
        *why = QStringLiteral("refers to @%1, which is not defined").arg(name);
        return std::nullopt;
    }
    // A name already evaluated gives the same answer again: a sheet that
    // refers to a name many times costs one evaluation of it, not one per path.
    if (const auto known = m_resolved.constFind(name); known != m_resolved.cend()) {
        if (!known->color)
            *why = known->why;
        return known->color;
    }
    if (m_stack.contains(name)) {
        *why = QStringLiteral("refers to itself through @%1").arg(name);
        return std::nullopt;
    }
    m_used.insert(name);
    m_stack.append(name);
    QString reason;
    const std::optional<QColor> color = evaluate(m_values.value(name), &reason);
    m_stack.removeLast();
    // A name that met a cycle is part of it, so remembering its failure is
    // right too. Too deep a nesting depends on where the name was reached from.
    if (color || !m_tooDeep)
        m_resolved.insert(name, {color, reason});
    if (!color)
        *why = reason;
    return color;
}

std::optional<QColor> Resolver::evaluate(const QString &expression, QString *why)
{
    if (m_nesting == 0)
        m_tooDeep = false;
    if (m_nesting >= kMaxNesting) {
        m_tooDeep = true;
        *why = QStringLiteral("nests colors more than %1 levels deep").arg(kMaxNesting);
        return std::nullopt;
    }
    // Each level reads its whole text, so the length bounds the work too.
    if (expression.size() > kMaxExpressionLength) {
        *why = QStringLiteral("is longer than %1 characters, too long for a color").arg(kMaxExpressionLength);
        return std::nullopt;
    }
    ++m_nesting;
    const std::optional<QColor> color = evaluateExpression(expression, why);
    --m_nesting;
    return color;
}

std::optional<QColor> Resolver::evaluateExpression(const QString &expression, QString *why)
{
    static const QRegularExpression call(QStringLiteral(R"(^([A-Za-z-]+)\s*\((.*)\)$)"),
                                         QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression identifier(QStringLiteral("^[A-Za-z_][A-Za-z0-9_-]*$"));
    const QString text = expression.trimmed();

    if (text.startsWith(QLatin1Char('@'))) {
        const QString name = text.mid(1);
        if (!identifier.match(name).hasMatch()) {
            *why = QStringLiteral("\"%1\" is not a color").arg(text);
            return std::nullopt;
        }
        return reference(name, why);
    }
    if (text.startsWith(QLatin1Char('#'))) {
        if (const auto color = parseHex(text.mid(1)))
            return color;
        *why = QStringLiteral("\"%1\" is not a valid color").arg(text);
        return std::nullopt;
    }
    if (const QRegularExpressionMatch match = call.match(text); match.hasMatch())
        return function(match.captured(1).toLower(), splitArgs(match.captured(2)), why);
    if (text.compare(QLatin1String("transparent"), Qt::CaseInsensitive) == 0)
        return QColor(0, 0, 0, 0);
    if (text.compare(QLatin1String("currentColor"), Qt::CaseInsensitive) == 0) {
        *why = QStringLiteral("uses currentColor, which depends on the widget");
        return std::nullopt;
    }
    if (identifier.match(text).hasMatch() && QColor::isValidColorName(text))
        return QColor::fromString(text);
    *why = QStringLiteral("\"%1\" is not a color MacFiles can read").arg(text);
    return std::nullopt;
}

std::optional<QColor> Resolver::function(const QString &name, const QStringList &args, QString *why)
{
    const auto bad = [why, &name]() -> std::optional<QColor> {
        *why = QStringLiteral("%1() has arguments MacFiles cannot read").arg(name);
        return std::nullopt;
    };

    if (name == QLatin1String("rgb") || name == QLatin1String("rgba")) {
        const QStringList parts = channelArgs(args);
        if (parts.size() != 3 && parts.size() != 4)
            return bad();
        double channels[4] = {0, 0, 0, 1};
        for (int i = 0; i < parts.size(); ++i) {
            const auto value = number(parts.at(i), i < 3 ? 255.0 : 1.0);
            if (!value)
                return bad();
            channels[i] = *value;
        }
        return QColor::fromRgbF(clamp01(channels[0] / 255), clamp01(channels[1] / 255), clamp01(channels[2] / 255),
                                clamp01(channels[3]));
    }
    if (name == QLatin1String("hsl") || name == QLatin1String("hsla")) {
        QStringList parts = channelArgs(args);
        if (parts.size() != 3 && parts.size() != 4)
            return bad();
        parts[0].remove(QLatin1String("deg"));
        const auto hue = number(parts.at(0), 360.0);
        const auto saturation = number(parts.at(1), 1.0);
        const auto lightness = number(parts.at(2), 1.0);
        const auto alpha = parts.size() == 4 ? number(parts.at(3), 1.0) : std::optional<double>(1.0);
        if (!hue || !saturation || !lightness || !alpha)
            return bad();
        const double h = std::fmod(std::fmod(*hue, 360.0) + 360.0, 360.0) / 360.0;
        return QColor::fromHslF(h, clamp01(*saturation), clamp01(*lightness), clamp01(*alpha));
    }
    if (name == QLatin1String("lighter") || name == QLatin1String("darker")) {
        if (args.size() != 1)
            return bad();
        const auto color = evaluate(args.at(0), why);
        if (!color)
            return std::nullopt;
        return shade(*color, name == QLatin1String("lighter") ? 1.3 : 0.7);
    }
    if (name == QLatin1String("alpha") || name == QLatin1String("shade")) {
        if (args.size() != 2)
            return bad();
        const auto factor = number(args.at(1), 1.0);
        if (!factor)
            return bad();
        auto color = evaluate(args.at(0), why);
        if (!color)
            return std::nullopt;
        if (name == QLatin1String("shade"))
            return shade(*color, *factor);
        color->setAlphaF(clamp01(color->alphaF() * *factor));
        return color;
    }
    if (name == QLatin1String("mix")) {
        if (args.size() != 3)
            return bad();
        const auto factor = number(args.at(2), 1.0);
        if (!factor)
            return bad();
        const auto a = evaluate(args.at(0), why);
        const auto b = a ? evaluate(args.at(1), why) : std::nullopt;
        if (!a || !b)
            return std::nullopt;
        const double f = clamp01(*factor);
        const auto mixed = [f](float x, float y) { return clamp01(x + (y - x) * f); };
        return QColor::fromRgbF(mixed(a->redF(), b->redF()), mixed(a->greenF(), b->greenF()),
                                mixed(a->blueF(), b->blueF()), mixed(a->alphaF(), b->alphaF()));
    }
    if (name == QLatin1String("color-mix")) {
        if (args.size() != 3)
            return bad();
        const QString method = args.at(0).toLower().simplified();
        if (method != QLatin1String("in srgb")) {
            *why = QStringLiteral("color-mix() %1 is not supported, only \"in srgb\"").arg(method);
            return std::nullopt;
        }
        // Each color may end in a percentage.
        QColor colors[2];
        std::optional<double> weights[2];
        for (int i = 0; i < 2; ++i) {
            QString part = args.at(i + 1);
            const qsizetype space = part.lastIndexOf(QLatin1Char(' '));
            if (space > 0 && part.endsWith(QLatin1Char('%')) && !part.mid(space).contains(QLatin1Char(')'))) {
                weights[i] = number(part.mid(space + 1), 1.0);
                if (!weights[i])
                    return bad();
                part = part.left(space);
            }
            const auto color = evaluate(part, why);
            if (!color)
                return std::nullopt;
            colors[i] = *color;
        }
        double p = weights[0].value_or(weights[1] ? 1.0 - *weights[1] : 0.5);
        double q = weights[1].value_or(1.0 - p);
        const double sum = p + q;
        if (sum <= 0)
            return bad();
        const double alphaScale = std::min(sum, 1.0);
        p /= sum;
        q /= sum;
        // Premultiplied, as CSS mixes.
        const double alpha = colors[0].alphaF() * p + colors[1].alphaF() * q;
        const auto channel = [&](float x, float y) {
            return alpha <= 0 ? 0.0 : clamp01((x * colors[0].alphaF() * p + y * colors[1].alphaF() * q) / alpha);
        };
        return QColor::fromRgbF(channel(colors[0].redF(), colors[1].redF()),
                                channel(colors[0].greenF(), colors[1].greenF()),
                                channel(colors[0].blueF(), colors[1].blueF()), clamp01(alpha * alphaScale));
    }
    *why = QStringLiteral("%1() is not supported").arg(name);
    return std::nullopt;
}

} // namespace theme::gnome
