#include "core/FileOperations.h"
#include "core/FileSystem.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using core::FileOperations;

// Every test works inside a temporary directory, with a fake Trash in it.
class FileOpsTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    FileOperations *m_ops = nullptr;

    QString path(const QString &relative) const { return m_dir.filePath(relative); }

    void write(const QString &relative, const QByteArray &content = "x")
    {
        QDir().mkpath(QFileInfo(path(relative)).absolutePath());
        QFile file(path(relative));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(content);
    }

    QByteArray read(const QString &relative) const
    {
        QFile file(path(relative));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("<missing>");
    }

    void wait()
    {
        QTRY_VERIFY_WITH_TIMEOUT(!m_ops->isBusy(), 5000);
    }

private slots:
    void init()
    {
        QVERIFY(QDir(m_dir.path()).removeRecursively());
        QVERIFY(QDir().mkpath(path("trash")));
        m_ops = new FileOperations(this);
        m_ops->setTrashFunction([this](const QString &source, QString *inTrash) {
            *inTrash = path("trash/" + QFileInfo(source).fileName());
            if (core::fs::exists(*inTrash))
                *inTrash = core::fs::uniqueSibling(*inTrash);
            return QFile::rename(source, *inTrash);
        });
    }

    void cleanup()
    {
        delete m_ops;
        m_ops = nullptr;
    }

    void uniqueSiblingKeepsTheExtension()
    {
        write("a/report.txt");
        QCOMPARE(core::fs::uniqueSibling(path("a/report.txt")), path("a/report (copy).txt"));
        write("a/report (copy).txt");
        QCOMPARE(core::fs::uniqueSibling(path("a/report.txt")), path("a/report (copy 2).txt"));
        QDir().mkpath(path("a/v1.2"));
        QCOMPARE(core::fs::uniqueSibling(path("a/v1.2")), path("a/v1.2 (copy)"));
    }

    void validatesNames()
    {
        QVERIFY(m_ops->validateName("notes.txt").isEmpty());
        QVERIFY(!m_ops->validateName(" ").isEmpty());
        QVERIFY(!m_ops->validateName("a/b").isEmpty());
        QVERIFY(!m_ops->validateName("..").isEmpty());
    }

    void createFolderUndoRedo()
    {
        QDir().mkpath(path("a"));
        QVERIFY(m_ops->createFolder(path("a"), "new").isEmpty());
        QVERIFY(QDir(path("a/new")).exists());
        QVERIFY(!m_ops->createFolder(path("a"), "new").isEmpty()); // already exists

        m_ops->undo();
        wait();
        QVERIFY(!QDir(path("a/new")).exists());
        QVERIFY(m_ops->canRedo());
        m_ops->redo();
        wait();
        QVERIFY(QDir(path("a/new")).exists());
    }

    void renameUndo()
    {
        write("a/old.txt", "data");
        QVERIFY(m_ops->rename(path("a/old.txt"), "new.txt").isEmpty());
        QCOMPARE(read("a/new.txt"), QByteArray("data"));

        write("a/taken.txt");
        QVERIFY(!m_ops->rename(path("a/new.txt"), "taken.txt").isEmpty());

        m_ops->undo();
        wait();
        QCOMPARE(read("a/old.txt"), QByteArray("data"));
        QVERIFY(!QFile::exists(path("a/new.txt")));
    }

    void copiesTreesAndUndoTrashesTheCopy()
    {
        write("src/folder/one.txt", "1");
        write("src/folder/deep/two.txt", "2");
        QDir().mkpath(path("dst"));

        m_ops->copy({path("src/folder")}, path("dst"), FileOperations::Skip);
        wait();
        QCOMPARE(read("dst/folder/deep/two.txt"), QByteArray("2"));
        QCOMPARE(read("src/folder/one.txt"), QByteArray("1"));

        m_ops->undo();
        wait();
        QVERIFY(!QDir(path("dst/folder")).exists());
        QVERIFY(QDir(path("trash/folder")).exists()); // not deleted
        m_ops->redo();
        wait();
        QCOMPARE(read("dst/folder/one.txt"), QByteArray("1"));
    }

    void copyIntoTheSameFolderKeepsBoth()
    {
        write("a/file.txt", "1");
        m_ops->copy({path("a/file.txt")}, path("a"), FileOperations::Skip);
        wait();
        QCOMPARE(read("a/file (copy).txt"), QByteArray("1"));
    }

    void conflictPolicies()
    {
        write("src/file.txt", "new");
        write("dst/file.txt", "old");
        QCOMPARE(m_ops->conflicts({path("src/file.txt")}, path("dst")), QStringList{"file.txt"});

        m_ops->copy({path("src/file.txt")}, path("dst"), FileOperations::Skip);
        wait();
        QCOMPARE(read("dst/file.txt"), QByteArray("old"));

        m_ops->copy({path("src/file.txt")}, path("dst"), FileOperations::KeepBoth);
        wait();
        QCOMPARE(read("dst/file (copy).txt"), QByteArray("new"));

        m_ops->copy({path("src/file.txt")}, path("dst"), FileOperations::Replace);
        wait();
        QCOMPARE(read("dst/file.txt"), QByteArray("new"));
        QCOMPARE(read("trash/file.txt"), QByteArray("old")); // the replaced file is recoverable

        m_ops->undo(); // brings the replaced file back
        wait();
        QCOMPARE(read("dst/file.txt"), QByteArray("old"));
    }

    // Drag and drop hands over folder paths with a trailing slash. They must
    // name the folder itself: no bogus conflict, and Replace must never aim
    // at the destination folder.
    void trailingSlashNamesTheFolderItself()
    {
        write("home/folder/file.txt", "1");
        write("home/note.txt", "2");
        QDir().mkpath(path("dst"));
        const QStringList sources{path("home/folder") + "/", path("home/note.txt")};
        QCOMPARE(core::fs::normalized(sources), (QStringList{path("home/folder"), path("home/note.txt")}));
        QCOMPARE(core::fs::normalized({"", "relative/x", "/"}), QStringList{});

        QCOMPARE(m_ops->conflicts(sources, path("home")), QStringList{});
        QCOMPARE(m_ops->conflicts(sources, path("dst")), QStringList{});

        m_ops->move(sources, path("home"), FileOperations::Replace); // same folder: nothing to do
        wait();
        QCOMPARE(read("home/folder/file.txt"), QByteArray("1"));
        QVERIFY(QDir(path("trash")).isEmpty());

        m_ops->move(sources, path("dst"), FileOperations::Replace);
        wait();
        QCOMPARE(read("dst/folder/file.txt"), QByteArray("1"));
        QCOMPARE(read("dst/note.txt"), QByteArray("2"));
        QVERIFY(QDir(path("trash")).isEmpty());
    }

    void moveAndUndo()
    {
        write("src/file.txt", "1");
        QDir().mkpath(path("dst"));
        m_ops->move({path("src/file.txt")}, path("dst"), FileOperations::Skip);
        wait();
        QVERIFY(!QFile::exists(path("src/file.txt")));
        QCOMPARE(read("dst/file.txt"), QByteArray("1"));

        m_ops->undo();
        wait();
        QCOMPARE(read("src/file.txt"), QByteArray("1"));
    }

    void refusesToPutAFolderInsideItself()
    {
        write("a/inner/file.txt");
        QSignalSpy failed(m_ops, &FileOperations::failed);
        m_ops->move({path("a")}, path("a/inner"), FileOperations::Skip);
        wait();
        QCOMPARE(failed.count(), 1);
        QVERIFY(QFile::exists(path("a/inner/file.txt")));
    }

    void trashAndRestore()
    {
        write("a/one.txt", "1");
        write("a/two.txt", "2");
        QSignalSpy finished(m_ops, &FileOperations::finished);
        m_ops->trash({path("a/one.txt"), path("a/two.txt")});
        wait();
        QVERIFY(!QFile::exists(path("a/one.txt")));
        QCOMPARE(finished.count(), 1);
        QCOMPARE(finished.first().at(1).toBool(), true);

        m_ops->undo();
        wait();
        QCOMPARE(read("a/one.txt"), QByteArray("1"));
        QCOMPARE(read("a/two.txt"), QByteArray("2"));
    }
};

QTEST_GUILESS_MAIN(FileOpsTest)
#include "tst_fileops.moc"
