#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>

#include <memory>

class QSettings;
namespace core {
class IconThemeLibrary;
}

// The icon theme in use: the bundled Adwaita icons or a freedesktop icon
// theme installed in `directory` (~/.macfiles/icons). The picker's choice is
// remembered; "Automatic" (empty) takes the icon theme the color theme names,
// else Adwaita. Icons are drawn by IconProvider; QML builds their URLs from
// `currentKey`, which changes with the theme and on every reload, so visible
// icons are fetched again.
class IconThemes : public QObject
{
    Q_OBJECT
    // Installed themes the picker offers: {id, name, comment, key}.
    Q_PROPERTY(QVariantList themes READ themes NOTIFY themesChanged FINAL)
    Q_PROPERTY(QStringList problems READ problems NOTIFY problemsChanged FINAL)
    // "" = automatic, kAdwaita, or the id (folder name) of an installed theme.
    Q_PROPERTY(QString selection READ selection WRITE select NOTIFY selectionChanged FINAL)
    Q_PROPERTY(QString currentName READ currentName NOTIFY currentChanged FINAL)
    Q_PROPERTY(QString currentKey READ currentKey NOTIFY currentChanged FINAL)
    Q_PROPERTY(QString adwaitaKey READ adwaitaKey NOTIFY themesChanged FINAL)
    // What Automatic takes now: the color theme's icon theme when installed, else Adwaita.
    Q_PROPERTY(QString automaticName READ automaticName NOTIFY currentChanged FINAL)
    Q_PROPERTY(QString automaticKey READ automaticKey NOTIFY currentChanged FINAL)
    Q_PROPERTY(QString directory READ directory CONSTANT FINAL)

public:
    static const QString kAdwaita;

    // `settings` may be null; then the choice is not remembered.
    explicit IconThemes(const QString &directory, QSettings *settings = nullptr, QObject *parent = nullptr);
    ~IconThemes() override;

    std::shared_ptr<const core::IconThemeLibrary> library() const;

    QVariantList themes() const;
    QStringList problems() const { return m_problems + m_requestProblems; }
    // A remembered choice that is not installed now reads as Automatic, and is kept.
    QString selection() const { return m_selectionInstalled ? m_selection : QString(); }
    QString currentName() const { return nameOf(m_current); }
    QString currentKey() const { return keyFor(m_current); }
    QString adwaitaKey() const { return keyFor(QString()); }
    QString automaticName() const;
    QString automaticKey() const;
    QString directory() const { return m_directory; }

    void select(const QString &selection);
    // The icon theme named by the current color theme (`iconTheme`), for Automatic.
    void setRequested(const QString &colorTheme, const QString &iconTheme);

    Q_INVOKABLE void reload();
    Q_INVOKABLE void revealDirectory();

    // The URL part naming a theme: the reload generation, then the theme's id
    // in hex (none for the bundled icons). parseKey reads it back.
    QString keyFor(const QString &themeId) const;
    static QString parseKey(const QString &key);

signals:
    void themesChanged();
    void problemsChanged();
    void selectionChanged();
    void currentChanged();

private:
    void apply();
    QString nameOf(const QString &id) const;

    QString m_directory;
    QSettings *m_settings;
    std::shared_ptr<core::IconThemeLibrary> m_library;
    QStringList m_problems;
    QStringList m_requestProblems;
    QString m_selection;
    bool m_selectionInstalled = true;
    QString m_requestedTheme; // as the color theme writes it
    QString m_requestingTheme; // the color theme's name, for problems
    QString m_current;        // id of the theme in use; empty = bundled Adwaita
    int m_generation = 0;
};
