#include "FolderModel.h"

#include <QDir>
#include <QLocale>

namespace core {

FolderModel::FolderModel(QObject *parent) : QAbstractListModel(parent)
{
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
    case ModifiedRole:
        return QLocale().toString(info.lastModified(), QLocale::ShortFormat);
    default:
        return {};
    }
}

QHash<int, QByteArray> FolderModel::roleNames() const
{
    return {{NameRole, "name"}, {IsDirRole, "isDir"}, {SizeRole, "size"}, {ModifiedRole, "modified"}};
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
    m_path = clean;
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

void FolderModel::goUp()
{
    QDir dir(m_path);
    if (dir.cdUp())
        setPath(dir.absolutePath());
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
