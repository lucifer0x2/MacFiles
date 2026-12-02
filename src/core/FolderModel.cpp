#include "FolderModel.h"

#include "Location.h"
#include "Packages.h"
#include "Places.h"
#include "SearchMatcher.h"
#include "Volumes.h"

#include <QDir>
#include <QLocale>

#include <algorithm>

namespace core {

namespace {

constexpr int SearchDelay = 500; // ms; upstream waits as long before crawling subfolders

} // namespace

FolderModel::FolderModel(QObject *parent) : QAbstractListModel(parent)
{
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(100);
    connect(&m_refreshTimer, &QTimer::timeout, this, &FolderModel::refresh);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_refreshTimer, qOverload<>(&QTimer::start));
    m_searchDelay.setSingleShot(true);
    m_searchDelay.setInterval(SearchDelay);
    connect(&m_searchDelay, &QTimer::timeout, this, [this] {
        m_search.start(m_query, m_searchFolders);
        emit searchingChanged();
    });
    connect(&m_search, &SearchEngine::hitsFound, this, &FolderModel::addHits);
    connect(&m_search, &SearchEngine::finished, this, &FolderModel::searchingChanged);
    m_home = QDir::homePath();
    setPath(m_home);
}

int FolderModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
}

QVariant FolderModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return {};
    const FolderEntry &entry = m_entries.at(index.row());
    const QFileInfo &info = entry.info;
    switch (role) {
    case NameRole:
        return info.fileName();
    case IsDirRole: // what opens as a folder: a package opens with its app
        return info.isDir() && !entry.package;
    case SizeRole:
        return info.isDir() ? QString() : QLocale().formattedDataSize(info.size());
    case FilePathRole:
        return info.absoluteFilePath();
    case ModifiedRole:
        return QLocale().toString(info.lastModified(), QLocale::ShortFormat);
    case HiddenRole:
        return entry.hidden;
    case IconNameRole:
        return entry.iconName;
    case ThumbnailRole:
        return entry.image || entry.package ? QString::number(info.lastModified().toMSecsSinceEpoch()) + QLatin1Char('/')
                                 + info.absoluteFilePath()
                           : QString();
    case LocationRole: {
        const QString folder = info.absolutePath();
        if (!m_searchActive || folder == m_path)
            return QString();
        const qsizetype prefix = m_path.endsWith(QLatin1Char('/')) ? m_path.size() : m_path.size() + 1;
        return folder.mid(prefix) + QLatin1Char('/');
    }
    default:
        return {};
    }
}

QHash<int, QByteArray> FolderModel::roleNames() const
{
    static const QHash<int, QByteArray> names{
        {NameRole, "name"}, {IsDirRole, "isDir"}, {SizeRole, "size"}, {ModifiedRole, "modified"},
        {FilePathRole, "filePath"}, {IconNameRole, "iconName"}, {HiddenRole, "hidden"}, {ThumbnailRole, "thumbnail"},
        {LocationRole, "location"}};
    return names;
}

bool FolderModel::canGoUp() const
{
    return !QDir(m_path).isRoot();
}

QVariantList FolderModel::crumbs() const
{
    QList<PathRoot> roots{{QStringLiteral("Home"), m_home}, {QStringLiteral("Trash"), trashPath(m_home)}};
    const QList<Volume> volumes = mountedVolumes();
    for (const Volume &volume : volumes)
        roots.append({volume.name, volume.path});
    return pathCrumbs(m_path, roots);
}

bool FolderModel::isReadable() const
{
    return QDir(m_path).isReadable();
}

void FolderModel::setHomePath(const QString &path)
{
    m_home = QDir(path).absolutePath();
    emit pathChanged();
}

bool FolderModel::goTo(const QString &location)
{
    const QString folder = resolveLocation(location, m_path, m_home);
    if (folder.isEmpty())
        return false;
    setPath(folder);
    return true;
}

void FolderModel::setPath(const QString &path)
{
    const QString previous = m_path;
    if (!show(path))
        return;
    if (!previous.isEmpty())
        m_back.append(previous);
    m_forward.clear();
    emit pathChanged();
}

