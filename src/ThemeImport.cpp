#include "ThemeImport.h"

#include "platform/macos/OpenPanel.h"
#include "theme/GnomeThemeImporter.h"
#include "theme/ThemeManager.h"

#include <QFileInfo>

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

    // `themes` holds what was written, also when a later file failed: reload
    // so the list matches the disk, and report only what the reload found.
    if (!report.themes.isEmpty())
        m_themes->reload();
    const QStringList available = m_themes->names();
    QStringList names;
    QStringList imported;
    QStringList dropped = report.dropped;
    QString pick;
    bool matched = false;
    for (const theme::ImportedTheme &theme : report.themes) {
        if (!available.contains(theme.theme.name)) {
            dropped.append(tr("%1 was written but does not load").arg(QFileInfo(theme.filePath).fileName()));
            continue;
        }
        names.append(theme.theme.name);
        imported.append(tr("%1 (%2): %3")
                            .arg(theme.theme.name, theme.theme.dark ? tr("dark") : tr("light"),
                                 theme.imported.join(QStringLiteral(", "))));
        if (!theme.derived.isEmpty())
            imported.append(tr("%1, made from those: %2").arg(theme.theme.name, theme.derived.join(QStringLiteral(", "))));
        if (!theme.theme.iconTheme.isEmpty())
            imported.append(tr("%1 asks for the icon theme \"%2\"").arg(theme.theme.name, theme.theme.iconTheme));
        // The variant that matches the system appearance, else the first.
        if (names.size() == 1 || (theme.theme.dark == m_themes->systemDark() && !matched)) {
            pick = theme.theme.name;
            matched = theme.theme.dark == m_themes->systemDark();
        }
    }

    const bool ok = report.error.isEmpty() && names.size() == report.themes.size();
    QString title;
    if (names.isEmpty())
        title = report.error.isEmpty() ? tr("The imported themes do not load") : report.error;
    else if (ok)
        title = tr("Imported %1").arg(names.join(tr(" and ")));
    else
        title = tr("Imported %1 only. %2").arg(names.join(tr(" and ")), report.error);
    m_result = {
        {QStringLiteral("shown"), true},
        {QStringLiteral("ok"), ok},
        {QStringLiteral("title"), title},
        {QStringLiteral("themes"), names},
        {QStringLiteral("imported"), imported},
        {QStringLiteral("dropped"), dropped},
    };

    if (!pick.isEmpty())
        m_themes->select(pick);
    emit resultChanged();
}

void ThemeImport::dismiss()
{
    m_result.clear();
    emit resultChanged();
}
