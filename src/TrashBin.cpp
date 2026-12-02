#include "TrashBin.h"

#include "core/FileOperations.h"
#include "core/FileSystem.h"
#include "core/Places.h"
#include "platform/macos/Workspace.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QPointer>
#include <QSettings>
#include <QUrl>
#include <QVariantMap>

namespace {
const QString kSettingsKey = QStringLiteral("trash/origins");
const QString kOriginKey = QStringLiteral("origin");
const QString kIdentityKey = QStringLiteral("identity");
} // namespace

TrashBin::TrashBin(core::FileOperations *operations, const QString &home, QSettings *settings, QObject *parent)
    : QObject(parent), m_operations(operations), m_settings(settings), m_path(core::trashPath(home))
{
    if (m_settings) {
        // Entries saved before identities were kept hold only the old folder.
        // Nothing tells whether the item now at that path is the same one, so
        // they are dropped rather than risk restoring a stranger.
        const QVariantMap saved = m_settings->value(kSettingsKey).toMap();
        for (auto it = saved.cbegin(); it != saved.cend(); ++it) {
            const QVariantMap entry = it.value().toMap();
            const Origin origin{entry.value(kOriginKey).toString(), entry.value(kIdentityKey).toString()};
            if (!origin.path.isEmpty() && !origin.identity.isEmpty())
                m_origins.insert(it.key(), origin);
        }
        if (pruneStale() || m_origins.size() != saved.size())
            save();
    }
    // Finder empties the Trash of the logged-in user. With another home
    // folder, as a test instance has, that is not the Trash shown here.
    m_finderOwnsIt = QDir::cleanPath(home) == QDir::cleanPath(platform::userHomePath());
    m_finder = [this](EmptyFinished finished) { platform::emptyTrashThroughFinder(this, std::move(finished)); };
    m_empty = [this](EmptyFinished finished) {
        if (!m_finderOwnsIt) {
            finished(false, QStringLiteral("this Trash is not the one Finder manages"));
            return;
        }
        m_finder(std::move(finished));
    };
    connect(m_operations, &core::FileOperations::trashed, this, &TrashBin::remember);
}

void TrashBin::setEmptyFunction(EmptyFunction function)
{
    m_empty = std::move(function);
}

void TrashBin::setEmptyFunction(ImmediateEmptyFunction function)
{
    m_empty = [function = std::move(function)](const EmptyFinished &finished) {
        QString error;
        const bool done = function(&error);
        finished(done, error);
    };
}

void TrashBin::setFinderFunction(EmptyFunction function)
{
    m_finder = std::move(function);
}

bool TrashBin::holds(const QString &path) const
{
    return core::fs::isInside(path, m_path);
}

void TrashBin::remember(const QStringList &originals, const QStringList &pathsInTrash)
{
    pruneStale();
    for (qsizetype i = 0; i < originals.size() && i < pathsInTrash.size(); ++i) {
        const QString identity = platform::fileIdentity(pathsInTrash.at(i));
        if (identity.isEmpty())
            m_origins.remove(pathsInTrash.at(i));
        else
            m_origins.insert(pathsInTrash.at(i), Origin{originals.at(i), identity});
    }
    save();
}

bool TrashBin::isCurrent(const QString &pathInTrash) const
{
    const auto it = m_origins.constFind(pathInTrash);
    return it != m_origins.cend() && platform::fileIdentity(pathInTrash) == it->identity;
}

// Drops the entries whose item has left the Trash or was replaced by another,
// as when Finder emptied it. An item that cannot be looked at, as without Full
// Disk Access, keeps its entry. True when any was dropped.
bool TrashBin::pruneStale()
{
    bool dropped = false;
    for (auto it = m_origins.begin(); it != m_origins.end();) {
        bool missing = false;
        const QString identity = platform::fileIdentity(it.key(), &missing);
        if (missing || (!identity.isEmpty() && identity != it->identity)) {
            it = m_origins.erase(it);
            dropped = true;
        } else {
            ++it;
        }
    }
    return dropped;
}

bool TrashBin::canRestore(const QStringList &paths) const
{
    if (paths.isEmpty())
        return false;
    for (const QString &path : paths) {
        if (!isCurrent(path) || !QFileInfo(m_origins.value(path).path).dir().exists())
            return false;
    }
    return true;
}

void TrashBin::restore(const QStringList &paths)
{
    if (pruneStale())
        save();
    if (!canRestore(paths))
        return;
    QList<std::pair<QString, QString>> moves;
    for (const QString &path : paths) {
        // Something else may have taken the old name meanwhile.
        const QString origin = m_origins.take(path).path;
        moves.append({path, core::fs::exists(origin) ? core::fs::uniqueSibling(origin) : origin});
    }
    save();
    const QString what = paths.size() == 1 ? QStringLiteral("\"%1\"").arg(QFileInfo(moves.first().second).fileName())
                                           : QStringLiteral("%1 items").arg(paths.size());
    m_operations->relocate(moves, QStringLiteral("Restore from Trash"), QStringLiteral("%1 restored").arg(what));
}

void TrashBin::empty()
{
    if (m_emptying)
        return; // the one under way reports
    m_emptying = true;
    m_empty([self = QPointer<TrashBin>(this)](bool done, const QString &error) {
        if (self)
            self->finishEmpty(done, error);
    });
}

void TrashBin::finishEmpty(bool done, const QString &error)
{
    if (!m_emptying)
        return; // answered already
    m_emptying = false;
    if (!done) {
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
    if (!m_settings)
        return;
    QVariantMap saved;
    for (auto it = m_origins.cbegin(); it != m_origins.cend(); ++it)
        saved.insert(it.key(), QVariantMap{{kOriginKey, it->path}, {kIdentityKey, it->identity}});
    m_settings->setValue(kSettingsKey, saved);
}
