#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>

class QSettings;

// Folders the user keeps in the sidebar, in the order they were added.
// Remembered between runs when a QSettings is given.
class Bookmarks : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList list READ list NOTIFY changed) // {name, icon, path}

public:
    explicit Bookmarks(QSettings *settings = nullptr, QObject *parent = nullptr);

    QVariantList list() const;
    QStringList paths() const { return m_paths; }

    Q_INVOKABLE bool contains(const QString &path) const;
    Q_INVOKABLE void add(const QString &path); // a folder; ignored when already there
    Q_INVOKABLE void remove(const QString &path);
    Q_INVOKABLE void move(int from, int to); // to another place in the list

signals:
    void changed();

private:
    void save();

    QSettings *m_settings;
    QStringList m_paths;
};
