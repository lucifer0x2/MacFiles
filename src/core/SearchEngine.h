#pragma once

#include "FolderEntry.h"
#include "SearchQuery.h"

#include <QFileInfo>
#include <QList>
#include <QObject>
#include <QStringList>
#include <QThreadPool>

#include <atomic>
#include <memory>

namespace core {

// Searches folders to any depth for hits of a query. The folders are walked by
// fd (https://github.com/sharkdp/fd), which the app ships next to its binary;
// names are matched and ranked here, as fd knows nothing of folding accents.
// Like upstream's crawler it runs on a worker thread and hands hits over in
// batches. Package contents (`.app` and alike) are not entered, as in Finder.
class SearchEngine : public QObject
{
    Q_OBJECT

public:
    explicit SearchEngine(QObject *parent = nullptr);
    ~SearchEngine() override; // stops a running search and waits for it

    // The fd binary. Without one nothing is found.
    void setProgram(const QString &program) { m_program = program; }
    QString program() const { return m_program; }

    // Searches every folder of `folders` for hits of `query`; the depth of a
    // hit is counted from `query.location`. A running search is stopped first.
    void start(const SearchQuery &query, const QStringList &folders);
    void stop();
    bool isRunning() const { return m_running; }
    // A folder macOS shows as a single item, such as an application.
    static bool isPackage(const QFileInfo &info);

    static constexpr int FlushInterval = 250; // ms between batches, as upstream

signals:
    void hitsFound(const QList<core::FolderEntry> &hits); // most relevant first
    void finished();

private:
    void deliver(quint64 run, const QList<FolderEntry> &hits, bool last);

    QString m_program;
    QThreadPool m_pool;
    quint64 m_run = 0; // hits of earlier runs are dropped
    std::shared_ptr<std::atomic_bool> m_stopRequested;
    bool m_running = false;
};

} // namespace core
