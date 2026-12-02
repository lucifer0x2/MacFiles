// Selection, menus, dialogs and drops in the list view.
#include "DragImage.h"
#include "UiHarness.h"

#include <QJSValue>
#include <QSignalSpy>
#include <QWheelEvent>

class UiTest : public QObject
{
    Q_OBJECT

    UiHarness ui;

    // The names in the path bar. Delegates are visual children, not QObject children.
    QList<QQuickItem *> pathNames() const
    {
        QList<QQuickItem *> found;
        QQuickItem *row = ui.window->findChild<QQuickItem *>("pathCrumbs")->childItems().constFirst();
        const QList<QQuickItem *> crumbs = row->childItems();
        for (QQuickItem *crumb : crumbs) {
            const QList<QQuickItem *> parts = crumb->childItems();
            for (QQuickItem *part : parts) {
                if (part->objectName() == "pathSegment")
                    found.append(part);
            }
        }
        return found;
    }

    void type(const char *text)
    {
        for (const char *c = text; *c; ++c)
            QTest::keyClick(ui.window, *c);
    }

    static QPoint center(QQuickItem *item)
    {
        return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    }

private slots:
    // Folders sort first: sub(0) a.txt(1) b.txt(2) c.txt(3) d.txt(4)
    void initTestCase() { QVERIFY(ui.start({"sub/inner.txt", "a.txt", "b.txt", "c.txt", "d.txt"})); }

