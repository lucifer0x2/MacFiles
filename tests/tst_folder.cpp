// The folder listing: sort orders, hidden files and icons per file type.
#include "core/FileIcons.h"
#include "core/FolderEntry.h"
#include "core/FolderModel.h"
#include "core/ItemProperties.h"
#include "core/Location.h"
#include "core/Packages.h"
#include "core/Places.h"

#include <QDateTime>
#include <QMimeDatabase>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QTest>

using core::FolderModel;
using core::SortKey;

class FolderTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    FolderModel m_folder;

    void write(const QString &name, int bytes = 0, int daysAgo = 0)
    {
        QVERIFY(m_dir.isValid()); // or the path is relative: files would land in the current folder
        QFile file(m_dir.filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(name.endsWith(".bin") ? QByteArray(bytes, '\0') : QByteArray(bytes, 'x'));
        file.flush(); // or the write lands after the time is set
        if (daysAgo > 0)
            QVERIFY(file.setFileTime(QDateTime::currentDateTime().addDays(-daysAgo), QFileDevice::FileModificationTime));
    }

    QStringList names() const
    {
        QStringList result;
        for (int row = 0; row < m_folder.rowCount(); ++row)
            result.append(m_folder.data(m_folder.index(row), FolderModel::NameRole).toString());
        return result;
    }

    QString role(const QString &name, FolderModel::Role role) const
    {
        const int row = m_folder.rowOf(m_dir.filePath(name));
        return m_folder.data(m_folder.index(row), role).toString();
    }

    void sortBy(SortKey key, bool descending)
    {
        m_folder.setSortKey(static_cast<int>(key));
        m_folder.setSortDescending(descending);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        QVERIFY(QDir(m_dir.path()).mkpath("zoo"));
        QVERIFY(QDir(m_dir.path()).mkpath("Attic"));
        write("file10.txt", 30, 3);
        write("file2.txt", 10, 1);
        write("Apple.png", 20, 2);
        write(".secret", 5, 4);
        m_folder.setPath(m_dir.path());
    }

    void namesSortNaturallyWithFoldersFirst()
    {
        sortBy(SortKey::Name, false);
        QCOMPARE(names(), (QStringList{"Attic", "zoo", "Apple.png", "file2.txt", "file10.txt"}));
        sortBy(SortKey::Name, true);
        QCOMPARE(names(), (QStringList{"zoo", "Attic", "file10.txt", "file2.txt", "Apple.png"}));
    }

    void sizeDateAndTypeOrders()
    {
        sortBy(SortKey::Size, true);
        QCOMPARE(names().mid(2), (QStringList{"file10.txt", "Apple.png", "file2.txt"}));
        sortBy(SortKey::Modified, true); // newest first
        QCOMPARE(names().mid(2), (QStringList{"file2.txt", "Apple.png", "file10.txt"}));
        sortBy(SortKey::Modified, false);
        QCOMPARE(names().mid(2), (QStringList{"file10.txt", "Apple.png", "file2.txt"}));
        sortBy(SortKey::Type, false); // same type: by name
        const QStringList byType = names().mid(2);
        QVERIFY(byType.indexOf("file2.txt") + 1 == byType.indexOf("file10.txt"));
        sortBy(SortKey::Name, false);
    }

    void hiddenFilesAppearOnlyWhenAsked()
    {
        QVERIFY(!names().contains(".secret"));
        m_folder.setShowHidden(true);
        QVERIFY(names().contains(".secret"));
        m_folder.setShowHidden(false);
        QCOMPARE(m_folder.rowCount(), 5);
    }

    void iconsFollowTheFileType_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("icon");
        QTest::newRow("folder") << "Attic" << "folder";
        QTest::newRow("text") << "file2.txt" << "text-x-generic";
        QTest::newRow("image") << "Apple.png" << "image-x-generic";
        QTest::newRow("audio") << "song.mp3" << "audio-x-generic";
        QTest::newRow("video") << "clip.mp4" << "video-x-generic";
        QTest::newRow("web page") << "page.html" << "text-html";
        QTest::newRow("script") << "run.sh" << "text-x-script";
        QTest::newRow("archive") << "bundle.zip" << "package-x-generic";
        QTest::newRow("document") << "paper.pdf" << "x-office-document";
        QTest::newRow("spreadsheet") << "table.ods" << "x-office-spreadsheet";
        QTest::newRow("font") << "face.ttf" << "font-x-generic";
        QTest::newRow("empty, no extension") << "NOTES" << "text-x-generic";
        QTest::newRow("unknown") << "blob.bin" << "application-x-generic";
    }

    void iconsFollowTheFileType()
    {
        QFETCH(QString, name);
        QFETCH(QString, icon);
        if (!QFile::exists(m_dir.filePath(name)))
            write(name, name == "blob.bin" ? 64 : 0);
        m_folder.refreshNow();
        QCOMPARE(role(name, FolderModel::IconNameRole), icon);
        // Every answer is an icon the app ships.
        QVERIFY2(QFile::exists(QStringLiteral(SOURCE_DIR "/assets/icons/%1.svg").arg(icon)), qPrintable(icon));
    }

    // Types are remembered per extension, but some names are matched as a
    // whole or by a longer pattern: neither may decide the type of the other.
    void typesDoNotDependOnWhichFileCameFirst()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QStringList names{"CMakeLists.txt", "a_assay.txt", "notes.txt", "backup.tar.bz2", "old.bz2"};
        const QMimeDatabase database;
        QHash<QString, QString> expected;
        for (const QString &name : names) {
            QFile file(dir.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly) && file.write("x\n") == 2);
            expected.insert(name, database.mimeTypeForFile(dir.filePath(name), QMimeDatabase::MatchExtension).name());
        }
        QVERIFY2(expected.value("a_assay.txt") != expected.value("notes.txt")
                     || expected.value("CMakeLists.txt") != expected.value("notes.txt"),
                 "the type database no longer tells these names apart: pick others");

        for (const bool plainFirst : {false, true}) {
            core::forgetFileTypes();
            QStringList order = names;
            if (plainFirst)
                std::reverse(order.begin(), order.end());
            for (const QString &name : std::as_const(order))
                QCOMPARE(core::fileTypeOf(QFileInfo(dir.filePath(name))).name(), expected.value(name));
        }
    }

    void sharedLibrariesAndScriptsHaveTheirOwnIcons()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        // The start of a little-endian 64-bit ELF shared object. Qt's type
        // database knows ".so" only as "some bytes", so the content decides.
        QByteArray library("\x7f" "ELF\x02\x01\x01", 7);
        library.resize(64, '\0');
        library[16] = 3; // a shared object
        // Other names known only as "some bytes" are not read: listing them stays cheap.
        const QList<QPair<QString, QByteArray>> files{{"libdemo.so", library},
                                                      {"libdemo.so.1.2", library},
                                                      {"firmware.bin", library},
                                                      {"build.sh", "#!/bin/sh\necho hi\n"}};
        for (const auto &[name, content] : files) {
            QFile file(dir.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly) && file.write(content) == content.size());
        }
        FolderModel folder;
        folder.setPath(dir.path());
        const auto icon = [&](const QString &name) {
            return folder.data(folder.index(folder.rowOf(dir.filePath(name))), FolderModel::IconNameRole).toString();
        };
        QCOMPARE(icon("libdemo.so"), QString("application-x-sharedlib"));
        QCOMPARE(icon("libdemo.so.1.2"), QString("application-x-sharedlib"));
        QCOMPARE(core::fileTypeOf(QFileInfo(dir.filePath("firmware.bin"))).name(), QString("application/octet-stream"));
        QCOMPARE(icon("build.sh"), QString("text-x-script"));

        // By type name: "x-sh" is also part of these.
        const QMimeDatabase database;
        const QFileInfo info(dir.filePath("libdemo.so"));
        QCOMPARE(core::iconNameFor(info, database.mimeTypeForName("application/x-sharedlib")),
                 QString("application-x-sharedlib"));
        QVERIFY(core::iconNameFor(info, database.mimeTypeForName("application/x-shockwave-flash")) != "text-x-script");
        QCOMPARE(core::iconNameFor(info, database.mimeTypeForName("application/x-shellscript")), QString("text-x-script"));
    }

    void onlyImagesHaveAThumbnail()
    {
        QVERIFY(role("Apple.png", FolderModel::ThumbnailRole).endsWith("/" + m_dir.filePath("Apple.png")));
        QVERIFY(role("file2.txt", FolderModel::ThumbnailRole).isEmpty());
        QVERIFY(role("Attic", FolderModel::ThumbnailRole).isEmpty());
    }

    void pathBarStartsAtTheInnermostRoot()
    {
        const auto names = [](const QVariantList &crumbs) {
            QStringList result;
            for (const QVariant &crumb : crumbs)
                result.append(crumb.toMap().value("name").toString());
            return result;
        };
        const QList<core::PathRoot> roots{{"Home", "/data/me"}, {"Trash", "/data/me/.Trash"}, {"Stick", "/mnt/stick"}};
        QCOMPARE(names(core::pathCrumbs("/data/me/Music/Live", roots)), (QStringList{"Home", "Music", "Live"}));
        QCOMPARE(names(core::pathCrumbs("/data/me", roots)), QStringList{"Home"});
        QCOMPARE(names(core::pathCrumbs("/data/me/.Trash/old", roots)), (QStringList{"Trash", "old"}));
        QCOMPARE(names(core::pathCrumbs("/mnt/stick/a", roots)), (QStringList{"Stick", "a"}));
        QCOMPARE(names(core::pathCrumbs("/data/mean", roots)), (QStringList{"File System", "data", "mean"}));
        QCOMPARE(names(core::pathCrumbs("/", roots)), QStringList{"File System"});
        const QVariantList crumbs = core::pathCrumbs("/data/me/Music/Live", roots);
        QCOMPARE(crumbs.at(1).toMap().value("path").toString(), QString("/data/me/Music"));
        QCOMPARE(core::pathCrumbs("/usr/lib", roots).at(0).toMap().value("path").toString(), QString("/"));
    }

    void hiddenFilesAreMarked()
    {
        m_folder.setPath(m_dir.path());
        m_folder.setShowHidden(true);
        const int hidden = m_folder.rowOf(m_folder.path() + "/.secret");
        const int plain = m_folder.rowOf(m_folder.path() + "/file2.txt");
        QVERIFY2(hidden >= 0 && plain >= 0, qPrintable(names().join(' ')));
        QCOMPARE(m_folder.data(m_folder.index(hidden), FolderModel::HiddenRole).toBool(), true);
        QCOMPARE(m_folder.data(m_folder.index(plain), FolderModel::HiddenRole).toBool(), false);
        m_folder.setShowHidden(false);
    }

    // Places come from the home folder given, never from the logged-in user's.
    void placesFollowTheGivenHomeFolder()
    {
        QTemporaryDir home;
        QVERIFY(home.isValid());
        QVERIFY(QDir(home.path()).mkpath("Documents"));
        QVERIFY(QDir(home.path()).mkpath("Pictures"));
        QStringList names, paths;
        for (const QVariant &place : core::standardPlaces(home.path())) {
            names.append(place.toMap().value("name").toString());
            paths.append(place.toMap().value("path").toString());
        }
        QCOMPARE(names, (QStringList{"Home", "Documents", "Pictures"}));
        QCOMPARE(paths, (QStringList{QDir::cleanPath(home.path()), home.filePath("Documents"), home.filePath("Pictures")}));
    }

    void typedLocationsResolveToFolders()
    {
        const QString root = QDir(m_dir.path()).absolutePath();
        QCOMPARE(core::resolveLocation("~", "/", root), root);
        QCOMPARE(core::resolveLocation(" ~/zoo/ ", "/", root), root + "/zoo");
        QCOMPARE(core::resolveLocation("zoo", root, "/"), root + "/zoo");
        QCOMPARE(core::resolveLocation("..", root + "/zoo", "/"), root);
        QCOMPARE(core::resolveLocation(QUrl::fromLocalFile(root + "/Attic").toString(), "/", "/"), root + "/Attic");
        QCOMPARE(core::resolveLocation(root + "/file2.txt", "/", "/"), root); // a file: the folder it is in
        QCOMPARE(core::resolveLocation(root + "/missing", "/", "/"), QString());
        QCOMPARE(core::resolveLocation("  ", root, root), QString());
    }

    void propertiesDescribeFilesAndCountFolders()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath("box/inner"));
        const auto put = [&dir](const QString &name, int bytes) {
            QFile file(dir.filePath(name));
            if (!file.open(QIODevice::WriteOnly))
                return false;
            file.write(QByteArray(bytes, 'x'));
            return true;
        };
        QVERIFY(put("note.txt", 1500) && put("box/a.bin", 1000) && put("box/inner/b.bin", 2000));

        core::ItemProperties properties;
        properties.setPaths({dir.filePath("note.txt")});
        QCOMPARE(properties.title(), QString("note.txt"));
        QVERIFY(properties.kind().contains("plain")); // the type's description, or its name where Qt has none
        QCOMPARE(properties.size(), QLocale().formattedDataSize(1500));
        QCOMPARE(properties.location(), QDir(dir.path()).absolutePath());
        QCOMPARE(properties.access(), QString("Read and write"));
        QVERIFY(!properties.modified().isEmpty() && properties.contents().isEmpty() && !properties.isBusy());

        properties.setPaths({dir.filePath("box")});
        QCOMPARE(properties.kind(), QString("Folder"));
        QVERIFY(properties.isBusy());
        QTRY_VERIFY(!properties.isBusy());
        QCOMPARE(properties.contents(), QString("3 items")); // a.bin, inner, b.bin
        QCOMPARE(properties.size(), QLocale().formattedDataSize(3000));

        properties.setPaths({dir.filePath("box"), dir.filePath("note.txt")});
        QCOMPARE(properties.title(), QString("2 items"));
        QVERIFY(properties.kind().isEmpty() && properties.iconName().isEmpty());
        QTRY_VERIFY(!properties.isBusy());
        QCOMPARE(properties.size(), QLocale().formattedDataSize(4500));
    }

    // Packages (applications and alike) are one item: they sort with the
    // files, do not open as folders, get the platform's picture and its name
    // for their kind. The platform is asked once per extension.
    void packagesAreOneItem()
    {
        FolderModel folder; // lists the home folder: before the counting starts
        QStringList asked;
        core::setPackageKindFunction([&asked](const QString &extension) {
            asked.append(extension);
            return extension == "app" ? core::PackageKind{true, "Application"} : core::PackageKind{};
        });
        const auto reset = qScopeGuard([] { core::setPackageKindFunction({}); });
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        for (const char *folder : {"Tool.app/Contents", "Other.APP/Contents", "notes.d", "zeta"})
            QVERIFY(QDir(dir.path()).mkpath(folder));
        for (const char *file : {"Tool.app/Contents/Info.plist", "Other.APP/Contents/Info.plist", "middle.txt"}) {
            QFile made(dir.filePath(file));
            QVERIFY(made.open(QIODevice::WriteOnly));
        }

        folder.setPath(dir.path());
        QStringList listed;
        for (int row = 0; row < folder.rowCount(); ++row)
            listed.append(folder.data(folder.index(row), FolderModel::NameRole).toString());
        QCOMPARE(listed, QStringList({"notes.d", "zeta", "middle.txt", "Other.APP", "Tool.app"}));
        std::sort(asked.begin(), asked.end());
        QCOMPARE(asked, QStringList({"app", "d"})); // once per extension, in lower case

        const int tool = folder.rowOf(dir.filePath("Tool.app"));
        const QModelIndex index = folder.index(tool);
        QVERIFY(folder.isPackageAt(tool) && !folder.isDirAt(tool));
        QVERIFY(!folder.data(index, FolderModel::IsDirRole).toBool());
        QVERIFY(folder.data(index, FolderModel::SizeRole).toString().isEmpty()); // no size, as a folder
        QVERIFY(folder.data(index, FolderModel::ThumbnailRole).toString().endsWith("/Tool.app"));
        QCOMPARE(folder.data(index, FolderModel::IconNameRole).toString(), QString("application-x-executable"));
        const int notes = folder.rowOf(dir.filePath("notes.d"));
        QVERIFY(folder.isDirAt(notes) && !folder.isPackageAt(notes));
        QVERIFY(folder.data(folder.index(notes), FolderModel::ThumbnailRole).toString().isEmpty());

        folder.open(tool);
        QCOMPARE(folder.path(), QDir(dir.path()).absolutePath()); // opening is the app's business
        folder.setPath(dir.filePath("Tool.app")); // Show Contents
        QCOMPARE(folder.rowCount(), 1);

        // By type, packages are named as the platform names them.
        folder.setPath(dir.path());
        folder.setSortKey(static_cast<int>(SortKey::Type));
        QCOMPARE(folder.rowOf(dir.filePath("Tool.app")), 3); // "Application" before the text file's type

        core::ItemProperties properties;
        properties.setPaths({dir.filePath("Tool.app")});
        QCOMPARE(properties.kind(), QString("Application"));
        QVERIFY(properties.thumbnail().endsWith("/Tool.app"));
        QTRY_VERIFY(!properties.isBusy());
        QVERIFY(properties.contents().isEmpty()); // one item, as in Finder

        // Selected with a folder, a package adds its size but none of its items.
        const auto fill = [&dir](const char *name, int bytes) {
            QFile file(dir.filePath(name));
            return file.open(QIODevice::WriteOnly) && file.write(QByteArray(bytes, 'x')) == bytes;
        };
        QVERIFY(fill("Tool.app/Contents/Info.plist", 700) && fill("notes.d/note.txt", 300));
        properties.setPaths({dir.filePath("Tool.app"), dir.filePath("notes.d")});
        QTRY_VERIFY(!properties.isBusy());
        QCOMPARE(properties.contents(), QString("1 item")); // note.txt
        QCOMPARE(properties.size(), QLocale().formattedDataSize(1000));
        properties.setPaths({dir.filePath("Tool.app"), dir.filePath("middle.txt")});
        QTRY_VERIFY(!properties.isBusy());
        QVERIFY(properties.contents().isEmpty()); // no folder selected
        QCOMPARE(properties.size(), QLocale().formattedDataSize(700));

        // Without the platform, well-known extensions still count.
        core::setPackageKindFunction({});
        QVERIFY(core::isPackage(QFileInfo(dir.filePath("Tool.app"))));
        QCOMPARE(core::packageKindOf(QFileInfo(dir.filePath("Tool.app"))).description, QString("Application"));
        QVERIFY(!core::isPackage(QFileInfo(dir.filePath("notes.d"))));
        QVERIFY(!core::isPackage(QFileInfo(dir.filePath("middle.txt"))));
    }
};

QTEST_GUILESS_MAIN(FolderTest)
#include "tst_folder.moc"
