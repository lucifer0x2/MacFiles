#include "ThemeManager.h"

#include "ThemeLoader.h"

#include <QDesktopServices>
#include <QDir>
#include <QSettings>
#include <QUrl>

#include <algorithm>

namespace theme {

namespace {

const QString kSettingsKey = QStringLiteral("theme/selection");
const QString kBuiltinDirectory = QStringLiteral(":/themes");

bool sameName(const QString &a, const QString &b)
{
    return a.compare(b, Qt::CaseInsensitive) == 0;
}

} // namespace

const QString ThemeManager::kLightName = QStringLiteral("Adwaita Light");
const QString ThemeManager::kDarkName = QStringLiteral("Adwaita Dark");

ThemeManager::ThemeManager(const QString &userDirectory, QSettings *settings, QObject *parent)
    : QObject(parent), m_userDirectory(userDirectory), m_settings(settings)
{
    if (m_settings)
        m_selection = m_settings->value(kSettingsKey).toString();
    reload();
}

void ThemeManager::reload()
{
    m_problems.clear();
    m_builtin = loadDirectory(kBuiltinDirectory, false, &m_problems);
    m_themes = m_builtin;

    const QList<ThemeData> userThemes = loadDirectory(m_userDirectory, true, &m_problems);
    for (ThemeData theme : userThemes) {
        const auto existing = std::find_if(m_themes.begin(), m_themes.end(), [&theme](const ThemeData &other) {
            return sameName(other.name, theme.name);
        });
        if (existing == m_themes.end()) {
            m_themes.append(theme);
        } else if (existing->user) {
            m_problems.append(QStringLiteral("%1: replaces \"%2\" from %3 (same name)")
                                  .arg(QFileInfo(theme.filePath).fileName(), existing->name,
                                       QFileInfo(existing->filePath).fileName()));
            *existing = theme;
        } else {
            theme.overridesBuiltin = true;
            *existing = theme;
        }
    }
    std::sort(m_themes.begin(), m_themes.end(), [](const ThemeData &a, const ThemeData &b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });

    emit themesChanged();
    applySelection();
}

void ThemeManager::select(const QString &name)
{
    const ThemeData *theme = name.isEmpty() ? nullptr : find(name);
    const QString selection = theme ? theme->name : QString();
    if (selection != m_selection) {
        m_selection = selection;
        if (m_settings)
            m_settings->setValue(kSettingsKey, m_selection);
        emit selectionChanged();
    }
    applySelection();
}

void ThemeManager::setSystemDark(bool dark)
{
    if (dark == m_systemDark)
        return;
    m_systemDark = dark;
    emit systemDarkChanged();
    applySelection();
}

void ThemeManager::revealUserDirectory()
{
    QDir().mkpath(m_userDirectory);
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_userDirectory));
}

const ThemeData *ThemeManager::find(const QString &name) const
{
    for (const ThemeData &theme : m_themes) {
        if (sameName(theme.name, name))
            return &theme;
    }
    return nullptr;
}

// Fills the tokens a theme leaves out from the built-in theme of the same appearance.
ThemeData ThemeManager::resolved(const ThemeData &theme) const
{
    ThemeData result = theme;
    const QString baseName = theme.dark ? kDarkName : kLightName;
    for (const ThemeData &base : m_builtin) {
        if (!sameName(base.name, baseName))
            continue;
        for (auto it = base.colors.begin(); it != base.colors.end(); ++it) {
            if (!result.colors.contains(it.key()))
                result.colors.insert(it.key(), it.value());
        }
        for (auto it = base.metrics.begin(); it != base.metrics.end(); ++it) {
            if (!result.metrics.contains(it.key()))
                result.metrics.insert(it.key(), it.value());
        }
    }
    return result;
}

void ThemeManager::applySelection()
{
    // A selected theme that no longer exists falls back to following the system.
    const ThemeData *theme = m_selection.isEmpty() ? nullptr : find(m_selection);
    if (!theme)
        theme = find(m_systemDark ? kDarkName : kLightName);
    if (!theme)
        return;
    m_current = resolved(*theme);
    emit currentChanged();
}

// The colors a theme card draws its miniature window with.
QVariantMap ThemeManager::previewOf(const ThemeData &theme) const
{
    const ThemeData full = resolved(theme);
    QVariantMap preview;
    for (const char *token : {"window_bg", "window_fg", "headerbar_bg", "sidebar_bg", "accent_bg", "border"})
        preview.insert(QLatin1String(token), full.colors.value(QLatin1String(token)));
    return preview;
}

// The themes Automatic uses are the ones carrying the built-in names, so an
// override of a built-in theme shows here too.
QVariantMap ThemeManager::automaticPreview() const
{
    QVariantMap result;
    if (const ThemeData *light = find(kLightName))
        result.insert(QStringLiteral("light"), previewOf(*light));
    if (const ThemeData *dark = find(kDarkName))
        result.insert(QStringLiteral("dark"), previewOf(*dark));
    return result;
}

QVariantList ThemeManager::themes() const
{
    QVariantList list;
    for (const ThemeData &theme : m_themes) {
        const QVariantMap preview = previewOf(theme);
        list.append(QVariantMap{
            {QStringLiteral("name"), theme.name},
            {QStringLiteral("author"), theme.author},
            {QStringLiteral("dark"), theme.dark},
            {QStringLiteral("user"), theme.user},
            {QStringLiteral("overridesBuiltin"), theme.overridesBuiltin},
            {QStringLiteral("iconTheme"), theme.iconTheme},
            {QStringLiteral("preview"), preview},
        });
    }
    return list;
}

QStringList ThemeManager::names() const
{
    QStringList list;
    for (const ThemeData &theme : m_themes)
        list.append(theme.name);
    return list;
}

QVariantMap ThemeManager::colors() const
{
    QVariantMap map;
    for (auto it = m_current.colors.begin(); it != m_current.colors.end(); ++it)
        map.insert(it.key(), it.value());
    return map;
}

QVariantMap ThemeManager::metrics() const
{
    QVariantMap map;
    for (auto it = m_current.metrics.begin(); it != m_current.metrics.end(); ++it)
        map.insert(it.key(), it.value());
    return map;
}

} // namespace theme
