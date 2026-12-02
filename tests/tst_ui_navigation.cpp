// Navigation: the path bar and the location entry, the sidebar with its
// volumes and bookmarks, and resizing it.
#include "UiCase.h"

#include <QJSValue>
#include <QWheelEvent>

class UiNavigationTest : public QObject, private UiCase
{
    Q_OBJECT

private slots:
    void initTestCase() { startCase(); }
    void init() { initCase(); }
    void cleanup() { cleanupCase(); }

    // Names of the path give up room from the left; the current folder keeps its own.
    void longPathShortensItsNamesFromTheLeft()
    {
        const QString deep = ui.dir.filePath("home/sub/" + QString(70, 'a') + "/the-current-folder");
        QVERIFY(QDir().mkpath(deep));
        ui.folder.setPath(deep);
        QQuickItem *crumbs = ui.window->findChild<QQuickItem *>("pathCrumbs");
        QVERIFY(crumbs && crumbs->clip());
        QQuickItem *row = crumbs->childItems().constFirst();
        const auto names = [this] { return pathNames(); };
        QTRY_COMPARE(names().size(), ui.folder.crumbs().size());
        QTRY_VERIFY(names().at(names().size() - 2)->property("truncated").toBool());
        QTRY_COMPARE(crumbs->property("overflow").toReal(), 0.0);
        QVERIFY(row->width() <= crumbs->width());
        QVERIFY(!names().constLast()->property("truncated").toBool());
        QCOMPARE(names().at(names().size() - 2)->property("elide").toInt(), 2); // Text.ElideMiddle

        // Left of a name that kept some of its room, every name is at the minimum.
        const qreal minimum = crumbs->property("minimumWidth").toReal();
        bool sawRoomLeft = false;
        const QList<QQuickItem *> items = names();
        for (auto it = items.crbegin(); it != items.crend(); ++it) {
            const bool truncated = (*it)->property("truncated").toBool();
            if (sawRoomLeft)
                QVERIFY(!truncated || (*it)->width() == minimum);
            sawRoomLeft = sawRoomLeft || truncated;
        }
    }

