// Restoring from the Trash, emptying it and ejecting disks, with a fake Trash in
// a temporary directory and fakes for Finder and the disks.
#include "Devices.h"
#include "TrashBin.h"
#include "core/FileOperations.h"

#include <QDir>
#include <QFile>
#include <QSemaphore>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>
#include <QThreadPool>

#include <memory>

class TrashTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    core::FileOperations m_ops;

    QString path(const QString &relative) const { return m_dir.filePath(relative); }

    void write(const QString &relative, const QByteArray &content)
    {
        QVERIFY(m_dir.isValid());
        QFile file(path(relative));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(content);
    }

    QByteArray read(const QString &relative) const
    {
        QFile file(path(relative));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("<missing>");
    }

    void trash(const QString &relative)
    {
        m_ops.trash({path(relative)});
        wait();
    }

    void wait() { QTRY_VERIFY_WITH_TIMEOUT(!m_ops.isBusy(), 5000); }

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QVERIFY(QDir().mkpath(path("home/.Trash")));
        QVERIFY(QDir().mkpath(path("home/docs")));
        m_ops.setTrashFunction([this](const QString &from, QString *inTrash) {
            *inTrash = path("home/.Trash/" + QFileInfo(from).fileName());
            return QFile::rename(from, *inTrash);
        });
    }

    void restoresWhatTheAppTrashed()
    {
        QVERIFY(m_dir.isValid());
        QSettings settings(path("settings.ini"), QSettings::IniFormat);
        TrashBin bin(&m_ops, path("home"), &settings);
        QCOMPARE(bin.path(), path("home/.Trash"));
        QVERIFY(bin.holds(path("home/.Trash/x")) && !bin.holds(path("home/docs")));

        write("home/docs/note.txt", "first");
        write("home/.Trash/foreign.txt", "not ours");
        trash("home/docs/note.txt");
        QCOMPARE(read("home/docs/note.txt"), QByteArray("<missing>"));
        QVERIFY(bin.canRestore({path("home/.Trash/note.txt")}));
        QVERIFY(!bin.canRestore({path("home/.Trash/foreign.txt")})); // macOS does not say where it was
        QVERIFY(!bin.canRestore({path("home/.Trash/note.txt"), path("home/.Trash/foreign.txt")}));
        QVERIFY(!bin.canRestore({}));

        // The record outlives the app.
        TrashBin later(&m_ops, path("home"), &settings);
        QVERIFY(later.canRestore({path("home/.Trash/note.txt")}));

        // Something took the old name meanwhile: the restored item gets its own.
        write("home/docs/note.txt", "second");
        bin.restore({path("home/.Trash/note.txt")});
        wait();
        QCOMPARE(read("home/docs/note.txt"), QByteArray("second"));
        QCOMPARE(read("home/docs/note (copy).txt"), QByteArray("first"));
        QVERIFY(!bin.canRestore({path("home/.Trash/note.txt")}));

        // Restoring is a move like any other.
        m_ops.undo();
        wait();
        QCOMPARE(read("home/.Trash/note.txt"), QByteArray("first"));
    }

    // Finder can empty the Trash behind the app's back, and a different item can
    // then take the same name there: it must not go to the first one's folder.
    void aReplacedOrGoneItemIsNotRestorable()
    {
        QVERIFY(m_dir.isValid());
        QVERIFY(QDir().mkpath(path("home/reports")));
        QSettings settings(path("stale.ini"), QSettings::IniFormat);
        TrashBin bin(&m_ops, path("home"), &settings);

        write("home/reports/report.pdf", "ours");
        write("home/docs/gone.txt", "x");
        trash("home/reports/report.pdf");
        trash("home/docs/gone.txt");
        QVERIFY(bin.canRestore({path("home/.Trash/report.pdf")}));
        QVERIFY(bin.canRestore({path("home/.Trash/gone.txt")}));

        QVERIFY(QFile::remove(path("home/.Trash/report.pdf")));
        write("home/.Trash/report.pdf", "someone else's");
        QVERIFY(QFile::remove(path("home/.Trash/gone.txt")));
        QVERIFY(!bin.canRestore({path("home/.Trash/report.pdf")}));
        QVERIFY(!bin.canRestore({path("home/.Trash/gone.txt")}));

        bin.restore({path("home/.Trash/report.pdf")});
        wait();
        QCOMPARE(read("home/.Trash/report.pdf"), QByteArray("someone else's"));
        QCOMPARE(read("home/reports/report.pdf"), QByteArray("<missing>"));

        // The stale entries are dropped from the settings too.
        QVERIFY(settings.value("trash/origins").toMap().isEmpty());
        TrashBin later(&m_ops, path("home"), &settings);
        QVERIFY(!later.canRestore({path("home/.Trash/report.pdf")}));
    }

    // Entries saved before identities were kept cannot be checked: they are dropped.
    void entriesWithoutIdentityAreDropped()
    {
        QVERIFY(m_dir.isValid());
        write("home/.Trash/legacy.txt", "x");
        QSettings settings(path("old.ini"), QSettings::IniFormat);
        settings.setValue("trash/origins", QVariantMap{{path("home/.Trash/legacy.txt"), path("home/docs")}});
        TrashBin bin(&m_ops, path("home"), &settings);
        QVERIFY(!bin.canRestore({path("home/.Trash/legacy.txt")}));
        QVERIFY(settings.value("trash/origins").toMap().isEmpty());
    }

    void emptyingForgetsWhereItemsWere()
    {
        QVERIFY(m_dir.isValid());
        TrashBin bin(&m_ops, path("home"));
        write("home/docs/old.txt", "x");
        trash("home/docs/old.txt");
        QVERIFY(bin.canRestore({path("home/.Trash/old.txt")}));

        QSignalSpy emptied(&bin, &TrashBin::emptied);
        QSignalSpy failed(&bin, &TrashBin::emptyFailed);
        bin.setEmptyFunction([](QString *error) { *error = "busy"; return false; });
        bin.empty();
        QCOMPARE(failed.count(), 1);
        QVERIFY(bin.canRestore({path("home/.Trash/old.txt")}));

        bin.setEmptyFunction([](QString *) { return true; }); // the fake deletes nothing
        bin.empty();
        QCOMPARE(emptied.count(), 1);
        QVERIFY(!bin.canRestore({path("home/.Trash/old.txt")}));
    }

    // Finder can take long; the window must not wait for it.
    void emptyingRunsInTheBackground()
    {
        QVERIFY(m_dir.isValid());
        TrashBin bin(&m_ops, path("home"));
        int started = 0;
        TrashBin::EmptyFinished finish;
        bin.setEmptyFunction(TrashBin::EmptyFunction([&](TrashBin::EmptyFinished finished) {
            ++started;
            finish = std::move(finished); // ends when the test says so
        }));
        QSignalSpy emptied(&bin, &TrashBin::emptied);
        QSignalSpy failed(&bin, &TrashBin::emptyFailed);

        bin.empty();
        QCOMPARE(started, 1);
        QCOMPARE(emptied.count() + failed.count(), 0);
        bin.empty(); // a second request while the first runs starts nothing
        QCOMPARE(started, 1);

        finish(true, {});
        QCOMPARE(emptied.count(), 1);
        finish(true, {}); // a second answer is ignored
        QCOMPARE(emptied.count(), 1);

        bin.empty(); // the next one starts once the first has ended
        QCOMPARE(started, 2);
        finish(false, "Finder said no");
        QCOMPARE(failed.count(), 1);
        QCOMPARE(failed.first().first().toString(), QString("Finder said no"));

        // An answer after the bin is gone goes nowhere.
        auto gone = std::make_unique<TrashBin>(&m_ops, path("home"));
        gone->setEmptyFunction(TrashBin::EmptyFunction([&](TrashBin::EmptyFinished finished) {
            finish = std::move(finished);
        }));
        gone->empty();
        gone.reset();
        finish(true, {});
    }

    // A test instance has a home folder of its own; Finder's Trash is another one.
    void aForeignHomeIsNeverEmptiedThroughFinder()
    {
        QVERIFY(m_dir.isValid());
        TrashBin bin(&m_ops, path("home"));
        int askedFinder = 0;
        bin.setFinderFunction([&](TrashBin::EmptyFinished finished) {
            ++askedFinder; // stands in for Finder, so a broken check deletes nothing
            finished(true, {});
        });
        QSignalSpy emptied(&bin, &TrashBin::emptied);
        QSignalSpy failed(&bin, &TrashBin::emptyFailed);
        bin.empty();
        QCOMPARE(askedFinder, 0);
        QCOMPARE(failed.count(), 1);
        QCOMPARE(emptied.count(), 0);
    }

    void ejectAnswersOnTheWindowThread()
    {
        Devices devices;
        devices.setSources([] { return QList<core::Volume>{{"Stick", "mnt/Stick"}}; },
                           [](const QString &) { return true; }, [](const QString &, QString *) { return true; });
        QThread *answeredOn = nullptr;
        connect(&devices, &Devices::ejected, this, [&answeredOn] { answeredOn = QThread::currentThread(); });
        QSignalSpy ejected(&devices, &Devices::ejected);
        devices.eject("mnt/Stick");
        QTRY_COMPARE(ejected.count(), 1);
        QCOMPARE(ejected.first().first().toString(), QString("Stick"));
        QCOMPARE(answeredOn, QThread::currentThread());
    }

    // The app can quit while a disk is still being ejected.
    void anEjectEndingAfterDevicesIsGoneGoesNowhere()
    {
        QSemaphore running;
        QSemaphore release;
        int answers = 0;
        auto devices = std::make_unique<Devices>();
        devices->setSources([] { return QList<core::Volume>{}; }, [](const QString &) { return true; },
                            [&](const QString &, QString *error) {
                                running.release();
                                release.acquire(); // until the test lets it end
                                *error = "too late";
                                return false;
                            });
        connect(devices.get(), &Devices::ejected, this, [&answers] { ++answers; });
        connect(devices.get(), &Devices::ejectFailed, this, [&answers] { ++answers; });
        devices->eject("mnt/Slow");
        QVERIFY(running.tryAcquire(1, 5000));
        devices.reset();
        release.release();
        QVERIFY(QThreadPool::globalInstance()->waitForDone(5000));
        QTest::qWait(50); // anything queued for the gone object would run now
        QCOMPARE(answers, 0);
    }
};

QTEST_GUILESS_MAIN(TrashTest)
#include "tst_trash.moc"
