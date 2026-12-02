// The folder listing: sort orders, hidden files and icons per file type.
#include "core/FolderModel.h"
#include "core/ItemProperties.h"
#include "core/Location.h"

#include <QDateTime>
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
};

QTEST_GUILESS_MAIN(FolderTest)
#include "tst_folder.moc"
