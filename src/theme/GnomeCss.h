#pragma once

#include <QColor>
#include <QHash>
#include <QList>
#include <QPair>
#include <QSet>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>

// The part of a GTK 4 / libadwaita style sheet a color theme is made of:
// `@define-color name value;` statements, at the top level and inside
// `@media (prefers-color-scheme: dark|light)`. Widget rules are only counted.
namespace theme::gnome {

using Defines = QList<QPair<QString, QString>>; // name, value text; later entries win

struct Sheet {
    Defines defines;     // apply in both color schemes
    Defines darkDefines; // inside @media (prefers-color-scheme: dark)
    Defines lightDefines; // inside @media (prefers-color-scheme: light)
    QStringList imports; // targets of @import, as written
    int ignoredRules = 0; // style rules and at-rules other than the above
};

Sheet parseSheet(const QString &css);

// Evaluates color values as GTK does: hex, rgb()/rgba(), hsl()/hsla(), CSS
// color names, `transparent`, references (`@name`), alpha(), mix(), shade(),
// lighter(), darker() and color-mix(in srgb, …). A reference to a name the
// sheet does not define asks `fallback` (the libadwaita palette and
// defaults). Records which names a resolution used.
class Resolver
{
public:
    using Fallback = std::function<std::optional<QColor>(const QString &name)>;

    Resolver(const Defines &defines, Fallback fallback);

    // The color `name` is defined as; nullopt with the reason in `why`.
    std::optional<QColor> resolve(const QString &name, QString *why);
    std::optional<QColor> evaluate(const QString &expression, QString *why);

    bool defines(const QString &name) const { return m_values.contains(name); }
    // Every defined name some resolution looked at.
    const QSet<QString> &used() const { return m_used; }

private:
    std::optional<QColor> reference(const QString &name, QString *why);
    std::optional<QColor> function(const QString &name, const QStringList &args, QString *why);

    QHash<QString, QString> m_values;
    Fallback m_fallback;
    QSet<QString> m_used;
    QStringList m_stack; // names being resolved, to stop cycles
};

// The libadwaita named palette (blue_1 … dark_5), which themes refer to.
std::optional<QColor> paletteColor(const QString &name);

} // namespace theme::gnome
