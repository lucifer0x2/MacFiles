// The two views of a folder: grid and list, zoom, column sorting, thumbnails.
#include "ThumbnailProvider.h"
#include "UiHarness.h"

#include <QImage>

class ViewsTest : public QObject
{
    Q_OBJECT

    UiHarness ui;
    QQuickItem *m_grid = nullptr;

    // Center of a grid cell, in window coordinates.
    QPoint cellPoint(int index) const
    {
        const int columns = m_grid->property("columns").toInt();
        const qreal width = m_grid->property("cellWidth").toReal();
        const qreal height = m_grid->property("cellHeight").toReal();
        return m_grid->mapToScene(QPointF((index % columns + 0.5) * width, (index / columns + 0.5) * height)).toPoint();
    }

    // Delegates are visual children of the view, not QObject children.
    static QQuickItem *findItem(QQuickItem *item, const std::function<bool(QQuickItem *)> &matches)
    {
        if (matches(item))
            return item;
        const QList<QQuickItem *> children = item->childItems();
        for (QQuickItem *child : children) {
            if (QQuickItem *found = findItem(child, matches))
                return found;
        }
        return nullptr;
    }

    // Every row has its item, at its place for the current zoom and columns.
    // A view lays its items out again on its next polish, not at once.
    bool laidOut() const
    {
        const int columns = ui.view->property("columns").toInt();
        const qreal pitchX = ui.view->property("pitchX").toReal();
        const qreal pitchY = ui.view->property("pitchY").toReal();
        int placed = 0;
        bool misplaced = false;
        std::function<void(QQuickItem *)> check = [&](QQuickItem *item) {
            if (item->property("filePath").isValid() && item->isVisible()) {
                const int row = item->property("index").toInt();
                if (qAbs(item->x() - (row % columns) * pitchX) < 0.01 && qAbs(item->y() - (row / columns) * pitchY) < 0.01)
                    ++placed;
                else
                    misplaced = true;
            }
            const QList<QQuickItem *> children = item->childItems();
            for (QQuickItem *child : children)
                check(child);
        };
        check(ui.view);
        return !misplaced && placed == ui.folder.rowCount();
    }

