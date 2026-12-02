#include "ThemeTokens.h"

namespace theme {

const QStringList &colorTokens()
{
    static const QStringList tokens = {
        QStringLiteral("window_bg"),    QStringLiteral("window_fg"),
        QStringLiteral("view_bg"),      QStringLiteral("view_fg"),
        QStringLiteral("headerbar_bg"), QStringLiteral("headerbar_fg"),
        QStringLiteral("sidebar_bg"),   QStringLiteral("sidebar_fg"),
        QStringLiteral("popover_bg"),   QStringLiteral("popover_fg"),
        QStringLiteral("card_bg"),      QStringLiteral("dim_fg"),
        QStringLiteral("accent_bg"),    QStringLiteral("accent_fg"),
        QStringLiteral("accent"),       QStringLiteral("destructive"),
        QStringLiteral("border"),       QStringLiteral("hover_bg"),
        QStringLiteral("active_bg"),    QStringLiteral("selected_bg"),
        QStringLiteral("shade"),        QStringLiteral("rubberband_bg"),
    };
    return tokens;
}

const QList<NumberToken> &numberTokens()
{
    static const QList<NumberToken> tokens = {
        {QStringLiteral("radius_button"), 0, 24},
        {QStringLiteral("radius_row"), 0, 24},
        {QStringLiteral("radius_card"), 0, 32},
        {QStringLiteral("radius_small"), 0, 12},
        {QStringLiteral("duration_hover"), 0, 2000},
        {QStringLiteral("duration_theme"), 0, 2000},
        {QStringLiteral("duration_toast"), 1000, 60000},
    };
    return tokens;
}

} // namespace theme
