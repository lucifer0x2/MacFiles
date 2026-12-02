#include "IconThemes.h"

#include "core/IconTheme.h"

#include <QDesktopServices>
#include <QDir>
#include <QSettings>
#include <QUrl>
#include <QVariantMap>

namespace {

const QString kSettingsKey = QStringLiteral("icons/selection");

bool sameName(const QString &a, const QString &b)
{
    return a.compare(b, Qt::CaseInsensitive) == 0;
}

// Themes that exist to be inherited from, not picked.
bool offered(const core::IconThemeIndex &theme)
{
    return !theme.hidden && !sameName(theme.id, QStringLiteral("hicolor")) && !sameName(theme.id, QStringLiteral("default"))
           && !sameName(theme.id, IconThemes::kAdwaita);
}

} // namespace

const QString IconThemes::kAdwaita = QStringLiteral("Adwaita");

IconThemes::IconThemes(const QString &directory, QSettings *settings, QObject *parent)
    : QObject(parent), m_directory(directory), m_settings(settings),
      m_library(std::make_shared<core::IconThemeLibrary>(directory))
{
    if (m_settings)
        m_selection = m_settings->value(kSettingsKey).toString();
    reload();
}

IconThemes::~IconThemes() = default;

std::shared_ptr<const core::IconThemeLibrary> IconThemes::library() const
{
    return m_library;
}

void IconThemes::reload()
{
    m_problems.clear();
    m_library->rescan(&m_problems);
    ++m_generation;
    emit themesChanged();
    emit problemsChanged();
    apply();
}

void IconThemes::revealDirectory()
{
    QDir().mkpath(m_directory);
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_directory));
}

QVariantList IconThemes::themes() const
{
    QVariantList list;
    const QList<core::IconThemeIndex> themes = m_library->themes();
    for (const core::IconThemeIndex &theme : themes) {
        if (!offered(theme))
            continue;
        list.append(QVariantMap{
            {QStringLiteral("id"), theme.id},
            {QStringLiteral("name"), theme.name},
            {QStringLiteral("comment"), theme.comment},
            {QStringLiteral("key"), keyFor(theme.id)},
        });
    }
    return list;
}

QString IconThemes::nameOf(const QString &id) const
{
    if (id.isEmpty() || sameName(id, kAdwaita))
        return kAdwaita;
    const QList<core::IconThemeIndex> themes = m_library->themes();
    for (const core::IconThemeIndex &theme : themes) {
        if (theme.id == id)
            return theme.name;
    }
    return id;
}

QString IconThemes::automaticName() const
{
    return nameOf(m_library->resolveId(m_requestedTheme));
}

QString IconThemes::automaticKey() const
{
    return keyFor(m_library->resolveId(m_requestedTheme));
}

void IconThemes::select(const QString &selection)
{
    QString value = selection;
    if (sameName(value, kAdwaita))
        value = kAdwaita;
    else if (!value.isEmpty())
        value = m_library->resolveId(value);
    if (value != m_selection) {
        m_selection = value;
        if (m_settings)
            m_settings->setValue(kSettingsKey, m_selection);
        emit selectionChanged();
    }
    apply();
}

void IconThemes::setRequested(const QString &colorTheme, const QString &iconTheme)
{
    if (colorTheme == m_requestingTheme && iconTheme == m_requestedTheme)
        return;
    m_requestingTheme = colorTheme;
    m_requestedTheme = iconTheme;
    apply();
}

// The picker's choice wins; Automatic, or a choice that is no longer
// installed, takes the color theme's icon theme, else the bundled Adwaita.
void IconThemes::apply()
{
    QString current;
    QStringList requestProblems;
    const bool installed = m_selection.isEmpty() || m_selection == kAdwaita || !m_library->resolveId(m_selection).isEmpty();
    if (installed != m_selectionInstalled) {
        m_selectionInstalled = installed;
        emit selectionChanged();
    }
    if (m_selection == kAdwaita) {
        current = m_library->resolveId(kAdwaita);
    } else if (!m_selection.isEmpty() && !m_library->resolveId(m_selection).isEmpty()) {
        current = m_library->resolveId(m_selection);
    } else if (!m_requestedTheme.isEmpty()) {
        current = m_library->resolveId(m_requestedTheme);
        if (current.isEmpty() && !sameName(m_requestedTheme, kAdwaita))
            requestProblems.append(QStringLiteral("Theme \"%1\" asks for the icon theme \"%2\", which is not installed; "
                                                  "Adwaita is used")
                                       .arg(m_requestingTheme, m_requestedTheme));
    }
    if (requestProblems != m_requestProblems) {
        m_requestProblems = requestProblems;
        emit problemsChanged();
    }
    m_current = current;
    emit currentChanged(); // also after a reload: the key carries the generation
}

QString IconThemes::keyFor(const QString &themeId) const
{
    return QString::number(m_generation) + QLatin1Char('-') + QString::fromLatin1(themeId.toUtf8().toHex());
}

QString IconThemes::parseKey(const QString &key)
{
    const qsizetype dash = key.indexOf(QLatin1Char('-'));
    if (dash < 0)
        return {};
    return QString::fromUtf8(QByteArray::fromHex(key.mid(dash + 1).toLatin1()));
}
