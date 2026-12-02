// Selection, keyboard, drops and the list view itself: clicks, the rubber
// band, arrow keys, drops from other apps and the list following the disk.
#include "DragImage.h"
#include "UiCase.h"

#include <QJSValue>
#include <QSignalSpy>

class UiTest : public QObject, private UiCase
{
    Q_OBJECT

private slots:
    void initTestCase() { startCase(); }
    void init() { initCase(); }
    void cleanup() { cleanupCase(); }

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

    // The band keeps its start on the content: scrolled during the drag, it
    // still holds the rows it began on and reaches the rows scrolled into reach.
    void rubberBandKeepsItsStartWhileTheViewScrolls()
    {
        const QString folder = ui.dir.filePath(QStringLiteral("band"));
        QVERIFY(QDir().mkpath(folder));
        for (int i = 0; i < 60; ++i) {
            QFile file(folder + QStringLiteral("/f-%1.txt").arg(i, 2, 10, QLatin1Char('0')));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        ui.folder.setPath(folder);
        QCOMPARE(ui.folder.rowCount(), 60);
        QQuickItem *band = ui.window->findChild<QQuickItem *>("rubberBand");
        // The margin right of the rows is empty space.
        const QPoint start = ui.rowPoint(3) + QPoint(int(ui.view->width()) - 3 - 200, 0);
        const QPoint end = ui.rowPoint(5);
        QTest::mousePress(ui.window, Qt::LeftButton, Qt::NoModifier, start);
        for (int step = 1; step <= 10; ++step)
            QTest::mouseMove(ui.window, start + (end - start) * step / 10, 10);
        QCOMPARE(ui.selection(), (QList<int>{3, 4, 5}));

        const int pitch = UiHarness::kRowPitch;
        QVERIFY(QMetaObject::invokeMethod(ui.view, "scrollBy", Q_ARG(QVariant, 2 * pitch)));
        QCOMPARE(ui.selection(), (QList<int>{3, 4, 5, 6, 7}));
        QTest::mouseMove(ui.window, end + QPoint(10, 0), 10);
        QCOMPARE(ui.selection(), (QList<int>{3, 4, 5, 6, 7}));
        QVERIFY(band->isVisible());
        QVERIFY(qAbs(band->mapToScene(QPointF(0, 0)).y() - (start.y() - 2 * pitch)) <= 1); // drawn from row 3
        QTest::mouseRelease(ui.window, Qt::LeftButton, Qt::NoModifier, end + QPoint(10, 0));

        ui.folder.setPath(ui.home());
        QDir(folder).removeRecursively();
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
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "dropInto", Q_ARG(QVariant, QVariant::fromValue(drop)),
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
};

UI_TEST_MAIN(UiTest)

#include "tst_ui.moc"
