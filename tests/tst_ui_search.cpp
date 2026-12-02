// Search: typing to search, the filters popover, its date field, and the
// view while hits keep arriving from the walker.
#include "UiCase.h"

class UiSearchTest : public QObject, private UiCase
{
    Q_OBJECT

private slots:
    void initTestCase() { startCase(); }
    void init() { initCase(); }
    void cleanup() { cleanupCase(); }

    // The open drop-down of date fields lies over the period chips; choosing
    // in it must not also toggle the chip underneath.
    void dateFieldChoiceDoesNotToggleThePeriodUnderIt()
    {
        QQuickItem *filters = ui.window->findChild<QQuickItem *>("searchFilters");
        QQuickItem *card = ui.window->findChild<QQuickItem *>("searchFiltersCard");
        QQuickItem *button = ui.window->findChild<QQuickItem *>("dateFieldButton");
        QQuickItem *list = ui.window->findChild<QQuickItem *>("dateFieldList");
        QVERIFY(filters && card && button && list);
        QVERIFY(QMetaObject::invokeMethod(filters, "show", Q_ARG(QVariant, filters->width() - 20), Q_ARG(QVariant, 60)));
        QTRY_COMPARE(card->scale(), 1.0); // positions below are taken from the card at rest
        const int period = ui.folder.searchPeriod();

        ui.click(center(button));
        QVERIFY(list->isVisible());
        // A point of another choice that lies over a period chip too.
        QQuickItem *choice = nullptr;
        QPoint point;
        const QList<QQuickItem *> columns = list->childItems();
        for (QQuickItem *column : columns) {
            const QList<QQuickItem *> rows = column->childItems();
            for (QQuickItem *row : rows) {
                if (choice || !row->property("index").isValid()
                    || row->property("index").toInt() == ui.folder.searchDateField())
                    continue;
                for (int value = 1; value <= 5 && !choice; ++value) {
                    QQuickItem *chip = UiHarness::findVisual(card, [value](QQuickItem *item) {
                        return item->objectName() == QStringLiteral("periodFilter%1").arg(value);
                    });
                    const QRectF both = row->mapRectToScene(row->boundingRect())
                                            .intersected(chip->mapRectToScene(chip->boundingRect()));
                    if (both.width() >= 4 && both.height() >= 4) {
                        choice = row;
                        point = both.center().toPoint();
                    }
                }
            }
        }
        QVERIFY2(choice, "no date field choice lies over a period chip");
        const int field = choice->property("index").toInt();
        ui.click(point);
        QCOMPARE(ui.folder.searchDateField(), field);
        QVERIFY(!list->isVisible());
        QCOMPARE(ui.folder.searchPeriod(), period);

        // With the list open, a press on a chip beside it only closes the list.
        ui.click(center(button));
        QVERIFY(list->isVisible());
        QQuickItem *first = UiHarness::findVisual(card, [](QQuickItem *item) { return item->objectName() == "periodFilter1"; });
        QVERIFY(!list->contains(list->mapFromScene(QPointF(center(first)))));
        ui.click(center(first));
        QVERIFY(!list->isVisible());
        QCOMPARE(ui.folder.searchPeriod(), period);
        ui.click(center(first)); // and with the list closed, the chip works
        QCOMPARE(ui.folder.searchPeriod(), 1);
    }

