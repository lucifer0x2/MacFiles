#include "Bookmarks.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>

namespace {
const QString kSettingsKey = QStringLiteral("bookmarks/paths");
}

Bookmarks::Bookmarks(QSettings *settings, QObject *parent) : QObject(parent), m_settings(settings)
{
    if (m_settings)
        m_paths = m_settings->value(kSettingsKey).toStringList();
}

QVariantList Bookmarks::list() const
{
    QVariantList list;
    for (const QString &path : m_paths) {
        list.append(QVariantMap{{QStringLiteral("name"), QFileInfo(path).fileName()},
                                {QStringLiteral("icon"), QStringLiteral("folder-symbolic")},
                                {QStringLiteral("path"), path}});
    }
    return list;
}

bool Bookmarks::contains(const QString &path) const
{
    return m_paths.contains(QDir::cleanPath(path));
}

void Bookmarks::add(const QString &path)
{
    const QString clean = QDir::cleanPath(path);
    if (clean == QLatin1String("/") || m_paths.contains(clean) || !QFileInfo(clean).isDir())
        return;
    m_paths.append(clean);
    save();
}

void Bookmarks::remove(const QString &path)
{
    if (m_paths.removeAll(QDir::cleanPath(path)) > 0)
        save();
}

void Bookmarks::move(int from, int to)
{
    if (from == to || from < 0 || to < 0 || from >= m_paths.size() || to >= m_paths.size())
        return;
    m_paths.move(from, to);
    save();
}

void Bookmarks::save()
{
    if (m_settings)
        m_settings->setValue(kSettingsKey, m_paths);
    emit changed();
}
