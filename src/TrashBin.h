#pragma once

#include <QHash>
#include <QObject>
#include <QStringList>

#include <functional>

class QSettings;
namespace core {
class FileOperations;
}

// What the app can do with the Trash beyond browsing it: put back the items it
// trashed itself, and empty it. macOS does not tell where other items came
// from, so only this app's own can be restored; where each was is remembered
// between runs when a QSettings is given, with what tells that item from one
// that later takes its place in the Trash.
class TrashBin : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString path READ path CONSTANT)

public:
    // Called once when emptying ends, on this object's thread.
    using EmptyFinished = std::function<void(bool emptied, const QString &error)>;
    // Starts emptying the Trash for good and calls `finished` when it ends,
    // possibly before returning. Replaceable so tests delete nothing.
    using EmptyFunction = std::function<void(EmptyFinished finished)>;
    // The same for a fake that answers at once.
    using ImmediateEmptyFunction = std::function<bool(QString *error)>;

    TrashBin(core::FileOperations *operations, const QString &home, QSettings *settings = nullptr,
             QObject *parent = nullptr);

    QString path() const { return m_path; }
    // Replaces the whole emptying, the check of the home folder included.
    void setEmptyFunction(EmptyFunction function);
    void setEmptyFunction(ImmediateEmptyFunction function);
    // Replaces only the request to Finder; the check of the home folder stays.
    void setFinderFunction(EmptyFunction function);

    Q_INVOKABLE bool holds(const QString &path) const; // the Trash itself or something in it
    // True when every one of `paths` was trashed by this app and can go back.
    Q_INVOKABLE bool canRestore(const QStringList &paths) const;
    Q_INVOKABLE void restore(const QStringList &paths);
    // Deletes everything in the Trash for good. Returns at once; `emptied` or
    // `emptyFailed` follows. Does nothing while an emptying is under way.
    Q_INVOKABLE void empty();
    Q_INVOKABLE void openPrivacySettings(); // where Full Disk Access is granted

signals:
    void emptied();
    void emptyFailed(const QString &message);

private:
    struct Origin
    {
        QString path;     // where the item was
        QString identity; // platform::fileIdentity of the item in the Trash
    };

    void remember(const QStringList &originals, const QStringList &pathsInTrash);
    bool isCurrent(const QString &pathInTrash) const;
    bool pruneStale();
    void finishEmpty(bool done, const QString &error);
    void save();

    core::FileOperations *m_operations;
    QSettings *m_settings;
    QString m_path;
    QHash<QString, Origin> m_origins; // by path in the Trash
    EmptyFunction m_empty;
    EmptyFunction m_finder;
    bool m_finderOwnsIt = false;
    bool m_emptying = false;
};
