#pragma once

#include "FolderEntry.h"
#include "FolderSort.h"

#include <QAbstractListModel>
#include <QFileSystemWatcher>
#include <QTimer>

namespace core {

// Lists one directory: folders first, then files, in the chosen sort order.
// Hidden entries are left out unless `showHidden` is set. `filter` narrows
// the listing to names containing the text. The listing follows changes made
// to the folder on disk.
class FolderModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString path READ path WRITE setPath NOTIFY pathChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(int sortKey READ sortKey WRITE setSortKey NOTIFY sortChanged)
    Q_PROPERTY(bool sortDescending READ sortDescending WRITE setSortDescending NOTIFY sortChanged)
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY showHiddenChanged)
    Q_PROPERTY(bool canGoUp READ canGoUp NOTIFY pathChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY pathChanged)
    Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY pathChanged)
    Q_PROPERTY(QString homePath READ homePath NOTIFY pathChanged)
    Q_PROPERTY(bool readable READ isReadable NOTIFY pathChanged) // false: the listing is not the folder's content
    Q_PROPERTY(QVariantList crumbs READ crumbs NOTIFY pathChanged) // of the path bar: {name, path}

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        IsDirRole,
        SizeRole,
        ModifiedRole,
        FilePathRole,
        IconNameRole,
        HiddenRole,    // shown only because hidden files are
        ThumbnailRole, // "<modification time>/<path>" for image files, else empty
    };

    explicit FolderModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString path() const { return m_path; }
    QString homePath() const { return m_home; }
    QString filter() const { return m_filter; }
    int sortKey() const { return static_cast<int>(m_sortKey); } // a core::SortKey
    bool sortDescending() const { return m_sortDescending; }
    bool showHidden() const { return m_showHidden; }
    bool canGoUp() const;
    bool canGoBack() const { return !m_back.isEmpty(); }
    bool canGoForward() const { return !m_forward.isEmpty(); }
    bool isReadable() const;
    QVariantList crumbs() const;

    void setPath(const QString &path); // records the previous folder in the history
    // The folder shown as "Home" in the path bar and meant by "~"; the user's by default.
    void setHomePath(const QString &path);
    void setFilter(const QString &filter);
    void setSortKey(int key);
    void setSortDescending(bool descending);
    void setShowHidden(bool show);

    Q_INVOKABLE void open(int row); // enters the folder at `row`; files are ignored for now
    Q_INVOKABLE QString pathAt(int row) const;
    Q_INVOKABLE bool isDirAt(int row) const;
    Q_INVOKABLE int rowOf(const QString &path) const;
    Q_INVOKABLE void goUp();
    // Goes to a location as typed by the user. False when nothing exists there.
    Q_INVOKABLE bool goTo(const QString &location);

    // Re-reads the folder now instead of waiting for the file-system watcher,
    // whose notifications can lag by up to a second.
    void refreshNow();
    Q_INVOKABLE void goBack();
    Q_INVOKABLE void goForward();

signals:
    void pathChanged();
    void filterChanged();
    void sortChanged();
    void showHiddenChanged();

private:
    bool show(const QString &path);
    void refresh();

    QString m_path;
    QString m_home;
    QStringList m_back;
    QStringList m_forward;
    QString m_filter;
    SortKey m_sortKey = SortKey::Name;
    bool m_sortDescending = false;
    bool m_showHidden = false;
    QList<FolderEntry> m_entries;
    QFileSystemWatcher m_watcher;
    QTimer m_refreshTimer; // coalesces bursts of change notifications
};

} // namespace core