    void write(const QString &name, int bytes)
    {
        QFile file(ui.dir.filePath("home/" + name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QByteArray(bytes, 'x'));
    }

private slots:
    void initTestCase()
    {
        // By name: sub(0) a.txt(1) b.txt(2) c.txt(3) d.txt(4) odd #1 100%.png(5)
        QVERIFY(ui.start({"sub/", "a.txt", "b.txt", "c.txt", "d.txt"}));
        write("a.txt", 10);
        write("b.txt", 40);
        write("c.txt", 30);
        write("d.txt", 20);
        QImage picture(400, 200, QImage::Format_RGB32);
        picture.fill(Qt::darkCyan);
        QVERIFY(picture.save(ui.dir.filePath("home/odd #1 100%.png")));
        ui.folder.refreshNow();
        m_grid = ui.window->findChild<QQuickItem *>("fileGrid");
        QVERIFY(m_grid);
    }

    void init()
    {
        ui.settings.setGrid(true);
        ui.settings.resetZoom();
        ui.settings.setGrid(false);
        ui.settings.resetZoom();
        ui.settings.setSort(0, false);
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "clearSelection"));
        QCOMPARE(ui.folder.rowCount(), 6);
        ui.waitOutDoubleClick();
    }

    // Puts back what a test may change, also after a failure: a failed check
    // returns from the test at once and skips whatever followed it.
    void cleanup()
    {
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "clearSelection"));
        ui.settings.setShowHidden(false);
        ui.settings.setGrid(false);
        UiHarness::removeAllBut(ui.home(), {"sub", "a.txt", "b.txt", "c.txt", "d.txt", "odd #1 100%.png"});
        ui.folder.setPath(ui.home());
        ui.folder.refreshNow();
    }

    void columnTitleSortsAndReverses()
    {
        QQuickItem *title = ui.window->findChild<QQuickItem *>("sortBySize");
        QVERIFY(title);
        const QPoint center = title->mapToScene(QPointF(title->width() / 2, title->height() / 2)).toPoint();
        ui.click(center);
        QCOMPARE(ui.names().mid(1, 4), (QStringList{"a.txt", "d.txt", "c.txt", "b.txt"}));
        ui.click(center);
        QCOMPARE(ui.names().mid(2), (QStringList{"b.txt", "c.txt", "d.txt", "a.txt"})); // after the picture, the largest
        QCOMPARE(ui.selection(), QList<int>{}); // a title is not empty space of the view
    }

    void selectionSurvivesASortChange()
    {
        ui.click(ui.rowPoint(2)); // b.txt
        ui.settings.setSort(0, true);
        QCOMPARE(ui.names().at(ui.selection().value(0)), QString("b.txt"));
    }

    void zoomChangesTheRowHeight()
    {
        QVERIFY(ui.settings.canZoomIn());
        ui.settings.zoomIn(); // 64-point icons: rows of 72 plus spacing
        QVERIFY(!ui.settings.canZoomIn());
        QTRY_VERIFY(laidOut()); // at the new row height
        const QPointF third(200, UiHarness::kListHeader + UiHarness::kViewMargin + 2 * 74 + 36);
        ui.click(ui.view->mapToScene(third).toPoint());
        QCOMPARE(ui.selection(), QList<int>{2});
    }

    void gridSelectsByClickKeysAndRubberBand()
    {
        ui.settings.setGrid(true);
        ui.settings.zoomIn(); // large icons: the six items take more than one line
        QTRY_VERIFY(m_grid->isVisible());
        QTRY_VERIFY(laidOut()); // in the columns of the larger cells
        const int columns = m_grid->property("columns").toInt();
        QVERIFY(columns >= 2 && columns < 6);

        ui.click(cellPoint(1));
        QCOMPARE(ui.selection(), QList<int>{1});
        QTest::keyClick(ui.window, Qt::Key_Right);
        QCOMPARE(ui.selection(), QList<int>{2});
        QTest::keyClick(ui.window, Qt::Key_Left, Qt::ShiftModifier);
        QCOMPARE(ui.selection(), (QList<int>{1, 2}));
        QTest::keyClick(ui.window, Qt::Key_Escape);

        ui.click(cellPoint(0));
        QTest::keyClick(ui.window, Qt::Key_Down);
        QCOMPARE(ui.selection(), QList<int>{columns});

        // From the empty space under the items up into the first line.
        ui.drag(ui.emptyPoint(), cellPoint(1));
        QVERIFY(ui.selection().contains(1));
        QVERIFY(ui.selection().contains(columns + 1) || columns + 1 >= 6);
        QVERIFY(!ui.selection().contains(0));
    }

    void gridZoomChangesTheCellSize()
    {
        ui.settings.setGrid(true);
        const qreal before = m_grid->property("cellHeight").toReal();
        ui.settings.zoomOut();
        QVERIFY(m_grid->property("cellHeight").toReal() < before);
        QCOMPARE(ui.settings.iconSize(), 64);
        ui.settings.resetZoom();
        ui.settings.setGrid(false);
        QCOMPARE(ui.settings.iconSize(), 32); // the list keeps its own level
    }

    // The tile behind a cell is square, and a name takes one line: a long one
    // loses its middle, not its extension.
    void gridCellsAreSquareWithOneLineOfName()
    {
        ui.settings.setGrid(true);
        ui.settings.zoomOut();
        ui.settings.zoomOut();
        QQuickItem *name = nullptr;
        const auto longName = [&] { return name = findItem(ui.view, [](QQuickItem *item) {
            return item->objectName() == "cellName" && item->property("text").toString().endsWith(".png"); }); };
        QTRY_VERIFY(longName());
        QCOMPARE(name->property("lineCount").toInt(), 1);
        QVERIFY(name->property("truncated").toBool());
        QCOMPARE(name->property("elide").toInt(), 2); // Text.ElideMiddle

        QQuickItem *tile = findItem(name->parentItem(), [](QQuickItem *item) { return item->objectName() == "cellTile"; });
        QVERIFY(tile);
        QCOMPARE(tile->width(), tile->height());
        // The name stays inside the tile.
        QVERIFY(name->y() + name->height() <= tile->y() + tile->height());
        QVERIFY(name->x() >= tile->x() && name->x() + name->width() <= tile->x() + tile->width());
    }

    // The header shows its bottom line only while the view is scrolled.
    void headerLineShowsWhileScrolled()
    {
        QQuickItem *line = ui.window->findChild<QQuickItem *>("headerLine");
        QVERIFY(line && !line->isVisible());
        ui.settings.setGrid(true);
        ui.settings.zoomIn();
        ui.settings.zoomIn(); // the six items no longer fit the window
        // The grid lays its larger cells out first; scrolling has no room before that.
        QTRY_VERIFY(QMetaObject::invokeMethod(ui.view, "scrollBy", Q_ARG(QVariant, 80)) && line->isVisible());
        QVERIFY(QMetaObject::invokeMethod(ui.view, "scrollBy", Q_ARG(QVariant, -10000))); // back to the top
        QTRY_VERIFY(!line->isVisible());
    }

    // The View menu of the system menu bar.
    void menuBarItemsDriveTheView()
    {
        const auto choose = [this](const QString &text) {
            const QList<QObject *> objects = ui.window->findChildren<QObject *>();
            for (QObject *object : objects) {
                if (object->property("text").toString() == text && QByteArray(object->metaObject()->className()).contains("MenuItem"))
                    return QMetaObject::invokeMethod(object, "triggered");
            }
            return false;
        };
        QVERIFY(choose("as Grid"));
        QVERIFY(ui.settings.isGrid());
        QVERIFY(choose("Zoom In"));
        QCOMPARE(ui.settings.iconSize(), 168);
        QVERIFY(choose("Reset Zoom"));
        QCOMPARE(ui.settings.iconSize(), 96);
        QVERIFY(choose("as List"));
        QVERIFY(!ui.settings.isGrid());
        QVERIFY(choose("Show Hidden Files"));
        QVERIFY(ui.settings.showHidden());
        QVERIFY(choose("Show Hidden Files"));
        QVERIFY(!ui.settings.showHidden());
        QVERIFY(choose("Size"));
        QCOMPARE(ui.folder.sortKey(), 1);
        QVERIFY(ui.folder.sortDescending());
    }

    // Both views reuse the items scrolled away; a reused item must show its new
    // row, with that row's selection, never what it showed before.
    void reusedItemsShowTheirNewRow()
    {
        const QString many = ui.dir.filePath("home/many");
        QVERIFY(QDir().mkpath(many));
        for (int i = 0; i < 400; ++i) {
            QFile file(many + QStringLiteral("/f-%1.txt").arg(i, 3, 10, QLatin1Char('0')));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        ui.folder.setPath(many);
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "setSelection", Q_ARG(QVariant, QVariantList{250})));
        for (const bool grid : {false, true}) {
            ui.settings.setGrid(grid);
            QVERIFY(QMetaObject::invokeMethod(ui.view, "scrollBy", Q_ARG(QVariant, -100000)));
            int checked = 0;
            for (int step = 0; step < 40; ++step) {
                QVERIFY(QMetaObject::invokeMethod(ui.view, "scrollBy", Q_ARG(QVariant, 700)));
                QCoreApplication::processEvents();
                QList<QQuickItem *> shown;
                std::function<void(QQuickItem *)> collect = [&](QQuickItem *item) {
                    if (item->property("filePath").isValid() && item->isVisible())
                        shown.append(item);
                    const QList<QQuickItem *> children = item->childItems();
                    for (QQuickItem *child : children)
                        collect(child);
                };
                collect(ui.view);
                for (QQuickItem *item : std::as_const(shown)) {
                    const int row = item->property("index").toInt();
                    QCOMPARE(item->property("name").toString(),
                             ui.folder.data(ui.folder.index(row), core::FolderModel::NameRole).toString());
                    QCOMPARE(item->property("selected").toBool(), row == 250);
                    ++checked;
                }
            }
            QVERIFY(checked > 100);
        }
    }

    // A refresh rebuilds the view; it keeps its scroll position, or the nearest
    // one when the folder shrank. The view takes the reset after FileView does:
    // laying it out from there made items for rows the model no longer had
    // ("image://icon/undefined", "DelegateModel::cancel: index out range").
    void refreshKeepsTheScrollPosition()
    {
        QTest::failOnWarning(QRegularExpression(QStringLiteral("undefined|out range")));
        const QString many = ui.dir.filePath("home/many");
        QVERIFY(QDir().mkpath(many));
        QObject *flick = nullptr;
        const auto offset = [&] { return flick->property("contentY").toReal() - flick->property("originY").toReal(); };
        for (const bool grid : {false, true}) {
            for (int i = 0; i < 400; ++i)
                QVERIFY(UiHarness::touch(many + QStringLiteral("/f-%1.txt").arg(i, 3, 10, QLatin1Char('0'))));
            ui.folder.setPath(many);
            ui.settings.setGrid(grid);
            flick = ui.view->property("flick").value<QObject *>();
            QTRY_VERIFY(flick->property("contentHeight").toReal() > 4000);
            QVERIFY(QMetaObject::invokeMethod(ui.view, "scrollBy", Q_ARG(QVariant, 3000)));
            QCOMPARE(offset(), 3000.0);

            ui.folder.refreshNow(); // the same rows
            QCOMPARE(offset(), 3000.0);
            QVERIFY(!ui.view->property("restorePending").toBool());

            for (int i = 20; i < 400; ++i)
                QVERIFY(QFile::remove(many + QStringLiteral("/f-%1.txt").arg(i, 3, 10, QLatin1Char('0'))));
            ui.folder.refreshNow(); // far fewer: as far down as there is content
            QCOMPARE(ui.folder.rowCount(), 20);
            const qreal end = qMax(0.0, flick->property("contentHeight").toReal() - flick->property("height").toReal());
            QCOMPARE(offset(), end);
            // Every item shows its own row.
            QTRY_VERIFY(laidOut());
            std::function<void(QQuickItem *)> check = [&](QQuickItem *item) {
                if (item->property("filePath").isValid() && item->isVisible()) {
                    const int row = item->property("index").toInt();
                    QCOMPARE(item->property("name").toString(),
                             ui.folder.data(ui.folder.index(row), core::FolderModel::NameRole).toString());
                }
                const QList<QQuickItem *> children = item->childItems();
                for (QQuickItem *child : children)
                    check(child);
            };
            check(ui.view);
            ui.folder.setPath(ui.home());
        }
    }

    // The picture's name holds characters that mean something in a URL.
    void imageFilesShowAThumbnail()
    {
        const auto loaded = [&] { return findItem(ui.view, [](QQuickItem *item) {
            return item->property("source").toString().startsWith("image://thumbnail/")
                && item->property("status").toInt() == 1; }); }; // Image.Ready
        QTRY_VERIFY(loaded());
        // Decoded at the size it is shown, not at the file's 400 x 200.
        QVERIFY(loaded()->property("implicitWidth").toReal() <= 64);
    }

    // An application shows the icon the platform gives it, in both views.
    void packagesShowTheirOwnIcon()
    {
        const QString tool = ui.dir.filePath("home/Tool.app");
        QVERIFY(QDir().mkpath(tool + "/Contents"));
        ui.folder.refreshNow();
        const auto loaded = [&] { return findItem(ui.view, [](QQuickItem *item) {
            const QString source = item->property("source").toString();
            return source.startsWith("image://thumbnail/") && source.endsWith("Tool.app")
                && item->property("status").toInt() == 1; }); }; // Image.Ready
        QTRY_VERIFY(loaded());
        ui.settings.setGrid(true);
        QTRY_VERIFY(loaded());
        QVERIFY(loaded()->property("implicitWidth").toReal() > 0);

        ThumbnailProvider provider;
        QSize size;
        const QImage icon = provider.requestImage("1/" + tool, &size, QSize(48, 48));
        QCOMPARE(icon.size(), QSize(48, 48));
        QCOMPARE(size, QSize(48, 48));
        QVERIFY(icon.pixelColor(24, 24).alpha() > 0); // drawn, not blank
    }
};

UI_TEST_MAIN(ViewsTest)
#include "tst_views.moc"
