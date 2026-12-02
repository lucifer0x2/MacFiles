#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantMap>

#include <functional>

class QSettings;
namespace core {
class FileOperations;
}

// What the app can do with the Trash beyond browsing it: put back the items it
// trashed itself, and empty it. macOS does not tell where other items came
// from, so only this app's own can be restored; where each was is remembered
// between runs when a QSettings is given.
class TrashBin : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString path READ path CONSTANT)

public:
    // Empties the Trash for good. Replaceable so tests delete nothing.
    using EmptyFunction = std::function<bool(QString *error)>;

    TrashBin(core::FileOperations *operations, const QString &home, QSettings *settings = nullptr,
             QObject *parent = nullptr);

    QString path() const { return m_path; }
    void setEmptyFunction(EmptyFunction function);

    Q_INVOKABLE bool holds(const QString &path) const; // the Trash itself or something in it
    // True when every one of `paths` was trashed by this app and can go back.
    Q_INVOKABLE bool canRestore(const QStringList &paths) const;
    Q_INVOKABLE void restore(const QStringList &paths);
    // Deletes everything in the Trash for good; `emptied` or `emptyFailed` follows.
    Q_INVOKABLE void empty();
    Q_INVOKABLE void openPrivacySettings(); // where Full Disk Access is granted

signals:
    void emptied();
    void emptyFailed(const QString &message);

private:
    void remember(const QStringList &originals, const QStringList &pathsInTrash);
    void save();

    core::FileOperations *m_operations;
    QSettings *m_settings;
    QString m_path;
    QVariantMap m_origins; // path in the Trash -> where the item was
    EmptyFunction m_empty;
};