void FolderModel::goBack()
{
    if (m_back.isEmpty())
        return;
    const QString previous = m_path;
    if (show(m_back.takeLast()))
        m_forward.append(previous);
    emit pathChanged();
}

void FolderModel::goForward()
{
    if (m_forward.isEmpty())
        return;
    const QString previous = m_path;
    if (show(m_forward.takeLast()))
        m_back.append(previous);
    emit pathChanged();
}

// Lists `path` without touching the history. False when it is the current
// folder or does not exist.
bool FolderModel::show(const QString &path)
{
    const QString clean = QDir(path).absolutePath();
    if (clean == m_path || !QDir(clean).exists())
        return false;
    if (!m_path.isEmpty())
        m_watcher.removePath(m_path);
    m_path = clean;
    m_watcher.addPath(m_path);
    // Opening a folder ends the search, as upstream.
    const bool filtered = !m_filter.isEmpty();
    const bool narrowed = m_query.types != AnyType || m_query.period != SearchPeriod::Any;
    m_filter.clear();
    m_query.types = AnyType;
    m_query.period = SearchPeriod::Any;
    refresh();
    if (filtered)
        emit filterChanged();
    if (narrowed)
        emit searchFiltersChanged();
    return true;
}

void FolderModel::setFilter(const QString &filter)
{
    if (filter == m_filter)
        return;
    m_filter = filter;
    refresh();
    emit filterChanged();
}

void FolderModel::setSearchTypes(int types)
{
    if (types == m_query.types)
        return;
    m_query.types = types;
    refresh();
    emit searchFiltersChanged();
}

void FolderModel::setSearchPeriod(int period)
{
    if (period == searchPeriod() || period < 0 || period > static_cast<int>(SearchPeriod::PastYear))
        return;
    m_query.period = static_cast<SearchPeriod>(period);
    refresh();
    emit searchFiltersChanged();
}

void FolderModel::setSearchDateField(int field)
{
    if (field == searchDateField() || field < 0 || field > static_cast<int>(SearchDateField::Created))
        return;
    m_query.dateField = static_cast<SearchDateField>(field);
    if (m_query.period != SearchPeriod::Any)
        refresh();
    emit searchFiltersChanged();
}

void FolderModel::clearSearch()
{
    if (m_filter.isEmpty() && m_query.types == AnyType && m_query.period == SearchPeriod::Any)
        return;
    m_filter.clear();
    m_query.types = AnyType;
    m_query.period = SearchPeriod::Any;
    refresh();
    emit filterChanged();
    emit searchFiltersChanged();
}

void FolderModel::setSortKey(int key)
{
    if (key == sortKey() || key < 0 || key > static_cast<int>(SortKey::Type))
        return;
    m_sortKey = static_cast<SortKey>(key);
    refresh();
    emit sortChanged();
}

void FolderModel::setSortDescending(bool descending)
{
    if (descending == m_sortDescending)
        return;
    m_sortDescending = descending;
    refresh();
    emit sortChanged();
}

void FolderModel::setShowHidden(bool show)
{
    if (show == m_showHidden)
        return;
    m_showHidden = show;
    refresh();
    emit showHiddenChanged();
}

void FolderModel::open(int row)
{
    if (row >= 0 && row < m_entries.size() && m_entries.at(row).info.isDir() && !m_entries.at(row).package)
        setPath(m_entries.at(row).info.absoluteFilePath());
}

QString FolderModel::pathAt(int row) const
{
    return row >= 0 && row < m_entries.size() ? m_entries.at(row).info.absoluteFilePath() : QString();
}

bool FolderModel::isDirAt(int row) const
{
    return row >= 0 && row < m_entries.size() && m_entries.at(row).info.isDir() && !m_entries.at(row).package;
}

bool FolderModel::isPackageAt(int row) const
{
    return row >= 0 && row < m_entries.size() && m_entries.at(row).package;
}

