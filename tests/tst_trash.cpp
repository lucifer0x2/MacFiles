// Restoring from the Trash and emptying it, with a fake Trash in a temporary directory.
#include "TrashBin.h"
#include "core/FileOperations.h"

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class TrashTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    core::FileOperations m_ops;

    QString path(const QString &relative) const { return m_dir.filePath(relative); }

    void write(const QString &relative, const QByteArray &content)
    {
        QFile file(path(relative));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(content);
    }

    QByteArray read(const QString &relative) const
    {
        QFile file(path(relative));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("<missing>");
    }

    void wait() { QTRY_VERIFY_WITH_TIMEOUT(!m_ops.isBusy(), 5000); }

private slots:
    void initTestCase()
    {
        QVERIFY(QDir().mkpath(path("home/.Trash")));
        QVERIFY(QDir().mkpath(path("home/docs")));
        m_ops.setTrashFunction([this](const QString &from, QString *inTrash) {
            *inTrash = path("home/.Trash/" + QFileInfo(from).fileName());
            return QFile::rename(from, *inTrash);
        });
    }

    void restoresWhatTheAppTrashed()
    {
        QSettings settings(path("settings.ini"), QSettings::IniFormat);
        TrashBin bin(&m_ops, path("home"), &settings);
        QCOMPARE(bin.path(), path("home/.Trash"));
        QVERIFY(bin.holds(path("home/.Trash/x")) && !bin.holds(path("home/docs")));

        write("home/docs/note.txt", "first");
        write("home/.Trash/foreign.txt", "not ours");
        m_ops.trash({path("home/docs/note.txt")});
        wait();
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

    void emptyingForgetsWhereItemsWere()
    {
        TrashBin bin(&m_ops, path("home"));
        write("home/docs/old.txt", "x");
        m_ops.trash({path("home/docs/old.txt")});
        wait();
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

    // A test instance has a home folder of its own; Finder's Trash is another one.
    void aForeignHomeIsNeverEmptiedThroughFinder()
    {
        TrashBin bin(&m_ops, path("home"));
        QSignalSpy failed(&bin, &TrashBin::emptyFailed);
        bin.empty();
        QCOMPARE(failed.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TrashTest)
#include "tst_trash.moc"
