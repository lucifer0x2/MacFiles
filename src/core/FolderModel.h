#pragma once

#include <QAbstractListModel>
#include <QFileInfoList>
#include <QFileSystemWatcher>
#include <QTimer>

namespace core {

// Lists one directory: folders first, then files, hidden entries left out.
// `filter` narrows the listing to names containing the text. The listing
// follows changes made to the folder on disk.
class FolderModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString path READ path WRITE setPath NOTIFY pathChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(bool canGoUp READ canGoUp NOTIFY pathChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY pathChanged)
    Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY pathChanged)
    Q_PROPERTY(QStringList segments READ segments NOTIFY pathChanged)

public:
    enum Role { NameRole = Qt::UserRole + 1, IsDirRole, SizeRole, ModifiedRole, FilePathRole };

    explicit FolderModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString path() const { return m_path; }
    QString filter() const { return m_filter; }
    bool canGoUp() const;
    bool canGoBack() const { return !m_back.isEmpty(); }
    bool canGoForward() const { return !m_forward.isEmpty(); }
    QStringList segments() const;

    void setPath(const QString &path); // records the previous folder in the history
    void setFilter(const QString &filter);

    Q_INVOKABLE void open(int row); // enters the folder at `row`; files are ignored for now
    Q_INVOKABLE QString pathAt(int row) const;
    Q_INVOKABLE bool isDirAt(int row) const;
    Q_INVOKABLE int rowOf(const QString &path) const;
    Q_INVOKABLE void goUp();

    // Re-reads the folder now instead of waiting for the file-system watcher,
    // whose notifications can lag by up to a second.
    void refreshNow();
    Q_INVOKABLE void goBack();
    Q_INVOKABLE void goForward();

signals:
    void pathChanged();
    void filterChanged();

private:
    bool show(const QString &path);
    void refresh();

    QString m_path;
    QStringList m_back;
    QStringList m_forward;
    QString m_filter;
    QFileInfoList m_entries;
    QFileSystemWatcher m_watcher;
    QTimer m_refreshTimer; // coalesces bursts of change notifications
};

} // namespace core
