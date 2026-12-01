// Selection, menus, dialogs and drops in the list view.
#include "DragImage.h"
#include "UiHarness.h"

#include <QJSValue>

class UiTest : public QObject
{
    Q_OBJECT

    UiHarness ui;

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
};

UI_TEST_MAIN(UiTest)

#include "tst_ui.moc"
