#include "SearchEngine.h"

#include "SearchMatcher.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QFile>
#include <QProcess>

namespace core {

namespace {

// Folders that macOS shows as a single item; their content is not searched.
const QStringList packageSuffixes{
    QStringLiteral("app"), QStringLiteral("appex"), QStringLiteral("bundle"), QStringLiteral("framework"),
    QStringLiteral("plugin"), QStringLiteral("kext"), QStringLiteral("xpc"), QStringLiteral("photoslibrary"),
};

int depthBelow(const QString &location, const QString &path)
{
    const qsizetype prefix = location.endsWith(QLatin1Char('/')) ? location.size() : location.size() + 1;
    return int(QStringView(path).mid(prefix).count(QLatin1Char('/')));
}

} // namespace

bool SearchEngine::isPackage(const QFileInfo &info)
{
    return info.isDir() && packageSuffixes.contains(info.suffix(), Qt::CaseInsensitive);
}

SearchEngine::SearchEngine(QObject *parent) : QObject(parent)
{
    m_pool.setMaxThreadCount(2); // a stopped run may still be winding down
}

SearchEngine::~SearchEngine()
{
    stop();
    m_pool.waitForDone();
}

void SearchEngine::stop()
{
    if (m_stopRequested)
        *m_stopRequested = true;
    m_stopRequested.reset();
    ++m_run;
    m_running = false;
}

void SearchEngine::start(const SearchQuery &query, const QStringList &folders)
{
    stop();
    if (folders.isEmpty() || m_program.isEmpty()) {
        emit finished();
        return;
    }
    m_running = true;
    const quint64 run = m_run;
    auto stopRequested = std::make_shared<std::atomic_bool>(false);
    m_stopRequested = stopRequested;

    QStringList arguments{QStringLiteral("--print0"), QStringLiteral("--no-ignore"), QStringLiteral("--no-follow"),
                          QStringLiteral("--color"), QStringLiteral("never")};
    if (query.showHidden)
        arguments << QStringLiteral("--hidden");
    for (const QString &suffix : packageSuffixes)
        arguments << QStringLiteral("--exclude") << QStringLiteral("*.") + suffix + QStringLiteral("/**");
    arguments << QStringLiteral(".") << folders;
    const QString program = m_program;
    const QString location = query.location;
    const SearchMatcher matcher(query, QDateTime::currentDateTime());

    m_pool.start([this, run, stopRequested, program, arguments, location, matcher] {
        QProcess fd;
        fd.start(program, arguments, QIODevice::ReadOnly);
        if (!fd.waitForStarted()) {
            deliver(run, {}, true);
            return;
        }
        QByteArray pending;
        QList<FolderEntry> hits;
        QElapsedTimer sinceFlush;
        sinceFlush.start();
        const auto takeRecords = [&] {
            qsizetype from = 0;
            for (qsizetype end = pending.indexOf('\0'); end >= 0; end = pending.indexOf('\0', from)) {
                // Decoded as Qt decodes every file name, so paths compare equal to listed ones.
                QString path = QFile::decodeName(QByteArray(pending.constData() + from, end - from));
                from = end + 1;
                if (path.endsWith(QLatin1Char('/')))
                    path.chop(1);
                if (auto hit = matcher.hit(path, depthBelow(location, path)))
                    hits.append(std::move(*hit));
            }
            pending.remove(0, from);
        };
        while (!*stopRequested) {
            const bool more = fd.waitForReadyRead(50);
            pending += fd.readAllStandardOutput();
            takeRecords();
            if (!hits.isEmpty() && sinceFlush.elapsed() >= FlushInterval) {
                deliver(run, std::exchange(hits, {}), false);
                sinceFlush.restart();
            }
            if (!more && fd.state() == QProcess::NotRunning)
                break;
        }
        if (*stopRequested) {
            fd.kill();
            fd.waitForFinished();
            return;
        }
        pending += fd.readAllStandardOutput();
        takeRecords();
        deliver(run, hits, true);
    });
}

// Hands hits from the worker to the owner's thread, unless the run was stopped.
void SearchEngine::deliver(quint64 run, const QList<FolderEntry> &hits, bool last)
{
    // Sorted here, on the worker, so the owner only merges them into its rows.
    QList<FolderEntry> sorted = hits;
    std::sort(sorted.begin(), sorted.end(), SearchMatcher::ranksBefore);
    QMetaObject::invokeMethod(this, [this, run, hits = std::move(sorted), last] {
        if (run != m_run)
            return;
        if (!hits.isEmpty())
            emit hitsFound(hits);
        if (last) {
            m_running = false;
            emit finished();
        }
    }, Qt::QueuedConnection);
}

} // namespace core