    // Hits that arrive above the rows in sight shift the view's content origin;
    // scrolling must still reach the first and the last row (it once ended on a
    // blank view, past the content).
    void scrollingReachesBothEndsWhileHitsArrive()
    {
        // Deep hits first, then, a moment later, shallow ones: those are more
        // relevant and are inserted above the rows already listed.
        const QString root = ui.dir.filePath(QStringLiteral("arrivals"));
        for (int i = 0; i < 300; ++i) {
            for (const QString &folder : {QStringLiteral("/s/x/y/"), QStringLiteral("/s/")}) {
                QVERIFY(QDir().mkpath(root + folder));
                QFile file(root + folder + QStringLiteral("hit-%1.txt").arg(i, 3, 10, QLatin1Char('0')));
                QVERIFY(file.open(QIODevice::WriteOnly));
            }
        }
        // The shallow hits wait for the gate: after a fixed pause instead, a busy
        // machine read both runs at once, or scrolled only after the second came.
        const QString gate = ui.dir.filePath(QStringLiteral("arrivals.gate"));
        const QString walker = ui.twoStageWalker(QStringLiteral("late-walker.sh"), '"' + root + "\"/s/x/y/hit-*",
                                                 '"' + root + "\"/s/hit-*", gate);
        QVERIFY(!walker.isEmpty());
        ui.folder.setSearchProgram(walker);
        ui.folder.setPath(root);
        ui.settings.setGrid(true);
        ui.folder.setFilter(QStringLiteral("hit"));

        QObject *flick = ui.view->property("flick").value<QObject *>();
        const auto rowsInSight = [&] {
            QList<int> rows;
            const qreal top = flick->property("contentY").toReal();
            const qreal bottom = top + flick->property("height").toReal();
            std::function<void(QQuickItem *)> collect = [&](QQuickItem *item) {
                if (item->property("filePath").isValid() && item->isVisible() && item->y() + item->height() > top
                    && item->y() < bottom)
                    rows.append(item->property("index").toInt());
                const QList<QQuickItem *> children = item->childItems();
                for (QQuickItem *child : children)
                    collect(child);
            };
            collect(ui.view);
            std::sort(rows.begin(), rows.end());
            return rows;
        };
        const auto scroll = [&](qreal pixels) {
            return QMetaObject::invokeMethod(ui.view, "scrollBy", Q_ARG(QVariant, pixels));
        };
        const auto lastInSight = [&] { const QList<int> rows = rowsInSight(); return rows.isEmpty() ? -1 : rows.last(); };
        const auto firstInSight = [&] { const QList<int> rows = rowsInSight(); return rows.isEmpty() ? -1 : rows.first(); };
        QTRY_COMPARE_WITH_TIMEOUT(ui.folder.rowCount(), 300, 10000); // the deep hits
        // At the end of the deep hits while the others arrive. The grid lays
        // new rows out when it next polishes; until then the content ends early.
        QTRY_VERIFY(scroll(1e9) && lastInSight() == 299);
        QVERIFY(UiHarness::touch(gate));
        QTRY_COMPARE_WITH_TIMEOUT(ui.folder.rowCount(), 600, 10000);
        QTRY_VERIFY(!ui.folder.property("searching").toBool());

        // The rubber band finds rows by position: row r lies r / columns lines
        // below the origin, wherever the origin has moved. Items inserted last
        // take their place on the next polish, so wait for it rather than check
        // at once. Names the first item in sight that is off its line.
        const auto misplaced = [&] {
            const int columns = ui.view->property("columns").toInt();
            const qreal pitch = ui.view->property("pitchY").toReal();
            const qreal origin = flick->property("originY").toReal();
            const qreal top = flick->property("contentY").toReal();
            const qreal bottom = top + flick->property("height").toReal();
            QString found;
            std::function<void(QQuickItem *)> check = [&](QQuickItem *item) {
                if (item->property("filePath").isValid() && item->isVisible() && item->y() + item->height() > top
                    && item->y() < bottom && found.isEmpty()) {
                    const int row = item->property("index").toInt();
                    const qreal expected = origin + (row / columns) * pitch;
                    if (qAbs(item->y() - expected) > 0.01)
                        found = QStringLiteral("row %1 at y %2, not %3").arg(row).arg(item->y()).arg(expected);
                }
                const QList<QQuickItem *> children = item->childItems();
                for (QQuickItem *child : children)
                    check(child);
            };
            check(ui.view);
            return found;
        };
        QTRY_VERIFY2(!rowsInSight().isEmpty() && misplaced().isEmpty(), qPrintable(misplaced()));

        QVERIFY(scroll(1e9));
        QTRY_COMPARE(lastInSight(), 599);
        QVERIFY2(misplaced().isEmpty(), qPrintable(misplaced()));
        QVERIFY(scroll(-1e9));
        QTRY_COMPARE(firstInSight(), 0);
        QVERIFY2(misplaced().isEmpty(), qPrintable(misplaced()));
    }