    void init()
    {
        ui.folder.setPath(ui.home());
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "clearSelection"));
        QCOMPARE(ui.folder.rowCount(), 5);
        ui.waitOutDoubleClick();
    }

    void nothingIsSelectedAtStart() { QCOMPARE(ui.selection(), QList<int>{}); }

    void clickCmdClickAndShiftClick()
    {
        ui.click(ui.rowPoint(1));
        QCOMPARE(ui.selection(), QList<int>{1});
        ui.click(ui.rowPoint(3), Qt::ControlModifier); // Cmd on macOS
        QCOMPARE(ui.selection(), (QList<int>{1, 3}));
        ui.click(ui.rowPoint(1), Qt::ControlModifier);
        QCOMPARE(ui.selection(), QList<int>{3});
        ui.click(ui.rowPoint(1));
        ui.click(ui.rowPoint(4), Qt::ShiftModifier);
        QCOMPARE(ui.selection(), (QList<int>{1, 2, 3, 4}));
        ui.click(ui.emptyPoint());
        QCOMPARE(ui.selection(), QList<int>{});
    }

    void openingAFolderLeavesNothingSelected()
    {
        QTest::mouseDClick(ui.window, Qt::LeftButton, Qt::NoModifier, ui.rowPoint(0));
        QTRY_COMPARE(ui.folder.path(), ui.dir.filePath("home/sub"));
        QCOMPARE(ui.folder.rowCount(), 1);
        QCOMPARE(ui.selection(), QList<int>{});
    }

    void rubberBandSelectsTheRowsItCovers()
    {
        QQuickItem *band = ui.window->findChild<QQuickItem *>("rubberBand");
        QVERIFY(band && !band->isVisible());
        ui.drag(ui.emptyPoint(), ui.rowPoint(3), false);
        QVERIFY(band->isVisible());
        QCOMPARE(ui.selection(), (QList<int>{3, 4})); // while dragging
        QTest::mouseRelease(ui.window, Qt::LeftButton, Qt::NoModifier, ui.rowPoint(3));
        QCOMPARE(ui.selection(), (QList<int>{3, 4})); // the release does not clear it
    }

    void arrowKeysMoveAndExtendTheSelection()
    {
        ui.click(ui.rowPoint(1));
        QTest::keyClick(ui.window, Qt::Key_Down);
        QCOMPARE(ui.selection(), QList<int>{2});
        QTest::keyClick(ui.window, Qt::Key_Down, Qt::ShiftModifier);
        QCOMPARE(ui.selection(), (QList<int>{2, 3}));
        QTest::keyClick(ui.window, Qt::Key_Escape);
        QCOMPARE(ui.selection(), QList<int>{});
    }

    // A drop coming from another app is copied into the folder row it lands on.
    void dropFromAnotherAppCopiesIntoTheFolder()
    {
        QVERIFY(QDir(ui.dir.path()).mkpath("outside"));
        QFile file(ui.dir.filePath("outside/dropped.txt"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();

        const QJSValue drop = ui.engine.evaluate(QStringLiteral(
            "({ source: null, formats: ['text/uri-list'], proposedAction: 2, accepted: true, action: 0,"
            "   urls: ['%1'], accept: function(action) { this.action = action } })")
                .arg(QUrl::fromLocalFile(file.fileName()).toString()));
        QVERIFY(!drop.isError());
        QVERIFY(QMetaObject::invokeMethod(ui.view, "handleDrop", Q_ARG(QVariant, QVariant::fromValue(drop)),
                                          Q_ARG(QVariant, ui.dir.filePath("home/sub"))));
        QTRY_VERIFY(QFile::exists(ui.dir.filePath("home/sub/dropped.txt")));
        QVERIFY(QFile::exists(file.fileName())); // copied, not moved
        QCOMPARE(drop.property("action").toInt(), int(Qt::CopyAction));
        QTRY_VERIFY(!ui.operations.isBusy());
    }

    // On a Retina screen the grab has twice the pixels of the item and says
    // so; the drag picture must keep all of them.
    void dragImageKeepsEveryPixelOfTheGrab()
    {
        QImage grab(400, 80, QImage::Format_ARGB32_Premultiplied);
        grab.setDevicePixelRatio(2.0);
        grab.fill(Qt::red);
        const QImage image = makeDragImage(grab);
        QCOMPARE(image.size(), QSize(400, 80));
        // The picture reaches the far corner instead of sitting in one quarter.
        QVERIFY(image.pixelColor(399, 79).alpha() > 0);
        QVERIFY(image.pixelColor(399, 79).alpha() < 255); // translucent
    }

    void rightClickSelectsTheRowAndOpensTheMenu()
    {
        QObject *menu = ui.window->findChild<QObject *>("contextMenu");
        QVERIFY(menu);
        ui.click(ui.rowPoint(1));
        QTest::mouseClick(ui.window, Qt::RightButton, Qt::NoModifier, ui.rowPoint(3));
        QCOMPARE(ui.selection(), QList<int>{3});
        QCOMPARE(menu->property("open").toBool(), true);
        QVERIFY(menu->property("entries").toList().size() >= 8);

        // A press outside closes it without acting on what is underneath.
        QTest::mouseClick(ui.window, Qt::LeftButton, Qt::NoModifier, ui.rowPoint(1));
        QCOMPARE(menu->property("open").toBool(), false);
        QCOMPARE(ui.selection(), QList<int>{3});
        QTRY_VERIFY(ui.view->isEnabled()); // the view is back once the menu has faded out

        // Keyboard: open on the folder row, go down to "Open" and choose it.
        QTest::mouseClick(ui.window, Qt::RightButton, Qt::NoModifier, ui.rowPoint(0));
        QCOMPARE(menu->property("open").toBool(), true);
        QTest::keyClick(ui.window, Qt::Key_Down);
        QTest::keyClick(ui.window, Qt::Key_Return);
        QCOMPARE(menu->property("open").toBool(), false);
        QTRY_COMPARE(ui.folder.path(), ui.dir.filePath("home/sub"));
    }

    void renameDialogStaysOpenWhenClickedInside()
    {
        QQuickItem *dialog = ui.window->findChild<QQuickItem *>("nameDialog");
        QVERIFY(dialog);
        QQuickItem *card = dialog->findChild<QQuickItem *>("dialogCard");
        QVERIFY(card);

        ui.click(ui.rowPoint(1));
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "rename"));
        QCOMPARE(dialog->property("open").toBool(), true);
        QVERIFY(dialog->isVisible()); // at once, so the field can take the keyboard
        QTRY_COMPARE(card->opacity(), 1.0);

        // On the card, next to the title: not a control.
        QTest::mouseClick(ui.window, Qt::LeftButton, Qt::NoModifier, card->mapToScene(QPointF(12, 12)).toPoint());
        QCOMPARE(dialog->property("open").toBool(), true);
        // In the text field.
        QTest::mouseClick(ui.window, Qt::LeftButton, Qt::NoModifier,
                          card->mapToScene(QPointF(card->width() / 2, 78)).toPoint());
        QCOMPARE(dialog->property("open").toBool(), true);
        // On the dimmed area outside the card.
        QTest::mouseClick(ui.window, Qt::LeftButton, Qt::NoModifier, QPoint(ui.window->width() - 20, ui.window->height() - 20));
        QCOMPARE(dialog->property("open").toBool(), false);
        QCOMPARE(ui.selection(), QList<int>{1}); // the click did not reach the view
        QTRY_VERIFY(ui.view->isEnabled());
    }

    // The list must not wait for the file-system watcher after an operation.
    void listUpdatesAsSoonAsAnOperationEnds()
    {
        QVERIFY(ui.operations.createFolder(ui.home(), "fresh").isEmpty());
        QCOMPARE(ui.folder.rowCount(), 6);
        QVERIFY(QDir(ui.home()).rmdir("fresh"));
        ui.folder.refreshNow();
    }

    void selectionFollowsFilesAcrossARefresh()
    {
        ui.click(ui.rowPoint(2)); // b.txt
        QFile file(ui.dir.filePath("home/a0.txt")); // sorts before b.txt
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        QTRY_COMPARE(ui.folder.rowCount(), 6);
        QCOMPARE(ui.selection(), QList<int>{3}); // still b.txt
        QVERIFY(QFile::remove(ui.dir.filePath("home/a0.txt")));
        QTRY_COMPARE(ui.folder.rowCount(), 5);
    }

    // A double click zooms the window from the empty part of the header only.
    void doubleClickOnAHeaderButtonDoesNotZoom()
    {
        QQuickItem *header = ui.window->findChild<QQuickItem *>("contentHeader");
        QQuickItem *toggle = ui.window->findChild<QQuickItem *>("viewToggle");
        QVERIFY(header && toggle);
        QSignalSpy zoom(header, SIGNAL(zoomRequested()));
        const bool grid = ui.settings.isGrid();

        QTest::mouseDClick(ui.window, Qt::LeftButton, Qt::NoModifier,
                           toggle->mapToScene(QPointF(toggle->width() / 2, toggle->height() / 2)).toPoint());
        QCOMPARE(zoom.count(), 0);
        ui.settings.setGrid(grid);
        ui.waitOutDoubleClick();

        // The strip above the buttons.
        QTest::mouseDClick(ui.window, Qt::LeftButton, Qt::NoModifier,
                           header->mapToScene(QPointF(header->width() / 2, 2)).toPoint());
        QCOMPARE(zoom.count(), 1);
    }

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

    void hiddenFilesAreDimmedWhenShown()
    {
        QFile file(ui.dir.filePath("home/.dotfile"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        ui.settings.setShowHidden(true);
        QTRY_COMPARE(ui.folder.rowCount(), 6);
        const auto item = [this](const QString &name) {
            return UiHarness::findVisual(ui.view, [&name](QQuickItem *candidate) {
                return candidate->property("filePath").isValid() && candidate->property("name").toString() == name;
            });
        };
        QTRY_VERIFY(item(".dotfile"));
        QCOMPARE(item(".dotfile")->opacity(), 0.5);
        QCOMPARE(item("a.txt")->opacity(), 1.0);
        ui.settings.setShowHidden(false);
        QVERIFY(QFile::remove(ui.dir.filePath("home/.dotfile")));
        QTRY_COMPARE(ui.folder.rowCount(), 5);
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

    // Emptying asks first; the harness deletes nothing.
    void emptyTrashAsksFirst()
    {
        QVERIFY(QDir().mkpath(ui.trash.path()));
        ui.folder.setPath(ui.trash.path());
        QCOMPARE(pathNames().constFirst()->property("text").toString(), QString("Trash"));
        QObject *menu = ui.window->findChild<QObject *>("contextMenu");
        QObject *dialog = ui.window->findChild<QObject *>("emptyTrashDialog");
        QVERIFY(menu && dialog);
        const auto askToEmpty = [&] {
            QTest::mouseClick(ui.window, Qt::RightButton, Qt::NoModifier, ui.emptyPoint());
            QTRY_VERIFY(menu->property("open").toBool());
            QTest::keyClick(ui.window, Qt::Key_Down); // Empty Trash…
            QTest::keyClick(ui.window, Qt::Key_Return);
            QTRY_VERIFY(dialog->property("open").toBool());
        };

        askToEmpty();
        ui.click(UiHarness::centerOf(ui.window->findChild<QQuickItem *>("emptyTrashCancel")));
        QVERIFY(!dialog->property("open").toBool());
        QCOMPARE(ui.trashEmptied, 0);
        QTRY_VERIFY(ui.view->isEnabled());

        askToEmpty();
        ui.click(UiHarness::centerOf(ui.window->findChild<QQuickItem *>("emptyTrashConfirm")));
        QCOMPARE(ui.trashEmptied, 1);
        QTRY_VERIFY(ui.view->isEnabled());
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

    void propertiesShowTheSelectionOrTheFolder()
    {
        QObject *dialog = ui.window->findChild<QObject *>("propertiesDialog");
        QVERIFY(dialog);
        ui.click(ui.rowPoint(1)); // a.txt
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "showProperties"));
        QVERIFY(dialog->property("open").toBool());
        QCOMPARE(dialog->property("title").toString(), QString("a.txt"));
        // The lines are delegates: visual children only.
        const auto value = [this](const QString &name) {
            QQuickItem *item = UiHarness::findVisual(ui.window->contentItem(), [&name](QQuickItem *candidate) {
                return candidate->objectName() == name && candidate->isVisible();
            });
            return item ? item->property("text").toString() : QString();
        };
        QCOMPARE(value("propertyParentFolder"), ui.home());
        QTest::keyClick(ui.window, Qt::Key_Escape);
        QVERIFY(!dialog->property("open").toBool());
        QTRY_VERIFY(ui.view->isEnabled());

        // Nothing selected: the folder itself, with its content counted.
        ui.click(ui.emptyPoint());
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "showProperties"));
        QCOMPARE(dialog->property("title").toString(), QString("home"));
        QTRY_VERIFY(value("propertyContents").endsWith("items"));
        ui.click(UiHarness::centerOf(ui.window->findChild<QQuickItem *>("propertiesClose")));
        QVERIFY(!dialog->property("open").toBool());
        QTRY_VERIFY(ui.view->isEnabled());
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
};

UI_TEST_MAIN(UiTest)

#include "tst_ui.moc"
