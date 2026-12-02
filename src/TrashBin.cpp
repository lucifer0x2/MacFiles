#include "TrashBin.h"

#include "core/FileOperations.h"
#include "core/FileSystem.h"
#include "core/Places.h"
#include "platform/macos/Workspace.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QUrl>

namespace {
const QString kSettingsKey = QStringLiteral("trash/origins");
}

TrashBin::TrashBin(core::FileOperations *operations, const QString &home, QSettings *settings, QObject *parent)
    : QObject(parent), m_operations(operations), m_settings(settings), m_path(core::trashPath(home))
{
    if (m_settings)
        m_origins = m_settings->value(kSettingsKey).toMap();
    // Finder empties the Trash of the logged-in user. With another home
    // folder, as a test instance has, that is not the Trash shown here.
    const bool finderOwnsIt = QDir::cleanPath(home) == QDir::cleanPath(platform::userHomePath());
    m_empty = [finderOwnsIt](QString *error) {
        if (finderOwnsIt)
            return platform::emptyTrashThroughFinder(error);
        *error = QStringLiteral("this Trash is not the one Finder manages");
        return false;
    };
    connect(m_operations, &core::FileOperations::trashed, this, &TrashBin::remember);
}

void TrashBin::setEmptyFunction(EmptyFunction function)
{
    m_empty = std::move(function);
}

bool TrashBin::holds(const QString &path) const
{
    return core::fs::isInside(path, m_path);
}

void TrashBin::remember(const QStringList &originals, const QStringList &pathsInTrash)
{
    for (qsizetype i = 0; i < originals.size() && i < pathsInTrash.size(); ++i)
        m_origins.insert(pathsInTrash.at(i), originals.at(i));
    save();
}

bool TrashBin::canRestore(const QStringList &paths) const
{
    if (paths.isEmpty())
        return false;
    for (const QString &path : paths) {
        const QString origin = m_origins.value(path).toString();
        if (origin.isEmpty() || !core::fs::exists(path) || !QFileInfo(origin).dir().exists())
            return false;
    }
    return true;
}

void TrashBin::restore(const QStringList &paths)
{
    if (!canRestore(paths))
        return;
    QList<std::pair<QString, QString>> moves;
    for (const QString &path : paths) {
        // Something else may have taken the old name meanwhile.
        const QString origin = m_origins.take(path).toString();
        moves.append({path, core::fs::exists(origin) ? core::fs::uniqueSibling(origin) : origin});
    }
    save();
    const QString what = paths.size() == 1 ? QStringLiteral("\"%1\"").arg(QFileInfo(moves.first().second).fileName())
                                           : QStringLiteral("%1 items").arg(paths.size());
    m_operations->relocate(moves, QStringLiteral("Restore from Trash"), QStringLiteral("%1 restored").arg(what));
}

void TrashBin::empty()
{
    QString error;
    if (!m_empty(&error)) {
        emit emptyFailed(error);
        return;
    }
    m_origins.clear();
    save();
    emit emptied();
}

void TrashBin::openPrivacySettings()
{
    QDesktopServices::openUrl(QUrl(QStringLiteral(
        "x-apple.systempreferences:com.apple.settings.PrivacySecurity.extension?Privacy_AllFiles")));
}

void TrashBin::save()
{
    if (m_settings)
        m_settings->setValue(kSettingsKey, m_origins);
}
