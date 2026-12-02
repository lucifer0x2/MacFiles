// Freedesktop icon theme lookup (core::IconThemeLibrary) on synthetic themes
// written into a temporary folder.
#include "core/IconTheme.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace core;

namespace {

bool writeFile(const QString &path, const QByteArray &content)
{
    if (!QDir().mkpath(QFileInfo(path).path()))
        return false;
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
}

// "Child" inherits "Parent", which inherits nothing; "hicolor" is the spec's last resort.
//   Child:   16x16/places (Fixed), scalable/places (Scalable 8..256), symbolic/actions (Scalable)
//   Parent:  32x32/mimetypes (Threshold), 64x64/mimetypes (Fixed)
//   hicolor: 48x48/apps
bool writeThemes(const QString &base)
{
    return writeFile(base + "/Child/index.theme",
                     "[Icon Theme]\nName=Child Icons\nName[de]=Kindersymbole\nComment=A test theme\n"
                     "Inherits=Parent,Child\n# a comment\n"
                     "Directories=16x16/places,scalable/places,symbolic/actions,missing-group\n\n"
                     "[16x16/places]\nSize=16\nType=Fixed\nContext=Places\n\n"
                     "[scalable/places]\nSize=48\nMinSize=8\nMaxSize=256\nType=Scalable\n\n"
                     "[symbolic/actions]\nSize=16\nMinSize=8\nMaxSize=512\nType=Scalable\n")
           && writeFile(base + "/Child/16x16/places/folder.png", "png16")
           && writeFile(base + "/Child/scalable/places/folder.svg", "<svg/>")
           && writeFile(base + "/Child/scalable/places/user-home.svg", "<svg/>")
           && writeFile(base + "/Child/symbolic/actions/go-next-symbolic.svg", "<svg/>")
           && writeFile(base + "/Parent/index.theme",
                        "[Icon Theme]\nName=Parent Icons\nInherits=Child\n"
                        "Directories=32x32/mimetypes,64x64/mimetypes\nScaledDirectories=32x32@2/mimetypes\n"
                        "[32x32/mimetypes]\nSize=32\n"
                        "[32x32@2/mimetypes]\nSize=32\nScale=2\n"
                        "[64x64/mimetypes]\nSize=64\nType=Fixed\n")
           && writeFile(base + "/Parent/32x32/mimetypes/text-x-generic.png", "png32")
           && writeFile(base + "/Parent/32x32@2/mimetypes/text-x-generic.png", "png32@2")
           && writeFile(base + "/Parent/64x64/mimetypes/text-x-generic.png", "png64")
           && writeFile(base + "/Parent/64x64/mimetypes/image-x-generic.png", "png64")
           && writeFile(base + "/hicolor/index.theme", "[Icon Theme]\nName=Hicolor\nDirectories=48x48/apps\n"
                                                       "[48x48/apps]\nSize=48\nType=Fixed\n")
           && writeFile(base + "/hicolor/48x48/apps/macfiles.png", "app")
           && writeFile(base + "/Hidden/index.theme", "[Icon Theme]\nName=Hidden\nHidden=true\nInherits=Child\n")
           && writeFile(base + "/NoIndex/16x16/folder.png", "x")
           && writeFile(base + "/Broken/index.theme", "[Something Else]\nName=Broken\n");
}

} // namespace

class IconThemeTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QString m_base;

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        m_base = m_dir.filePath("icons");
        QVERIFY(writeThemes(m_base));
    }

    void parsesTheIndex()
    {
        QString problem;
        const auto theme = parseIconThemeIndex("[Icon Theme]\nName=T\nInherits=A, B,,A\nDirectories=a,b\n"
                                               "[a]\nSize=24\n[b]\nSize=16\nScale=2\nType=Scalable\nMaxSize=64\n",
                                               "t", &problem);
        QVERIFY2(theme, qPrintable(problem));
        QCOMPARE(theme->name, QString("T"));
        QCOMPARE(theme->inherits, QStringList({"A", "B"}));
        QCOMPARE(theme->directories.size(), 2);
        const IconDirectory &a = theme->directories.at(0);
        QCOMPARE(a.type, IconDirectory::Type::Threshold); // the spec's default
        QCOMPARE(a.minSize, 24);
        QCOMPARE(a.threshold, 2);
        QVERIFY(a.matchesSize(26, 1) && !a.matchesSize(27, 1) && !a.matchesSize(24, 2));
        const IconDirectory &b = theme->directories.at(1);
        QCOMPARE(b.scale, 2);
        QCOMPARE(b.minSize, 16); // defaults to Size
        QVERIFY(b.matchesSize(64, 2) && !b.matchesSize(65, 2));
        QCOMPARE(b.sizeDistance(8, 1), 24); // 16 * 2 - 8

        QVERIFY(!parseIconThemeIndex("Name=X\n", "x", &problem));
        QVERIFY(problem.contains("Icon Theme"));
    }

    void listsThemesAndReportsFoldersThatAreNot()
    {
        IconThemeLibrary library(m_base);
        QStringList problems;
        library.rescan(&problems);
        QStringList ids;
        for (const IconThemeIndex &theme : library.themes())
            ids.append(theme.id);
        QCOMPARE(ids, QStringList({"Child", "hicolor", "Hidden", "Parent"})); // by display name
        QCOMPARE(problems.size(), 2);
        QVERIFY(problems.filter("NoIndex").size() == 1 && problems.filter("Broken").size() == 1);

        QCOMPARE(library.resolveId("child"), QString("Child"));
        QCOMPARE(library.resolveId("Parent Icons"), QString("Parent"));
        QCOMPARE(library.resolveId("Nothing"), QString());
    }

    void findsTheBestSizeInTheTheme()
    {
        IconThemeLibrary library(m_base);
        library.rescan();
        // A directory made for the size wins over a scalable one...
        QCOMPARE(library.lookup("Child", "folder", 16), m_base + "/Child/16x16/places/folder.png");
        // ...which serves every size it covers.
        QCOMPARE(library.lookup("Child", "folder", 64), m_base + "/Child/scalable/places/folder.svg");
        // Symbolic icons are ordinary names in their own directories.
        QCOMPARE(library.lookup("Child", "go-next-symbolic", 16), m_base + "/Child/symbolic/actions/go-next-symbolic.svg");
    }

    void followsInheritanceAndThenHicolor()
    {
        IconThemeLibrary library(m_base);
        library.rescan();
        // From the parent, at the closest size: 40 is within no directory's
        // range in Parent; 32 (Threshold 30..34) is 8 away, 32@2 and 64 are 24 away.
        QCOMPARE(library.lookup("Child", "text-x-generic", 40), m_base + "/Parent/32x32/mimetypes/text-x-generic.png");
        QCOMPARE(library.lookup("Child", "text-x-generic", 32, 2), m_base + "/Parent/32x32@2/mimetypes/text-x-generic.png");
        QCOMPARE(library.lookup("Child", "image-x-generic", 16), m_base + "/Parent/64x64/mimetypes/image-x-generic.png");
        // Parent inherits Child back: the cycle ends, and Child's icons are found.
        QCOMPARE(library.lookup("Parent", "user-home", 32), m_base + "/Child/scalable/places/user-home.svg");
        // A theme with no directories of its own (Hidden) inherits everything.
        QCOMPARE(library.lookup("Hidden", "folder", 16), m_base + "/Child/16x16/places/folder.png");
        QCOMPARE(library.lookup("Child", "macfiles", 48), m_base + "/hicolor/48x48/apps/macfiles.png");
    }

    void missingNamesAreLeftToTheBundledIcons()
    {
        IconThemeLibrary library(m_base);
        library.rescan();
        QCOMPARE(library.lookup("Child", "nautilus-search-filters-symbolic", 16), QString());
        QCOMPARE(library.lookup("Absent", "folder", 16), QString());
        QCOMPARE(library.lookup("Child", "../Parent/folder", 16), QString());
        QCOMPARE(library.lookup(QString(), "folder", 16), QString());
    }

    // Answers are cached until the next rescan.
    void rescanForgetsCachedAnswers()
    {
        IconThemeLibrary library(m_base);
        library.rescan();
        QCOMPARE(library.lookup("Child", "edit-copy-symbolic", 16), QString());
        const QString added = m_base + "/Child/symbolic/actions/edit-copy-symbolic.svg";
        QVERIFY(writeFile(added, "<svg/>"));
        QCOMPARE(library.lookup("Child", "edit-copy-symbolic", 16), QString());
        library.rescan();
        QCOMPARE(library.lookup("Child", "edit-copy-symbolic", 16), added);
        QVERIFY(QFile::remove(added));
    }
};

QTEST_GUILESS_MAIN(IconThemeTest)
#include "tst_icontheme.moc"
