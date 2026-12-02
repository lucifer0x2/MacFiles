#pragma once

#include "ThemeData.h"

#include <QList>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class QSettings;

namespace theme {

// Registry of built-in and user themes plus the current selection.
// Built-in themes come from the `:/themes` resource; user themes from
// `userDirectory`. A user theme whose name equals a built-in name
// (case-insensitive) replaces it.
class ThemeManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList themes READ themes NOTIFY themesChanged)
    Q_PROPERTY(QStringList problems READ problems NOTIFY themesChanged)
    // What "Automatic" switches between: {light, dark}, each a preview as in `themes`.
    Q_PROPERTY(QVariantMap automaticPreview READ automaticPreview NOTIFY themesChanged)
    Q_PROPERTY(QString selection READ selection WRITE select NOTIFY selectionChanged)
    Q_PROPERTY(QString currentName READ currentName NOTIFY currentChanged)
    Q_PROPERTY(bool dark READ isDark NOTIFY currentChanged)
    // The icon theme the current theme names (format 2), as written; empty when none.
    Q_PROPERTY(QString iconTheme READ iconTheme NOTIFY currentChanged)
    Q_PROPERTY(QVariantMap colors READ colors NOTIFY currentChanged)
    Q_PROPERTY(QVariantMap metrics READ metrics NOTIFY currentChanged)
    Q_PROPERTY(bool systemDark READ systemDark WRITE setSystemDark NOTIFY systemDarkChanged)
    Q_PROPERTY(QString userDirectory READ userDirectory CONSTANT)

public:
    static const QString kLightName;
    static const QString kDarkName;

    // `settings` may be null; then the selection is not persisted.
    explicit ThemeManager(const QString &userDirectory, QSettings *settings = nullptr,
                          QObject *parent = nullptr);

    QVariantList themes() const;
    QStringList problems() const { return m_problems; }
    QVariantMap automaticPreview() const;
    QString selection() const { return m_selection; } // empty = follow the system
    QString currentName() const { return m_current.name; }
    bool isDark() const { return m_current.dark; }
    QString iconTheme() const { return m_current.iconTheme; }
    // Names of every theme that can be picked, built-in and user.
    QStringList names() const;
    QVariantMap colors() const;
    QVariantMap metrics() const;
    bool systemDark() const { return m_systemDark; }
    QString userDirectory() const { return m_userDirectory; }

    void select(const QString &name);
    void setSystemDark(bool dark);

    Q_INVOKABLE void reload();
    Q_INVOKABLE void revealUserDirectory();

signals:
    void themesChanged();
    void selectionChanged();
    void currentChanged();
    void systemDarkChanged();

private:
    const ThemeData *find(const QString &name) const;
    ThemeData resolved(const ThemeData &theme) const;
    QVariantMap previewOf(const ThemeData &theme) const;
    void applySelection();

    QString m_userDirectory;
    QSettings *m_settings;
    QList<ThemeData> m_builtin; // complete, never overridden; fallback source
    QList<ThemeData> m_themes;  // what the user can pick, sorted by name
    QStringList m_problems;
    QString m_selection;
    ThemeData m_current;
    bool m_systemDark = false;
};

} // namespace theme