    // Hits inserted above the selected one move its row, not the selection:
    // the same file stays selected and is the one highlighted.
    void selectionStaysOnItsFileWhileHitsArrive()
    {
        const QString root = ui.dir.filePath(QStringLiteral("shifting"));
        for (int i = 0; i < 10; ++i) {
            for (const QString &folder : {QStringLiteral("/s/x/y/"), QStringLiteral("/s/")}) {
                QVERIFY(QDir().mkpath(root + folder));
                QFile file(root + folder + QStringLiteral("hit-%1.txt").arg(i));
                QVERIFY(file.open(QIODevice::WriteOnly));
            }
        }
        // Deep hits first; the shallow ones, more relevant, once the gate is open.
        const QString gate = ui.dir.filePath(QStringLiteral("shifting.gate"));
        const QString walker = ui.twoStageWalker(QStringLiteral("slow-walker.sh"), '"' + root + "\"/s/x/y/hit-*",
                                                 '"' + root + "\"/s/hit-*", gate);
        QVERIFY(!walker.isEmpty());
        ui.folder.setSearchProgram(walker);
        ui.folder.setPath(root);
        ui.folder.setFilter(QStringLiteral("hit"));

        QTRY_COMPARE_WITH_TIMEOUT(ui.folder.rowCount(), 10, 5000);
        // The list lays its new rows out on the next frame.
        QTRY_VERIFY(UiHarness::findVisual(ui.view, [](QQuickItem *item) {
            return item->property("filePath").isValid() && item->isVisible() && item->property("index").toInt() == 2;
        }));
        ui.click(ui.rowPoint(2));
        const QStringList chosen = ui.selectedPaths();
        QCOMPARE(chosen.size(), 1);
        QVERIFY(chosen.constFirst().contains(QStringLiteral("/s/x/y/")));
        QVERIFY(UiHarness::touch(gate));
        QTRY_COMPARE_WITH_TIMEOUT(ui.folder.rowCount(), 20, 10000);
        QCOMPARE(ui.selectedPaths(), chosen);
        QCOMPARE(ui.selection(), QList<int>{12});

        // Among the items in sight, the chosen file's is the one highlighted.
        const auto highlighted = [&] {
            QStringList paths;
            std::function<void(QQuickItem *)> collect = [&](QQuickItem *item) {
                if (item->property("filePath").isValid() && item->isVisible() && item->property("selected").toBool())
                    paths.append(item->property("filePath").toString());
                const QList<QQuickItem *> children = item->childItems();
                for (QQuickItem *child : children)
                    collect(child);
            };
            collect(ui.view);
            return paths;
        };
        QTRY_COMPARE(highlighted(), chosen);
    }

    void searchListsHitsBelowTheFolderAndFilters()
    {
        ui.folder.setSearchProgram(QStringLiteral(FD_PROGRAM));
        const auto searchDone = [this] { return !ui.folder.property("searching").toBool(); };
        ui.window->setProperty("searchActive", true);
        type("inner");
        QCOMPARE(ui.folder.filter(), QStringLiteral("inner"));
        QVERIFY(QTest::qWaitFor(searchDone, 10000));
        QCOMPARE(ui.names(), QStringList{QStringLiteral("inner.txt")});
        // The hit names its folder under its name.
        QQuickItem *location = nullptr;
        QTRY_VERIFY((location = UiHarness::findVisual(ui.view, [](QQuickItem *item) {
                         return item->objectName() == "locationText" && item->isVisible();
                     })));
        QCOMPARE(location->property("text").toString(), QStringLiteral("sub/"));

        // Filters apply at once and color their button.
        QQuickItem *filterButton = ui.window->findChild<QQuickItem *>("searchFiltersButton");
        QQuickItem *filters = ui.window->findChild<QQuickItem *>("searchFilters");
        const QColor plain = filterButton->property("foreground").value<QColor>();
        ui.click(center(filterButton));
        QVERIFY(filters->property("open").toBool());
        QVERIFY(ui.window->property("overlayUp").toBool());
        const auto named = [this](const char *name) {
            return UiHarness::findVisual(ui.window->contentItem(),
                                         [name](QQuickItem *item) { return item->objectName() == QLatin1String(name); });
        };
        QQuickItem *textType = named("typeFilter64");
        QQuickItem *today = named("periodFilter1");
        QVERIFY(textType && today);
        ui.click(center(textType));
        QCOMPARE(ui.folder.searchTypes(), 64);
        QVERIFY(textType->property("active").toBool());
        ui.click(center(today));
        QCOMPARE(ui.folder.searchPeriod(), 1);
        ui.click(center(today)); // the chosen period turns off again
        QCOMPARE(ui.folder.searchPeriod(), 0);
        QVERIFY(QTest::qWaitFor(searchDone, 10000));
        QCOMPARE(ui.names(), QStringList{QStringLiteral("inner.txt")});
        QTest::keyClick(ui.window, Qt::Key_Escape);
        QVERIFY(!filters->property("open").toBool());
        QTRY_VERIFY(!filters->isVisible());
        QVERIFY(filterButton->property("foreground").value<QColor>() != plain);

        // Nothing found: upstream's status page.
        type("zzz");
        QVERIFY(QTest::qWaitFor(searchDone, 10000));
        QCOMPARE(ui.folder.rowCount(), 0);
        QQuickItem *empty = ui.window->findChild<QQuickItem *>("emptyStateText");
        QTRY_VERIFY(empty->isVisible());
        QCOMPARE(empty->property("text").toString(), QStringLiteral("No Results Found"));

        // Escape ends the search with its filters.
        QTest::keyClick(ui.window, Qt::Key_Escape);
        QVERIFY(!ui.window->property("searchActive").toBool());
        QVERIFY(!ui.folder.isSearchActive());
        QCOMPARE(ui.folder.searchTypes(), 0);
        QCOMPARE(ui.folder.rowCount(), 5);
    }
};

UI_TEST_MAIN(UiSearchTest)

#include "tst_ui_search.moc"
