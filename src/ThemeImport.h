#pragma once

#include <QObject>
#include <QVariantMap>

#include <functional>

namespace theme {
class ThemeManager;
}

// Settings ▸ Import GNOME Theme…: asks for a GNOME theme folder or .css file,
// writes the color themes made from it into the user theme folder
// (theme::importGnomeTheme), reloads and selects, among the ones that loaded,
// the one that matches the system appearance. `result` says what was
// imported and what was dropped; a partial import is reported as such.
class ThemeImport : public QObject
{
    Q_OBJECT
    // {shown, ok, title, themes: [names], imported: [lines], dropped: [lines]}; empty when dismissed
    Q_PROPERTY(QVariantMap result READ result NOTIFY resultChanged FINAL)

public:
    // Returns the chosen path, or an empty string when cancelled.
    using ChooseFunction = std::function<QString()>;

    explicit ThemeImport(theme::ThemeManager *themes, QObject *parent = nullptr);

    QVariantMap result() const { return m_result; }

    // Tests stand in for the system Open panel.
    void setChooseFunction(ChooseFunction choose) { m_choose = std::move(choose); }

    Q_INVOKABLE void choose();
    Q_INVOKABLE void importFrom(const QString &path);
    Q_INVOKABLE void dismiss();

signals:
    void resultChanged();

private:
    theme::ThemeManager *m_themes;
    ChooseFunction m_choose;
    QVariantMap m_result;
};
