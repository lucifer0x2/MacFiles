#pragma once

#include <QObject>
#include <QStringList>

// Files on the system clipboard, shared with Finder and other apps.
// "Cut" is remembered here: the system clipboard has no such notion, so a cut
// only becomes a move when it is pasted inside this app.
class FileClipboard : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool canPaste READ canPaste NOTIFY changed)
    Q_PROPERTY(QStringList cutPaths READ cutPaths NOTIFY changed)

public:
    explicit FileClipboard(QObject *parent = nullptr);

    bool canPaste() const { return !paths().isEmpty(); }
    QStringList cutPaths() const { return m_cutPaths; }

    Q_INVOKABLE QStringList paths() const; // local files currently on the clipboard
    Q_INVOKABLE bool isCut() const { return !m_cutPaths.isEmpty(); }
    Q_INVOKABLE void copy(const QStringList &paths);
    Q_INVOKABLE void cut(const QStringList &paths);
    Q_INVOKABLE void clear();

signals:
    void changed();

private:
    void put(const QStringList &paths);

    QStringList m_cutPaths;
};
