#include "FolderModel.h"

#include <QDir>
#include <QLocale>

namespace core {

FolderModel::FolderModel(QObject *parent) : QAbstractListModel(parent)
{
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(100);
    connect(&m_refreshTimer, &QTimer::timeout, this, &FolderModel::refresh);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_refreshTimer, qOverload<>(&QTimer::start));
    setPath(QDir::homePath());
}

int FolderModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
}

QVariant FolderModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return {};
    const QFileInfo &info = m_entries.at(index.row());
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
    default:
        return {};
    }
}

QHash<int, QByteArray> FolderModel::roleNames() const
{
    return {{NameRole, "name"}, {IsDirRole, "isDir"}, {SizeRole, "size"}, {ModifiedRole, "modified"},
            {FilePathRole, "filePath"}};
}

bool FolderModel::canGoUp() const
{
    return !QDir(m_path).isRoot();
}

QStringList FolderModel::segments() const
{
    return m_path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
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

void FolderModel::open(int row)
{
    if (row >= 0 && row < m_entries.size() && m_entries.at(row).isDir())
        setPath(m_entries.at(row).absoluteFilePath());
}

QString FolderModel::pathAt(int row) const
{
    return row >= 0 && row < m_entries.size() ? m_entries.at(row).absoluteFilePath() : QString();
}

bool FolderModel::isDirAt(int row) const
{
    return row >= 0 && row < m_entries.size() && m_entries.at(row).isDir();
}

int FolderModel::rowOf(const QString &path) const
{
    for (int row = 0; row < m_entries.size(); ++row) {
        if (m_entries.at(row).absoluteFilePath() == path)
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
    m_entries = dir.entryInfoList(nameFilters, QDir::AllEntries | QDir::NoDotAndDotDot,
                                  QDir::DirsFirst | QDir::Name | QDir::IgnoreCase | QDir::LocaleAware);
    endResetModel();
}

} // namespace core
