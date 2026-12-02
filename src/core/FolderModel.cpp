#include "FolderModel.h"

#include "FileIcons.h"
#include "Location.h"
#include "Places.h"
#include "Volumes.h"

#include <QDir>
#include <QLocale>
#include <QMimeDatabase>

namespace core {

FolderModel::FolderModel(QObject *parent) : QAbstractListModel(parent)
{
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(100);
    connect(&m_refreshTimer, &QTimer::timeout, this, &FolderModel::refresh);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_refreshTimer, qOverload<>(&QTimer::start));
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
    case IsDirRole:
        return info.isDir();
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
        return entry.image ? QString::number(info.lastModified().toMSecsSinceEpoch()) + QLatin1Char('/')
                                 + info.absoluteFilePath()
                           : QString();
    default:
        return {};
    }
}

QHash<int, QByteArray> FolderModel::roleNames() const
{
    return {{NameRole, "name"}, {IsDirRole, "isDir"}, {SizeRole, "size"}, {ModifiedRole, "modified"},
            {FilePathRole, "filePath"}, {IconNameRole, "iconName"}, {HiddenRole, "hidden"}, {ThumbnailRole, "thumbnail"}};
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
    if (!m_filter.isEmpty()) {
        m_filter.clear();
        emit filterChanged();
    }
    refresh();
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
    if (row >= 0 && row < m_entries.size() && m_entries.at(row).info.isDir())
        setPath(m_entries.at(row).info.absoluteFilePath());
}

QString FolderModel::pathAt(int row) const
{
    return row >= 0 && row < m_entries.size() ? m_entries.at(row).info.absoluteFilePath() : QString();
}

bool FolderModel::isDirAt(int row) const
{
    return row >= 0 && row < m_entries.size() && m_entries.at(row).info.isDir();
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
    beginResetModel();
    QDir dir(m_path);
    const QStringList nameFilters = m_filter.isEmpty() ? QStringList()
                                                       : QStringList{QLatin1Char('*') + m_filter + QLatin1Char('*')};
    QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot;
    if (m_showHidden)
        filters |= QDir::Hidden | QDir::System;
    const QFileInfoList infos = dir.entryInfoList(nameFilters, filters, QDir::NoSort);

    // The type comes from the name where it can: reading every file would be slow.
    static const QMimeDatabase types;
    m_entries.clear();
    m_entries.reserve(infos.size());
    for (const QFileInfo &info : infos) {
        FolderEntry entry{info, {}, {}, false};
        if (info.isDir()) {
            entry.iconName = iconNameFor(info, {});
        } else {
            // Names without a known extension are settled by a look at the content.
            QMimeType type = types.mimeTypeForFile(info, QMimeDatabase::MatchExtension);
            if (type.isDefault())
                type = types.mimeTypeForFile(info);
            entry.iconName = iconNameFor(info, type);
            entry.typeName = type.comment();
            entry.image = type.name().startsWith(QLatin1String("image/"));
        }
        // The listing's own QFileInfo does not report dot files as hidden;
        // files hidden by a flag need a fresh look at the file.
        entry.hidden = m_showHidden
            && (info.fileName().startsWith(QLatin1Char('.')) || QFileInfo(info.absoluteFilePath()).isHidden());
        m_entries.append(entry);
    }
    sortEntries(m_entries, m_sortKey, m_sortDescending);
    endResetModel();
}

} // namespace core