    // With every name at its minimum and still too wide, the line scrolls.
    void veryLongPathScrollsSidewaysWithTheWheel()
    {
        QString deep = ui.dir.filePath("home/sub"); // not in home: other cases count its rows
        for (int level = 0; level < 30; ++level)
            deep += QStringLiteral("/nested-folder-%1").arg(level);
        QVERIFY(QDir().mkpath(deep));
        ui.folder.setPath(deep);
        QQuickItem *crumbs = ui.window->findChild<QQuickItem *>("pathCrumbs");
        QQuickItem *row = crumbs->childItems().constFirst();
        QCOMPARE(ui.folder.path(), deep);
        QTRY_VERIFY2(crumbs->property("overflow").toReal() > 0,
                     qPrintable(QStringLiteral("row %1, bar %2").arg(row->width()).arg(crumbs->width())));
        QTRY_COMPARE(row->x() + row->width(), crumbs->width()); // rests on the current folder

        // One notch up on a wheel that only turns up and down.
        const QPointF local = crumbs->mapToScene(QPointF(crumbs->width() / 2, crumbs->height() / 2));
        QWheelEvent wheel(local, ui.window->mapToGlobal(local), QPoint(), QPoint(0, 120), Qt::NoButton,
                          Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(ui.window, &wheel);
        QCOMPARE(row->x() + row->width(), crumbs->width() + 60);

        ui.folder.setPath(ui.home());
        ui.folder.setPath(deep);
        QTRY_COMPARE(row->x() + row->width(), crumbs->width()); // a new path starts at its end
    }

    void clickOnAPathNameGoesThere()
    {
        ui.folder.setPath(ui.dir.filePath("home/sub"));
        QTRY_COMPARE(pathNames().size(), 2);
        QCOMPARE(pathNames().constFirst()->property("text").toString(), QString("Home"));
        ui.click(center(pathNames().constFirst()));
        QCOMPARE(ui.folder.path(), ui.home());
        QVERIFY(!ui.window->findChild<QQuickItem *>("locationEntry")->isVisible());
    }

    void typedLocationGoesThere()
    {
        QQuickItem *entry = ui.window->findChild<QQuickItem *>("locationEntry");
        QQuickItem *crumbs = ui.window->findChild<QQuickItem *>("pathCrumbs");
        QVERIFY(entry && !entry->isVisible());

        // The empty part of the bar turns it into a text field holding the path.
        ui.click(crumbs->mapToScene(QPointF(crumbs->width() - 10, crumbs->height() / 2)).toPoint());
        QVERIFY(entry->isVisible() && entry->hasActiveFocus());
        QCOMPARE(entry->property("text").toString(), ui.home());

        type("/no/such/place"); // replaces the selected path
        QTest::keyClick(ui.window, Qt::Key_Return);
        QVERIFY(entry->isVisible());
        QCOMPARE(ui.folder.path(), ui.home());

        QTest::keyClick(ui.window, Qt::Key_A, Qt::ControlModifier);
        type("~/sub");
        QTest::keyClick(ui.window, Qt::Key_Return);
        QCOMPARE(ui.folder.path(), ui.dir.filePath("home/sub"));
        QVERIFY(!entry->isVisible());

        QVERIFY(QMetaObject::invokeMethod(ui.window->findChild<QQuickItem *>("contentHeader"), "editLocation"));
        QVERIFY(entry->isVisible());
        QTest::keyClick(ui.window, Qt::Key_Escape);
        QVERIFY(!entry->isVisible());
        QCOMPARE(ui.folder.path(), ui.dir.filePath("home/sub"));
    }

    void volumeShowsInTheSidebarAndEjects()
    {
        QVERIFY(ui.sidebarRow("File System"));
        QVERIFY(!ui.sidebarRow("Stick"));
        const QString mount = ui.dir.filePath("home/sub"); // stands in for a mounted volume
        ui.volumes = {{"Stick", mount}};
        ui.devices.refresh();
        QTRY_VERIFY(ui.sidebarRowReady("Stick"));

        ui.click(UiHarness::centerOf(ui.sidebarRow("Stick")));
        QCOMPARE(ui.folder.path(), mount);

        QQuickItem *eject = UiHarness::findVisual(ui.sidebarRow("Stick"), [](QQuickItem *item) {
            return item->objectName() == "rowAction";
        });
        QVERIFY(eject && eject->isVisible());
        ui.click(UiHarness::centerOf(eject));
        QTRY_COMPARE(ui.ejected, QStringList{mount});
        QCOMPARE(ui.folder.path(), ui.home()); // left the volume before it went

        ui.volumes.clear();
        ui.devices.refresh();
        QTRY_VERIFY(!ui.sidebarRow("Stick"));
    }

    void bookmarkShowsInTheSidebarAndCanBeRemoved()
    {
        const QString folder = ui.dir.filePath("home/sub");
        ui.bookmarks.add(folder);
        ui.bookmarks.add(folder); // once is enough
        ui.bookmarks.add(ui.dir.filePath("home/a.txt")); // not a folder
        QCOMPARE(ui.bookmarks.paths(), QStringList{folder});
        QTRY_VERIFY(ui.sidebarRowReady("sub"));

        ui.click(UiHarness::centerOf(ui.sidebarRow("sub")));
        QCOMPARE(ui.folder.path(), folder);

        QObject *menu = ui.window->findChild<QObject *>("contextMenu");
        QTest::mouseClick(ui.window, Qt::RightButton, Qt::NoModifier, UiHarness::centerOf(ui.sidebarRow("sub")));
        QTRY_VERIFY(menu->property("open").toBool());
        QTest::keyClick(ui.window, Qt::Key_Down); // Open
        QTest::keyClick(ui.window, Qt::Key_Down); // Remove from Bookmarks
        QTest::keyClick(ui.window, Qt::Key_Return);
        QTRY_VERIFY(ui.bookmarks.paths().isEmpty());
        QTRY_VERIFY(!ui.sidebarRow("sub"));
        ui.waitOutDoubleClick();
    }

    void sidebarEdgeResizesItWithinLimits()
    {
        QQuickItem *sidebar = ui.window->findChild<QQuickItem *>("sidebar");
        QQuickItem *resizer = ui.window->findChild<QQuickItem *>("sidebarResizer");
        QVERIFY(sidebar && resizer);
        const qreal normal = sidebar->width();
        const auto dragEdgeBy = [&](int dx) {
            const QPoint from = UiHarness::centerOf(resizer);
            ui.drag(from, from + QPoint(dx, 0));
        };

        dragEdgeBy(-60);
        QCOMPARE(sidebar->width(), normal - 60);
        dragEdgeBy(-70); // a little past the smallest full width: stays there
        QCOMPARE(sidebar->width(), 124.0);
        QVERIFY(!sidebar->property("compact").toBool());
        dragEdgeBy(-1000); // further: icons only
        QCOMPARE(sidebar->width(), 48.0);
        QVERIFY(sidebar->property("compact").toBool());
        // The header strip reaches past the sidebar and pushes the content header's start.
        QVERIFY(sidebar->property("headerWidth").toReal() > sidebar->width());
        QQuickItem *header = ui.window->findChild<QQuickItem *>("contentHeader");
        QCOMPARE(header->property("leadingInset").toReal(), sidebar->property("headerWidth").toReal() - 48.0);
        dragEdgeBy(50); // back out
        QCOMPARE(sidebar->width(), 124.0);
        QVERIFY(!sidebar->property("compact").toBool());
        dragEdgeBy(1000);
        QCOMPARE(sidebar->width(), normal + 50);

        ui.settings.setSidebarWidth(0);
        QCOMPARE(sidebar->width(), normal);
        ui.waitOutDoubleClick();
    }

    void foldersDroppedOnTheSidebarBecomeBookmarks()
    {
        const QString folder = ui.dir.filePath("home/sub");
        const QJSValue drop = ui.engine.evaluate(QStringLiteral(
            "({ accepted: true, action: 0, urls: ['%1', '%2'], accept: function(action) { this.action = action } })")
                .arg(QUrl::fromLocalFile(folder).toString() + "/", // folder URLs end in a slash
                     QUrl::fromLocalFile(ui.dir.filePath("home/a.txt")).toString()));
        QVERIFY(!drop.isError());
        QQuickItem *sidebar = ui.window->findChild<QQuickItem *>("sidebar");
        QVERIFY(QMetaObject::invokeMethod(sidebar, "addBookmarks", Q_ARG(QVariant, QVariant::fromValue(drop))));
        QCOMPARE(ui.bookmarks.paths(), QStringList{folder}); // the file is left out
        QCOMPARE(drop.property("action").toInt(), int(Qt::CopyAction));
        QVERIFY(QFile::exists(folder) && QFile::exists(ui.dir.filePath("home/a.txt"))); // nothing moved

        // Only files: refused.
        const QJSValue files = ui.engine.evaluate(QStringLiteral("({ accepted: true, urls: ['%1'], accept: function() {} })")
                                                      .arg(QUrl::fromLocalFile(ui.dir.filePath("home/b.txt")).toString()));
        QVERIFY(QMetaObject::invokeMethod(sidebar, "addBookmarks", Q_ARG(QVariant, QVariant::fromValue(files))));
        QCOMPARE(files.property("accepted").toBool(), false);
        ui.bookmarks.remove(folder);
    }

    void bookmarksAreReorderedByDragging()
    {
        const QStringList folders{ui.dir.filePath("marks/one"), ui.dir.filePath("marks/two"), ui.dir.filePath("marks/three")};
        for (const QString &folder : folders) {
            QVERIFY(QDir().mkpath(folder));
            ui.bookmarks.add(folder);
        }
        QTRY_VERIFY(ui.sidebarRowReady("three"));

        QTRY_VERIFY(ui.sidebarRowReady("one"));
        QTest::qWait(100); // the sidebar gives the list its place on the next frame
        // The first row down past the last.
        ui.drag(UiHarness::centerOf(ui.sidebarRow("one")), UiHarness::centerOf(ui.sidebarRow("three")) + QPoint(0, 10));
        // The order is stored once the row has glided into its place.
        QTRY_COMPARE(ui.bookmarks.paths(), (QStringList{folders.at(1), folders.at(2), folders.at(0)}));
        QCOMPARE(ui.folder.path(), ui.home()); // a drag is not a click on the row
        ui.waitOutDoubleClick();

        QTRY_VERIFY(UiHarness::centerOf(ui.sidebarRow("one")).y() > UiHarness::centerOf(ui.sidebarRow("three")).y());

        // While a row is held the others slide aside and nothing is stored yet.
        QQuickItem *rows = ui.window->findChild<QQuickItem *>("bookmarkRows");
        const QPoint one = UiHarness::centerOf(ui.sidebarRow("one"));
        const QPoint three = UiHarness::centerOf(ui.sidebarRow("three"));
        ui.drag(one, three, false);
        QCOMPARE(rows->property("moving").toInt(), 2);
        QCOMPARE(rows->property("target").toInt(), 1);
        QTRY_VERIFY(UiHarness::centerOf(ui.sidebarRow("three")).y() > three.y() + 20); // made room
        QCOMPARE(ui.bookmarks.paths(), (QStringList{folders.at(1), folders.at(2), folders.at(0)}));
        QTest::mouseRelease(ui.window, Qt::LeftButton, Qt::NoModifier, three);
        QTRY_COMPARE(ui.bookmarks.paths(), (QStringList{folders.at(1), folders.at(0), folders.at(2)}));
        QCOMPARE(rows->property("moving").toInt(), -1);

        for (const QString &folder : folders)
            ui.bookmarks.remove(folder);
        ui.waitOutDoubleClick();
    }

    // An application opens with a double-click or File > Open instead of being
    // entered; "Show Package Contents" enters it. Nothing is launched: the
    // harness only records what would have opened.
    void packagesOpenAndShowTheirContentsOnRequest()
    {
        const QString tool = ui.dir.filePath("home/Tool.app");
        QVERIFY(QDir().mkpath(tool + "/Contents"));
        QVERIFY(UiHarness::touch(tool + "/Contents/Info.plist"));
        ui.folder.refreshNow();
        ui.opened.clear();
        // With the files: sub(0) a.txt(1) b.txt(2) c.txt(3) d.txt(4) Tool.app(5)
        QCOMPARE(ui.folder.rowOf(tool), 5);

        QTest::mouseDClick(ui.window, Qt::LeftButton, Qt::NoModifier, ui.rowPoint(5));
        QTRY_COMPARE(ui.opened, QStringList{tool});
        QCOMPARE(ui.folder.path(), ui.home());
        ui.waitOutDoubleClick();
        QCOMPARE(ui.selection(), QList<int>{5});
        // File > Open (Cmd+O); Return renames, as in Finder. The QML item, not its platform twin.
        QObject *open = nullptr;
        const QList<QObject *> objects = ui.window->findChildren<QObject *>();
        for (QObject *object : objects) {
            if (object->property("text").toString() == "Open" && object->metaObject()->indexOfSignal("triggered()") >= 0)
                open = object;
        }
        QVERIFY(open && open->property("enabled").toBool());
        QVERIFY(QMetaObject::invokeMethod(open, "triggered"));
        QCOMPARE(ui.opened, (QStringList{tool, tool}));
        QCOMPARE(ui.folder.path(), ui.home());

        // A plain folder has no such entry.
        QObject *menu = ui.window->findChild<QObject *>("contextMenu");
        const auto texts = [menu] {
            QStringList result;
            const QVariantList entries = menu->property("entries").toList();
            for (const QVariant &entry : entries)
                result.append(entry.toMap().value("text").toString());
            return result;
        };
        QTest::mouseClick(ui.window, Qt::RightButton, Qt::NoModifier, ui.rowPoint(0));
        QTRY_VERIFY(menu->property("open").toBool());
        QVERIFY(!texts().contains("Show Package Contents"));
        QTest::keyClick(ui.window, Qt::Key_Escape);
        QTRY_VERIFY(ui.view->isEnabled());

        QTest::mouseClick(ui.window, Qt::RightButton, Qt::NoModifier, ui.rowPoint(5));
        QTRY_VERIFY(menu->property("open").toBool());
        QCOMPARE(texts().mid(0, 2), (QStringList{"Open", "Show Package Contents"}));
        QVERIFY(!texts().contains("Paste Into Folder") && !texts().contains("Add to Bookmarks"));
        QTest::keyClick(ui.window, Qt::Key_Down); // Open
        QTest::keyClick(ui.window, Qt::Key_Down); // Show Package Contents
        QTest::keyClick(ui.window, Qt::Key_Return);
        QTRY_COMPARE(ui.folder.path(), tool);
        QCOMPARE(ui.names(), QStringList{"Contents"});
        QCOMPARE(ui.opened.size(), 2);
        QTRY_VERIFY(ui.view->isEnabled());
    }
};

UI_TEST_MAIN(UiNavigationTest)

#include "tst_ui_navigation.moc"
