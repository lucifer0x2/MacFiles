#include "ThemeImport.h"

#include "platform/macos/OpenPanel.h"
#include "theme/GnomeThemeImporter.h"
#include "theme/ThemeManager.h"

ThemeImport::ThemeImport(theme::ThemeManager *themes, QObject *parent) : QObject(parent), m_themes(themes)
{
    m_choose = [] {
        return platform::chooseFileOrFolder(QObject::tr("Choose a GNOME theme folder or a .css file"),
                                            QObject::tr("Import"), {QStringLiteral("css")});
    };
}

void ThemeImport::choose()
{
    const QString path = m_choose ? m_choose() : QString();
    if (!path.isEmpty())
        importFrom(path);
}

void ThemeImport::importFrom(const QString &path)
{
    const theme::GnomeImport report = theme::importGnomeTheme(path, m_themes->userDirectory(), m_themes->names());

    QStringList names;
    QStringList imported;
    for (const theme::ImportedTheme &theme : report.themes) {
        names.append(theme.theme.name);
        imported.append(tr("%1 (%2): %3")
                            .arg(theme.theme.name, theme.theme.dark ? tr("dark") : tr("light"),
                                 theme.imported.join(QStringLiteral(", "))));
        if (!theme.derived.isEmpty())
            imported.append(tr("%1, made from those: %2").arg(theme.theme.name, theme.derived.join(QStringLiteral(", "))));
        if (!theme.theme.iconTheme.isEmpty())
            imported.append(tr("%1 asks for the icon theme \"%2\"").arg(theme.theme.name, theme.theme.iconTheme));
    }

    const bool ok = report.error.isEmpty();
    m_result = {
        {QStringLiteral("shown"), true},
        {QStringLiteral("ok"), ok},
        {QStringLiteral("title"), ok ? tr("Imported %1").arg(names.join(tr(" and "))) : report.error},
        {QStringLiteral("themes"), names},
        {QStringLiteral("imported"), ok ? imported : QStringList()},
        {QStringLiteral("dropped"), report.dropped},
    };

    if (ok) {
        m_themes->reload();
        // The variant that matches the system appearance, else the first.
        QString pick = names.constFirst();
        for (const theme::ImportedTheme &theme : report.themes) {
            if (theme.theme.dark == m_themes->systemDark()) {
                pick = theme.theme.name;
                break;
            }
        }
        m_themes->select(pick);
    }
    emit resultChanged();
}

void ThemeImport::dismiss()
{
    m_result.clear();
    emit resultChanged();
}