int FolderModel::rowOf(const QString &path) const
{
    for (int row = 0; row < m_entries.size(); ++row) {
        if (m_entries.at(row).info.absoluteFilePath() == path)
            return row;
    }
    return -1;
}

void FolderModel::goUp()
{
    QDir dir(m_path);
    if (dir.cdUp())
        setPath(dir.absolutePath());
}

void FolderModel::refreshNow()
{
    m_refreshTimer.stop();
    refresh();
}

void FolderModel::refresh()
{
    m_query.text = m_filter;
    if (!m_query.isEmpty()) {
        search();
        return;
    }
    m_searchDelay.stop();
    m_search.stop();
    setSearchActive(false);
    emit searchingChanged();

    beginResetModel();
    const QFileInfoList infos = QDir(m_path).entryInfoList(listingFilters(), QDir::NoSort);

    m_entries.clear();
    m_entries.reserve(infos.size());
    for (const QFileInfo &info : infos)
        m_entries.append(makeEntry(info, fileTypeOf(info), m_showHidden));
    sortEntries(m_entries, m_sortKey, m_sortDescending);
    endResetModel();
}

// Lists the folder's own hits at once and searches its subfolders once
// typing pauses, as upstream's model and crawler providers.
void FolderModel::search()
{
    m_search.stop();
    m_query.location = m_path;
    m_query.showHidden = m_showHidden;
    setSearchActive(true);

    const SearchMatcher matcher(m_query, QDateTime::currentDateTime());
    const QFileInfoList infos = QDir(m_path).entryInfoList(listingFilters(), QDir::NoSort);
    QList<FolderEntry> hits;
    m_searchFolders.clear();
    for (const QFileInfo &info : infos) {
        const QString path = info.absoluteFilePath();
        if (auto hit = matcher.hit(path, 0))
            hits.append(std::move(*hit));
        if (info.isDir() && !info.isSymLink() && !isPackage(info)
            && (m_showHidden || !QFileInfo(path).isHidden()))
            m_searchFolders.append(path);
    }
    std::sort(hits.begin(), hits.end(), SearchMatcher::ranksBefore);
    beginResetModel();
    m_entries = hits;
    endResetModel();

    if (m_searchFolders.isEmpty())
        m_searchDelay.stop();
    else
        m_searchDelay.start();
    emit searchingChanged();
}

// Puts hits from subfolders in their place by relevance, a run of rows at a
// time, so the view keeps its items and its position.
void FolderModel::addHits(const QList<FolderEntry> &hits)
{
    QList<FolderEntry> sorted = hits; // sorted by the engine's worker already
    if (!std::is_sorted(sorted.cbegin(), sorted.cend(), SearchMatcher::ranksBefore))
        std::sort(sorted.begin(), sorted.end(), SearchMatcher::ranksBefore);
    QList<qsizetype> rows(sorted.size());
    for (qsizetype i = 0; i < sorted.size(); ++i)
        rows[i] = std::upper_bound(m_entries.cbegin(), m_entries.cend(), sorted.at(i), SearchMatcher::ranksBefore) - m_entries.cbegin();
    // From the last run, so the rows found for earlier runs stay right.
    for (qsizetype end = sorted.size(); end > 0;) {
        qsizetype begin = end - 1;
        while (begin > 0 && rows.at(begin - 1) == rows.at(end - 1))
            --begin;
        const qsizetype row = rows.at(begin);
        beginInsertRows({}, int(row), int(row + end - begin - 1));
        // The whole run at once: the rows after it move once, not once per hit.
        m_entries.insert(row, end - begin, FolderEntry{});
        std::move(sorted.begin() + begin, sorted.begin() + end, m_entries.begin() + row);
        endInsertRows();
        end = begin;
    }
}

void FolderModel::setSearchActive(bool active)
{
    if (active == m_searchActive)
        return;
    m_searchActive = active;
    emit searchActiveChanged();
}

QDir::Filters FolderModel::listingFilters() const
{
    QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot;
    if (m_showHidden)
        filters |= QDir::Hidden | QDir::System;
    return filters;
}

} // namespace core
