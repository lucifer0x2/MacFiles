#include "ViewSettings.h"

#include <QSettings>

#include <algorithm>
#include <array>

namespace {

// NAUTILUS_GRID_ICON_SIZE_* and NAUTILUS_LIST_ICON_SIZE_* in upstream's
// nautilus-enums.h. The default levels are upstream's "medium".
constexpr std::array<int, 5> kGridSizes = {48, 64, 96, 168, 256};
constexpr std::array<int, 3> kListSizes = {16, 32, 64};
constexpr int kDefaultGridLevel = 2;
constexpr int kDefaultListLevel = 1;
constexpr int kLastSortKey = 3;

} // namespace

ViewSettings::ViewSettings(QSettings *settings, QObject *parent) : QObject(parent), m_settings(settings)
{
    if (!m_settings)
        return;
    m_grid = m_settings->value("view/grid", true).toBool();
    m_gridLevel = std::clamp(m_settings->value("view/gridZoom", kDefaultGridLevel).toInt(), 0, int(kGridSizes.size()) - 1);
    m_listLevel = std::clamp(m_settings->value("view/listZoom", kDefaultListLevel).toInt(), 0, int(kListSizes.size()) - 1);
    m_sortKey = std::clamp(m_settings->value("view/sortKey", 0).toInt(), 0, kLastSortKey);
    m_sortDescending = m_settings->value("view/sortDescending", false).toBool();
    m_showHidden = m_settings->value("view/showHidden", false).toBool();
    m_sidebarWidth = std::max(0, m_settings->value("view/sidebarWidth", 0).toInt());
}

void ViewSettings::setSidebarWidth(int width)
{
    width = std::max(0, width);
    if (width == m_sidebarWidth)
        return;
    m_sidebarWidth = width;
    save("view/sidebarWidth", width);
    emit sidebarWidthChanged();
}

int ViewSettings::iconSize() const
{
    return m_grid ? kGridSizes[m_gridLevel] : kListSizes[m_listLevel];
}

bool ViewSettings::canZoomIn() const
{
    return level() < int(m_grid ? kGridSizes.size() : kListSizes.size()) - 1;
}

void ViewSettings::setGrid(bool grid)
{
    if (grid == m_grid)
        return;
    m_grid = grid;
    save("view/grid", grid);
    emit gridChanged();
    emit zoomChanged(); // the other view has its own level
}

void ViewSettings::setShowHidden(bool show)
{
    if (show == m_showHidden)
        return;
    m_showHidden = show;
    save("view/showHidden", show);
    emit showHiddenChanged();
}

void ViewSettings::zoomIn()
{
    if (canZoomIn())
        setLevel(level() + 1);
}

void ViewSettings::zoomOut()
{
    if (canZoomOut())
        setLevel(level() - 1);
}

void ViewSettings::resetZoom()
{
    setLevel(m_grid ? kDefaultGridLevel : kDefaultListLevel);
}

void ViewSettings::setLevel(int level)
{
    if (level == this->level())
        return;
    (m_grid ? m_gridLevel : m_listLevel) = level;
    save(m_grid ? "view/gridZoom" : "view/listZoom", level);
    emit zoomChanged();
}

void ViewSettings::setSort(int key, bool descending)
{
    key = std::clamp(key, 0, kLastSortKey);
    if (key == m_sortKey && descending == m_sortDescending)
        return;
    m_sortKey = key;
    m_sortDescending = descending;
    save("view/sortKey", key);
    save("view/sortDescending", descending);
    emit sortChanged();
}

void ViewSettings::sortByColumn(int key)
{
    setSort(key, key == m_sortKey && !m_sortDescending);
}

void ViewSettings::save(const char *key, const QVariant &value)
{
    if (m_settings)
        m_settings->setValue(QLatin1String(key), value);
}
