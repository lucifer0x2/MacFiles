#pragma once

#include "FolderEntry.h"
#include "FolderSort.h"
#include "SearchEngine.h"

#include <QAbstractListModel>
#include <QDir>
#include <QFileSystemWatcher>
#include <QTimer>

namespace core {

// Lists one directory: folders first, then files, in the chosen sort order.
// Hidden entries are left out unless `showHidden` is set. `filter` narrows
// While `filter` or a search filter is set, the model lists search hits instead:
// the folder and its subfolders are searched to any depth and the hits are
// ordered by relevance (see `SearchMatcher`). The listing follows changes made
// to the folder on disk.
class FolderModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString path READ path WRITE setPath NOTIFY pathChanged FINAL)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged FINAL)
    Q_PROPERTY(int searchTypes READ searchTypes WRITE setSearchTypes NOTIFY searchFiltersChanged FINAL) // SearchType flags
    Q_PROPERTY(int searchPeriod READ searchPeriod WRITE setSearchPeriod NOTIFY searchFiltersChanged FINAL) // a SearchPeriod
    Q_PROPERTY(int searchDateField READ searchDateField WRITE setSearchDateField NOTIFY searchFiltersChanged FINAL)
    Q_PROPERTY(bool searchActive READ isSearchActive NOTIFY searchActiveChanged FINAL) // the listing is of search hits
    Q_PROPERTY(bool searching READ isSearching NOTIFY searchingChanged FINAL) // subfolders are still being searched
    Q_PROPERTY(int sortKey READ sortKey WRITE setSortKey NOTIFY sortChanged FINAL)
    Q_PROPERTY(bool sortDescending READ sortDescending WRITE setSortDescending NOTIFY sortChanged FINAL)
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY showHiddenChanged FINAL)
    Q_PROPERTY(bool canGoUp READ canGoUp NOTIFY pathChanged FINAL)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY pathChanged FINAL)
    Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY pathChanged FINAL)
    Q_PROPERTY(QString homePath READ homePath NOTIFY pathChanged FINAL)
    Q_PROPERTY(bool readable READ isReadable NOTIFY pathChanged FINAL) // false: the listing is not the folder's content
    Q_PROPERTY(QVariantList crumbs READ crumbs NOTIFY pathChanged FINAL) // of the path bar: {name, path}

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        IsDirRole,     // a folder that opens as one; false for packages (applications and alike)
        SizeRole,
        ModifiedRole,
        FilePathRole,
        IconNameRole,
        HiddenRole,    // shown only because hidden files are
        ThumbnailRole, // "<modification time>/<path>" for image files and packages, else empty
        LocationRole,  // of a search hit: its folder relative to the searched one, with a trailing "/"; empty for the folder's own items
    };

    explicit FolderModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString path() const { return m_path; }
    QString homePath() const { return m_home; }
    QString filter() const { return m_filter; }
    int searchTypes() const { return m_query.types; }
    int searchPeriod() const { return static_cast<int>(m_query.period); }
    int searchDateField() const { return static_cast<int>(m_query.dateField); }
    bool isSearchActive() const { return m_searchActive; }
    bool isSearching() const { return m_searchDelay.isActive() || m_search.isRunning(); }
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
    void setSearchTypes(int types);
    void setSearchPeriod(int period);
    void setSearchDateField(int field);
    // Ends the search: no text, no filters.
    Q_INVOKABLE void clearSearch();
    // The fd binary that searches subfolders; see `SearchEngine`.
    void setSearchProgram(const QString &program) { m_search.setProgram(program); }
    void setSortKey(int key);
    void setSortDescending(bool descending);
    void setShowHidden(bool show);

    Q_INVOKABLE void open(int row); // enters the folder at `row`; files and packages are ignored
    Q_INVOKABLE QString pathAt(int row) const;
    Q_INVOKABLE bool isDirAt(int row) const; // as IsDirRole: false for packages
    Q_INVOKABLE bool isPackageAt(int row) const;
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
    void searchFiltersChanged();
    void searchActiveChanged();
    void searchingChanged();
    void sortChanged();
    void showHiddenChanged();

private:
    bool show(const QString &path);
    void refresh();
    void search();
    void addHits(const QList<FolderEntry> &hits);
    void setSearchActive(bool active);
    QDir::Filters listingFilters() const;

    QString m_path;
    QString m_home;
    QStringList m_back;
    QStringList m_forward;
    QString m_filter;
    SearchQuery m_query; // text and location are filled in when a search starts
    bool m_searchActive = false;
    SearchEngine m_search;
    QTimer m_searchDelay; // subfolders are searched once typing pauses
    QStringList m_searchFolders; // the subfolders the delayed search walks
    SortKey m_sortKey = SortKey::Name;
    bool m_sortDescending = false;
    bool m_showHidden = false;
    QList<FolderEntry> m_entries;
    QFileSystemWatcher m_watcher;
    QTimer m_refreshTimer; // coalesces bursts of change notifications
};

} // namespace core
