// Search: folding and ranking of names, filters, relevance, and the folder
// model's search mode with fd walking the subfolders.
#include "core/FolderModel.h"
#include "core/SearchEngine.h"
#include "core/SearchMatcher.h"
#include "core/SearchText.h"

#include <QDateTime>
#include <QDir>
#include <QMimeDatabase>
#include <QSignalSpy>

#include <csignal>
#include <cerrno>
#include <QTemporaryDir>
#include <QTest>

using namespace core;

class SearchTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    FolderModel m_folder;

    void write(const QString &relative, int daysAgo = 0)
    {
        const QString path = m_dir.filePath(relative);
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("x");
        file.flush();
        if (daysAgo > 0) {
            const QDateTime then = QDateTime::currentDateTime().addDays(-daysAgo);
            QVERIFY(file.setFileTime(then, QFileDevice::FileModificationTime));
            QVERIFY(file.setFileTime(then, QFileDevice::FileAccessTime));
        }
    }

    // The relative paths of the listed items, in order.
    QStringList listed() const
    {
        QStringList result;
        for (int row = 0; row < m_folder.rowCount(); ++row) {
            const QModelIndex index = m_folder.index(row);
            result.append(m_folder.data(index, FolderModel::LocationRole).toString()
                          + m_folder.data(index, FolderModel::NameRole).toString());
        }
        return result;
    }

    bool searchFor(const QString &text)
    {
        m_folder.setFilter(text);
        return QTest::qWaitFor([this] { return !m_folder.isSearching(); }, 10000);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QVERIFY2(QFileInfo(QStringLiteral(FD_PROGRAM)).isExecutable(), "fd is fetched by the build");
        write(QStringLiteral("report.txt"));
        write(QStringLiteral("notes.txt"));
        write(QStringLiteral("a/report-final.txt"));
        write(QStringLiteral("a/old-report.txt"), 400);
        write(QStringLiteral("a/b/my_report.md"));
        write(QStringLiteral("a/.secret/report.txt"));
        write(QStringLiteral("a/Bar.app/Contents/report.txt"));
        write(QStringLiteral("Foo.app/Contents/report.txt"));
        write(QStringLiteral("c/Đường phố.txt"));
        m_folder.setSearchProgram(QStringLiteral(FD_PROGRAM));
        m_folder.setPath(m_dir.path());
    }

    void init()
    {
        m_folder.clearSearch();
        m_folder.setShowHidden(false);
    }

    void foldsAccentsCaseAndLetters()
    {
        QCOMPARE(foldForSearch(QStringLiteral("Étrange")).text, QStringLiteral("etrange"));
        const QString decomposed = QStringLiteral("Étrange").normalized(QString::NormalizationForm_D);
        QCOMPARE(foldForSearch(decomposed).text, QStringLiteral("etrange"));
        QCOMPARE(foldForSearch(QStringLiteral("Đường Phố")).text, QStringLiteral("duong pho"));
        QCOMPARE(foldForSearch(QStringLiteral("Øresund Łódź")).text, QStringLiteral("oresund lodz"));
    }

    void marksWordStarts()
    {
        const FoldedText folded = foldForSearch(QStringLiteral("myReport2024.final"));
        QList<int> starts;
        for (int i = 0; i < folded.wordStart.size(); ++i) {
            if (folded.wordStart.at(i))
                starts.append(i);
        }
        QCOMPARE(starts, (QList<int>{0, 2, 8, 13}));
    }

    void matchesEveryWordInAnyOrder()
    {
        const NameMatcher matcher(QStringLiteral("final  report"));
        QVERIFY(matcher.rank(QStringLiteral("report-final.pdf")) >= NameMatcher::MinRank);
        QCOMPARE(matcher.rank(QStringLiteral("report.pdf")), -1);
        QVERIFY(NameMatcher(QStringLiteral("etra")).rank(QStringLiteral("Étrange.txt")) > 0);
        QVERIFY(NameMatcher(QStringLiteral("café")).rank(QStringLiteral("cafe.txt")) > 0);
        QVERIFY(NameMatcher(QStringLiteral("duong")).rank(QStringLiteral("Đường.txt")) > 0);
        QCOMPARE(NameMatcher(QString()).rank(QStringLiteral("any")), NameMatcher::MinRank);
    }

    void ranksWhereTheWordIsFound()
    {
        const NameMatcher matcher(QStringLiteral("report"));
        const QStringList best = {
            QStringLiteral("report.pdf"),       // the name is the query
            QStringLiteral("report-final.pdf"), // at the start, a whole word
            QStringLiteral("Reports 2024.pdf"), // at the start
            QStringLiteral("final_report.pdf"), // at a later word
            QStringLiteral("myreportfinal.pdf"), // inside a word
        };
        QCOMPARE(matcher.rank(best.first()), NameMatcher::MaxRank);
        for (qsizetype i = 1; i < best.size(); ++i)
            QVERIFY2(matcher.rank(best.at(i - 1)) > matcher.rank(best.at(i)), qPrintable(best.at(i)));
        QVERIFY(matcher.rank(QStringLiteral("finalReport.pdf")) == matcher.rank(QStringLiteral("final_report.pdf")));
    }

    void computesUpstreamRelevance()
    {
        const QDateTime now = QDateTime::currentDateTime();
        QCOMPARE(SearchMatcher::relevance(0, now, 50, now), 10000 + 500);
        QCOMPARE(SearchMatcher::relevance(2, now.addDays(-5), 20, now), 8000 + 70 + 200);
        QCOMPARE(SearchMatcher::relevance(1, now.addDays(-200), 20, now), 9000 + 0 + 200);
        QCOMPARE(SearchMatcher::relevance(12, now, 10, now), 0 + 100 + 100);
    }

    void groupsTypes()
    {
        const QMimeDatabase types;
        const auto is = [&types](int group, const QString &name) {
            const QFileInfo info(name);
            return SearchMatcher::hasType(group, info, types.mimeTypeForFile(name, QMimeDatabase::MatchExtension));
        };
        QVERIFY(is(AudioType, QStringLiteral("song.mp3")));
        QVERIFY(is(ImageType, QStringLiteral("photo.png")));
        QVERIFY(is(TextType, QStringLiteral("notes.md")));
        QVERIFY(is(TextType, QStringLiteral("main.cpp")));
        QVERIFY(is(PdfType, QStringLiteral("paper.pdf")));
        QVERIFY(is(SpreadsheetType, QStringLiteral("table.xlsx")));
        QVERIFY(is(DocumentType, QStringLiteral("letter.docx")));
        QVERIFY(is(DocumentType, QStringLiteral("slides.odp")));
        QVERIFY(is(VideoType, QStringLiteral("clip.mp4")));
        QVERIFY(is(AudioType | VideoType, QStringLiteral("clip.mp4")));
        QVERIFY(!is(AudioType, QStringLiteral("photo.png")));
        QVERIFY(is(AnyType, QStringLiteral("photo.png")));
        QVERIFY(SearchMatcher::hasType(FolderType, QFileInfo(m_dir.path()), {}));
        QVERIFY(!SearchMatcher::hasType(TextType, QFileInfo(m_dir.path()), {}));
    }

    void startsPeriodsAtTheStartOfADay()
    {
        const QDateTime now(QDate(2026, 3, 31), QTime(15, 30));
        QCOMPARE(SearchMatcher::periodStart(SearchPeriod::Any, now), QDateTime());
        QCOMPARE(SearchMatcher::periodStart(SearchPeriod::Today, now), QDateTime(QDate(2026, 3, 31), QTime(0, 0)));
        QCOMPARE(SearchMatcher::periodStart(SearchPeriod::Yesterday, now), QDateTime(QDate(2026, 3, 30), QTime(0, 0)));
        QCOMPARE(SearchMatcher::periodStart(SearchPeriod::PastWeek, now), QDateTime(QDate(2026, 3, 24), QTime(0, 0)));
        QCOMPARE(SearchMatcher::periodStart(SearchPeriod::PastMonth, now), QDateTime(QDate(2026, 2, 28), QTime(0, 0)));
    }

    void searchesSubfoldersByRelevance()
    {
        QVERIFY(searchFor(QStringLiteral("report")));
        QVERIFY(m_folder.isSearchActive());
        // The folder's own hit, then a level down (recent before old at equal
        // rank), then two levels down. No hidden folders, no package contents.
        QCOMPARE(listed(), (QStringList{QStringLiteral("report.txt"), QStringLiteral("a/report-final.txt"),
                                        QStringLiteral("a/old-report.txt"), QStringLiteral("a/b/my_report.md")}));
    }

    void findsNamesWithoutTheirAccents()
    {
        QVERIFY(searchFor(QStringLiteral("duong pho")));
        QCOMPARE(listed(), QStringList{QStringLiteral("c/Đường phố.txt")});
    }

    void includesHiddenItemsWhenShown()
    {
        m_folder.setShowHidden(true);
        QVERIFY(searchFor(QStringLiteral("report")));
        QVERIFY(listed().contains(QStringLiteral("a/.secret/report.txt")));
    }

    void narrowsByDateAndType()
    {
        m_folder.setSearchPeriod(static_cast<int>(SearchPeriod::PastWeek));
        QVERIFY(searchFor(QStringLiteral("report")));
        QVERIFY(!listed().contains(QStringLiteral("a/old-report.txt")));
        QVERIFY(listed().contains(QStringLiteral("a/report-final.txt")));

        m_folder.setSearchPeriod(static_cast<int>(SearchPeriod::Any));
        m_folder.setSearchTypes(FolderType);
        QVERIFY(searchFor(QString()));
        // Equal relevance falls back to the path, compared as upstream does.
        QCOMPARE(listed(), (QStringList{QStringLiteral("Foo.app"), QStringLiteral("a"), QStringLiteral("c"),
                                        QStringLiteral("a/Bar.app"), QStringLiteral("a/b")}));
    }

    // A new query stops the walk of the previous one: its process is killed
    // and nothing it still finds reaches the model.
    void newQueryStopsTheRunningWalk()
    {
        // Stands in for fd: makes a file named after its own process in the
        // last folder it is given and prints it every 20 ms, forever.
        QTemporaryDir tools;
        const QString script = tools.filePath(QStringLiteral("slow-fd.sh"));
        QFile file(script);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("#!/bin/sh\nfor last; do :; done\n"
                   "touch \"$last/axis_$$\"\n"
                   "while true; do printf '%s/axis_%s\\0' \"$last\" \"$$\"; sleep 0.02; done\n");
        file.close();
        QVERIFY(file.setPermissions(file.permissions() | QFileDevice::ExeOwner));

        SearchEngine engine;
        engine.setProgram(script);
        QSignalSpy found(&engine, &SearchEngine::hitsFound);
        const auto pidOf = [](const QList<FolderEntry> &hits) {
            return hits.constFirst().info.fileName().section(QLatin1Char('_'), 1).toLongLong();
        };
        const QString folder = tools.filePath(QStringLiteral("walked"));
        QVERIFY(QDir().mkpath(folder));
        SearchQuery query{QStringLiteral("axis"), tools.path()};
        engine.start(query, {folder});
        QVERIFY(found.wait(5000));
        const qint64 first = pidOf(found.last().at(0).value<QList<FolderEntry>>());
        QCOMPARE(::kill(pid_t(first), 0), 0); // still walking

        query.text = QStringLiteral("axis_");
        engine.start(query, {folder});
        found.clear();
        QTRY_VERIFY_WITH_TIMEOUT(::kill(pid_t(first), 0) == -1 && errno == ESRCH, 2000);
        QVERIFY(found.wait(5000));
        for (const QList<QVariant> &batch : std::as_const(found))
            QVERIFY(pidOf(batch.at(0).value<QList<FolderEntry>>()) != first);
        engine.stop();
    }

    void endsWhenClearedOrWhenAFolderOpens()
    {
        QVERIFY(searchFor(QStringLiteral("report")));
        m_folder.clearSearch();
        QVERIFY(!m_folder.isSearchActive());
        QCOMPARE(m_folder.rowCount(), 5); // a, c, Foo.app, notes.txt, report.txt

        QVERIFY(searchFor(QStringLiteral("report")));
        m_folder.setSearchTypes(TextType);
        m_folder.setPath(m_dir.filePath(QStringLiteral("a")));
        QVERIFY(!m_folder.isSearchActive());
        QCOMPARE(m_folder.filter(), QString());
        QCOMPARE(m_folder.searchTypes(), int(AnyType));
        m_folder.setPath(m_dir.path());
    }
};

QTEST_GUILESS_MAIN(SearchTest)
#include "tst_search.moc"
