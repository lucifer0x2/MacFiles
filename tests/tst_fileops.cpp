#include "core/FileOperations.h"
#include "core/FileSystem.h"
#include "core/ItemProperties.h"

#include <QDir>
#include <QFile>
#include <QLocale>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using core::FileOperations;
namespace fs = core::fs;

// Every test works inside a fresh temporary directory, with a fake Trash in it.
class FileOpsTest : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_dir;
    FileOperations *m_ops = nullptr;

    QString path(const QString &relative) const { return m_dir->filePath(relative); }

    // Names a copy leaves behind while it is not finished.
    QStringList partials(const QString &relative) const
    {
        return QDir(path(relative)).entryList({".macfiles-partial-*"}, QDir::AllEntries | QDir::Hidden | QDir::System);
    }

    // chmod for one test; the returned guard restores the permissions, so the
    // temporary directory can be removed even when the test fails.
    [[nodiscard]] auto lock(const QString &relative, QFile::Permissions permissions)
    {
        const QString target = path(relative);
        const QFile::Permissions before = QFile::permissions(target);
        QFile::setPermissions(target, permissions);
        return qScopeGuard([target, before] { QFile::setPermissions(target, before); });
    }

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
        // A fresh directory per test: clearing a shared one would clear the
        // current directory if the temporary one could not be made.
        m_dir = std::make_unique<QTemporaryDir>();
        QVERIFY(m_dir->isValid());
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
        m_dir.reset();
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

    // "alias" is a symbolic link to "a": the destination "alias/inner" is
    // inside "a" although its text is not. So is "A/inner" on a
    // case-insensitive volume.
    void refusesToPutAFolderInsideItselfThroughAnAlias()
    {
        write("a/inner/file.txt");
        QVERIFY(QFile::link(path("a"), path("alias")));
        QStringList destinations{path("alias/inner")};
        if (QFileInfo::exists(path("A")))
            destinations.append(path("A/inner"));

        for (const QString &destination : std::as_const(destinations)) {
            QSignalSpy failed(m_ops, &FileOperations::failed);
            m_ops->copy({path("a")}, destination, FileOperations::Replace);
            wait();
            m_ops->move({path("a")}, destination, FileOperations::Replace);
            wait();
            QCOMPARE(failed.count(), 2);
            QCOMPARE(QDir(path("a/inner")).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden),
                     QStringList{"file.txt"});
            QVERIFY(QDir(path("trash")).isEmpty());
        }
    }

    // The same folder reached through an alias: the source must not count as
    // a conflict with itself, or Replace would trash it.
    void copyIntoTheSameFolderThroughAnAliasKeepsBoth()
    {
        write("a/file.txt", "1");
        QVERIFY(QFile::link(path("a"), path("alias")));
        QCOMPARE(m_ops->conflicts({path("a/file.txt")}, path("alias")), QStringList{});
        m_ops->copy({path("a/file.txt")}, path("alias"), FileOperations::Replace);
        wait();
        QCOMPARE(read("a/file.txt"), QByteArray("1"));
        QCOMPARE(read("a/file (copy).txt"), QByteArray("1"));
        QVERIFY(QDir(path("trash")).isEmpty());
    }

    void copyKeepsRelativeSymlinksRelative()
    {
        write("src/folder/target.txt", "t");
        QVERIFY(QFile::link("target.txt", path("src/folder/link")));
        QDir().mkpath(path("dst"));
        m_ops->copy({path("src/folder")}, path("dst"), FileOperations::Skip);
        wait();
        QCOMPARE(QFileInfo(path("dst/folder/link")).readSymLink(), QString("target.txt"));
        QCOMPARE(read("dst/folder/link"), QByteArray("t")); // resolves inside the copy
    }

    // A walk that skips what it cannot read must not pass for a complete
    // copy: a move would then remove what was never copied.
    void incompleteCopyLeavesNothingAndKeepsTheSource()
    {
        write("src/folder/one.txt", "1");
        write("src/folder/locked/two.txt", "2");
        QDir().mkpath(path("dst"));
        {
            const auto restore = lock("src/folder/locked", {});
            if (QDir(path("src/folder/locked")).isReadable())
                QSKIP("Permissions are not enforced for this user.");

            QString error;
            QCOMPARE(fs::moveByCopying(path("src/folder"), path("dst/folder"), &error), fs::MoveResult::Failed);
            QVERIFY(!error.isEmpty());
            QVERIFY(!fs::exists(path("dst/folder")));
            QCOMPARE(partials("dst"), QStringList{});

            QSignalSpy failed(m_ops, &FileOperations::failed);
            m_ops->copy({path("src/folder")}, path("dst"), FileOperations::Skip);
            wait();
            QCOMPARE(failed.count(), 1);
            QVERIFY(!fs::exists(path("dst/folder")));
            QCOMPARE(partials("dst"), QStringList{});
            QVERIFY(!m_ops->canUndo());
        }
        QCOMPARE(read("src/folder/one.txt"), QByteArray("1"));
        QCOMPARE(read("src/folder/locked/two.txt"), QByteArray("2"));
    }

    void moveByCopyingRemovesTheOriginalOnlyWhenComplete()
    {
        write("src/folder/one.txt", "1");
        write("src/folder/deep/two.txt", "2");
        QVERIFY(QFile::link("one.txt", path("src/folder/link")));
        QDir().mkpath(path("dst"));

        QString error;
        QCOMPARE(fs::moveByCopying(path("src/folder"), path("dst/folder"), &error), fs::MoveResult::Moved);
        QVERIFY(error.isEmpty());
        QCOMPARE(read("dst/folder/one.txt"), QByteArray("1"));
        QCOMPARE(read("dst/folder/deep/two.txt"), QByteArray("2"));
        QCOMPARE(QFileInfo(path("dst/folder/link")).readSymLink(), QString("one.txt"));
        QVERIFY(!fs::exists(path("src/folder")));
        QCOMPARE(partials("dst"), QStringList{});
    }

    // The copy is complete but a folder of the original refuses removal:
    // the move still counts, and says what was left.
    void moveByCopyingReportsWhatItCouldNotRemove()
    {
        write("src/folder/kept/two.txt", "2");
        QDir().mkpath(path("dst"));
        const auto restore = lock("src/folder/kept", QFile::ReadOwner | QFile::ExeOwner);
        if (QFileInfo(path("src/folder/kept")).isWritable())
            QSKIP("Permissions are not enforced for this user.");

        QString error;
        QCOMPARE(fs::moveByCopying(path("src/folder"), path("dst/folder"), &error), fs::MoveResult::OriginalLeft);
        QVERIFY(!error.isEmpty());
        QCOMPARE(read("dst/folder/kept/two.txt"), QByteArray("2"));
        QCOMPARE(partials("dst"), QStringList{});
    }

    // Drops hand over folders with a trailing slash, and may name an item twice.
    void messagesNameTheDroppedItem()
    {
        write("home/folder/file.txt");
        QDir().mkpath(path("dst"));
        QSignalSpy finished(m_ops, &FileOperations::finished);
        m_ops->copy({path("home/folder") + "/", path("home/folder")}, path("dst"), FileOperations::Skip);
        wait();
        QCOMPARE(finished.count(), 1);
        QCOMPARE(finished.takeFirst().at(0).toString(), QString("\"folder\" copied"));

        m_ops->move({path("dst/folder") + "/"}, path("home"), FileOperations::KeepBoth);
        wait();
        QCOMPARE(finished.takeFirst().at(0).toString(), QString("\"folder\" moved"));

        m_ops->trash({path("home/folder (copy)") + "/"});
        wait();
        QCOMPARE(finished.takeFirst().at(0).toString(), QString("\"folder (copy)\" moved to Trash"));
    }

    // A symbolic link counts as the link itself, not as the file it points to.
    void propertiesCountLinksNotTargets()
    {
        write("big.bin", QByteArray(4000, 'x'));
        write("box/small.bin", QByteArray(10, 'x'));
        QVERIFY(QFile::link(path("big.bin"), path("box/link")));
        QVERIFY(QFile::link(path("big.bin"), path("link")));
        const qint64 linkSize = fs::ownSize(QFileInfo(path("link")));
        QVERIFY(linkSize > 0 && linkSize < 4000);

        core::ItemProperties properties;
        properties.setPaths({path("link")});
        QCOMPARE(properties.size(), QLocale().formattedDataSize(linkSize));
        properties.setPaths({path("box")});
        QTRY_VERIFY(!properties.isBusy());
        QCOMPARE(properties.size(), QLocale().formattedDataSize(10 + linkSize));
    }

    // One image shows its pixel size; anything else shows none and is never read for it.
    void propertiesShowTheSizeOfAnImage()
    {
        write("photo.png", QByteArray("\x89PNG\r\n\x1a\n", 8));
        write("notes.txt", QByteArray("text"));
        QStringList asked;
        core::ItemProperties::setImageSizeFunction([&asked](const QString &file) {
            asked.append(QFileInfo(file).fileName());
            return QSize(3840, 1);
        });
        const auto reset = qScopeGuard([] { core::ItemProperties::setImageSizeFunction({}); });

        core::ItemProperties properties;
        properties.setPaths({path("photo.png")});
        QCOMPARE(properties.imageWidth(), QLocale().toString(3840) + " pixels");
        QCOMPARE(properties.imageHeight(), QString("1 pixel"));
        properties.setPaths({path("notes.txt")});
        QVERIFY(properties.imageWidth().isEmpty() && properties.imageHeight().isEmpty());
        properties.setPaths({path("photo.png"), path("notes.txt")});
        QVERIFY(properties.imageWidth().isEmpty());
        QCOMPARE(asked, QStringList{"photo.png"});
    }

    // Closing the window stops the count but keeps what it shows.
    void propertiesCancelKeepsTheFields()
    {
        write("box/a.bin", QByteArray(10, 'x'));
        core::ItemProperties properties;
        properties.setPaths({path("box")});
        QVERIFY(properties.isBusy());
        const QString title = properties.title(), size = properties.size();
        properties.cancel();
        QTest::qWait(100); // a count that ignored the cancel would land meanwhile
        QCOMPARE(properties.paths(), QStringList{path("box")});
        QCOMPARE(properties.title(), title);
        QCOMPARE(properties.size(), size);
        QVERIFY(properties.isBusy());

        properties.setPaths({path("box")});
        QTRY_VERIFY(!properties.isBusy());
        QCOMPARE(properties.contents(), QString("1 item"));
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
