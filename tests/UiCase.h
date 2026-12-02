// The fixture shared by the tst_ui* cases: one window on a small home folder,
// put back after every test, and the helpers several of the cases use.
#pragma once

#include "UiHarness.h"

class UiCase
{
protected:
    UiHarness ui;
    int m_dateField = 0; // the search date field at start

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

    // The bodies of initTestCase(), init() and cleanup(); each test class calls
    // them from its own slots. A failed check returns from the body and fails
    // the test as it would in the slot.

    // Folders sort first: sub(0) a.txt(1) b.txt(2) c.txt(3) d.txt(4)
    void startCase()
    {
        QVERIFY(ui.start({"sub/inner.txt", "a.txt", "b.txt", "c.txt", "d.txt"}));
        m_dateField = ui.folder.searchDateField();
    }

    void initCase()
    {
        ui.folder.setPath(ui.home());
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "clearSelection"));
        QCOMPARE(ui.folder.rowCount(), 5);
        ui.waitOutDoubleClick();
    }

    // Puts back everything a test may change, also after a failure: a failed
    // check returns from the test at once and skips whatever followed it.
    void cleanupCase()
    {
        for (const char *name : {"nameDialog", "conflictDialog", "emptyTrashDialog", "propertiesDialog", "searchFilters", "fullDiskAccessDialog",
                                 "contextMenu"}) {
            if (QObject *overlay = ui.window->findChild<QObject *>(name))
                overlay->setProperty("open", false);
        }
        if (QWindow *settings = ui.window->findChild<QWindow *>("settingsWindow"))
            settings->hide();
        ui.icons.select(QString());
        ui.themeImport.dismiss();
        // The keyboard goes to the focus window only. A window shown and hidden
        // by a test may still have its activation queued: let it come first.
        QCoreApplication::processEvents();
        if (QGuiApplication::focusWindow() != ui.window) {
            ui.window->requestActivate();
            QTRY_COMPARE(QGuiApplication::focusWindow(), ui.window);
        }
        ui.window->setProperty("searchActive", false);
        ui.folder.clearSearch();
        ui.folder.setSearchProgram(QString()); // the harness starts without one
        ui.folder.setSearchDateField(m_dateField);
        ui.settings.setGrid(false);
        ui.settings.resetZoom();
        ui.settings.setSort(0, false);
        ui.settings.setShowHidden(false);
        ui.settings.setSidebarWidth(0);
        ui.fullDiskAccess = true;
        ui.access.check();
        ui.access.setGuideAtStart(true);
        const QStringList bookmarks = ui.bookmarks.paths();
        for (const QString &path : bookmarks)
            ui.bookmarks.remove(path);
        ui.volumes.clear();
        ui.devices.refresh();
        ui.clipboard.clear();
        QTRY_VERIFY(!ui.operations.isBusy());
        const QStringList files{"a.txt", "b.txt", "c.txt", "d.txt"};
        UiHarness::removeAllBut(ui.home(), QStringList(files) << "sub");
        UiHarness::removeAllBut(ui.dir.filePath("home/sub"), {"inner.txt"});
        for (const QString &file : files) {
            if (!QFile::exists(ui.dir.filePath("home/" + file)))
                QVERIFY(UiHarness::touch(ui.dir.filePath("home/" + file)));
        }
        ui.folder.setPath(ui.home());
        ui.folder.refreshNow();
        QTRY_VERIFY(ui.view->isEnabled()); // every overlay has faded out
    }
};
