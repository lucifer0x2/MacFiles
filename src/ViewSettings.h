#pragma once

#include <QObject>

class QSettings;

// How the current folder is shown: list or grid, the zoom level of each, the
// sort order and whether hidden files appear. Remembered between runs when a
// QSettings is given. Sizes and levels are those of upstream Nautilus.
class ViewSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool grid READ isGrid WRITE setGrid NOTIFY gridChanged)
    Q_PROPERTY(int iconSize READ iconSize NOTIFY zoomChanged) // of the current view, in points
    Q_PROPERTY(bool canZoomIn READ canZoomIn NOTIFY zoomChanged)
    Q_PROPERTY(bool canZoomOut READ canZoomOut NOTIFY zoomChanged)
    Q_PROPERTY(int sortKey READ sortKey NOTIFY sortChanged) // a core::SortKey
    Q_PROPERTY(bool sortDescending READ sortDescending NOTIFY sortChanged)
    // As dragged by the user, in points; 0 for the default width.
    Q_PROPERTY(int sidebarWidth READ sidebarWidth WRITE setSidebarWidth NOTIFY sidebarWidthChanged)
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY showHiddenChanged)

public:
    explicit ViewSettings(QSettings *settings = nullptr, QObject *parent = nullptr);

    bool isGrid() const { return m_grid; }
    int iconSize() const;
    bool canZoomIn() const;
    bool canZoomOut() const { return level() > 0; }
    int sortKey() const { return m_sortKey; }
    bool sortDescending() const { return m_sortDescending; }
    bool showHidden() const { return m_showHidden; }

    void setGrid(bool grid);
    void setShowHidden(bool show);
    int sidebarWidth() const { return m_sidebarWidth; }
    void setSidebarWidth(int width);

    Q_INVOKABLE void zoomIn();
    Q_INVOKABLE void zoomOut();
    Q_INVOKABLE void resetZoom();
    Q_INVOKABLE void setSort(int key, bool descending);
    // A click on a column header: sorts by that column, or reverses the
    // order when the view is already sorted by it.
    Q_INVOKABLE void sortByColumn(int key);

signals:
    void gridChanged();
    void zoomChanged();
    void sortChanged();
    void showHiddenChanged();
    void sidebarWidthChanged();

private:
    int level() const { return m_grid ? m_gridLevel : m_listLevel; }
    void setLevel(int level);
    void save(const char *key, const QVariant &value);

    QSettings *m_settings;
    bool m_grid = true;
    int m_gridLevel = 2;
    int m_listLevel = 1;
    int m_sortKey = 0;
    bool m_sortDescending = false;
    bool m_showHidden = false;
    int m_sidebarWidth = 0;
};
