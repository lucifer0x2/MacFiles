#include "UiFont.h"

#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QStringList>
#include <QtDebug>

namespace theme {

QString installUiFont()
{
    // One variable font holds every weight, so Theme.nameWeight and bold text
    // use the real Medium and Bold, as in GNOME. The UI has no italic text.
    const int id = QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/AdwaitaSans-Regular.ttf"));
    const QStringList families = QFontDatabase::applicationFontFamilies(id);
    if (families.isEmpty()) {
        qWarning("Adwaita Sans could not be loaded; the system font is used");
        return {};
    }
    QFont font = QGuiApplication::font();
    font.setFamilies({families.constFirst()});
    QGuiApplication::setFont(font);
    return families.constFirst();
}

} // namespace theme
