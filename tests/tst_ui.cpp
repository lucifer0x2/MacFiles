// Drives the real QML UI on the offscreen platform: no window appears and the
// user's files, Trash and clipboard are not touched.
#include "AppController.h"
#include "DragImage.h"
#include "FileClipboard.h"
#include "QmlRegistration.h"
#include "core/FileOperations.h"
#include "core/FolderModel.h"
#include "theme/ThemeManager.h"

#include <QApplication>
#include <QJSValue>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTest>

class UiTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    theme::ThemeManager *m_themes = nullptr;
    core::FolderModel m_folder;
    core::FileOperations m_operations;
    FileClipboard m_clipboard;
    AppController m_controller;
    QQmlApplicationEngine *m_engine = nullptr;
    QQuickWindow *m_window = nullptr;
    QQuickItem *m_list = nullptr;
    QObject *m_actions = nullptr;

    static constexpr int kRowPitch = 42;
    static constexpr int kListMargin = 6;

    // Center of a row, or a point in the empty space below the rows, in window coordinates.
    QPoint rowPoint(int row) const
    {
        return m_list->mapToScene(QPointF(200, kListMargin + row * kRowPitch + 20)).toPoint();
    }
    QPoint emptyPoint() const { return m_list->mapToScene(QPointF(300, m_list->height() - 30)).toPoint(); }

    QList<int> selection() const
    {
        QList<int> rows;
        const QVariantList values = m_actions->property("selectedRows").toList();
        for (const QVariant &value : values)
            rows.append(value.toInt());
        return rows;
    }

    void click(const QPoint &point, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
    {
        QTest::mouseClick(m_window, Qt::LeftButton, modifiers, point);
        // Let a pending double-click interval pass so the next click is a new one.
        QTest::qWait(QApplication::styleHints()->mouseDoubleClickInterval() + 20);
    }

    void drag(const QPoint &from, const QPoint &to, bool release = true)
    {
        QTest::mousePress(m_window, Qt::LeftButton, Qt::NoModifier, from);
        for (int step = 1; step <= 10; ++step)
            QTest::mouseMove(m_window, from + (to - from) * step / 10, 10);
        if (release)
            QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, to);
    }

private slots:
    void initTestCase()
    {
        // Folders sort first: sub(0) a.txt(1) b.txt(2) c.txt(3) d.txt(4)
        QVERIFY(QDir(m_dir.path()).mkpath("home/sub"));
        for (const char *name : {"home/a.txt", "home/b.txt", "home/c.txt", "home/d.txt", "home/sub/inner.txt"}) {
            QFile file(m_dir.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        m_operations.setTrashFunction([](const QString &, QString *) { return false; });
        m_themes = new theme::ThemeManager(m_dir.filePath("themes"), nullptr, this);
        registerQmlBackend({m_themes, &m_folder, &m_operations, &m_clipboard, &m_controller});

        // One engine for the whole run: singleton instances belong to a single engine.
        m_folder.setPath(m_dir.filePath("home"));
        m_engine = new QQmlApplicationEngine(this);
        m_engine->loadFromModule("Nautilus", "Main");
        QVERIFY(!m_engine->rootObjects().isEmpty());
        m_window = qobject_cast<QQuickWindow *>(m_engine->rootObjects().constFirst());
        QVERIFY(m_window);
        QVERIFY(QTest::qWaitForWindowExposed(m_window));
        m_list = m_window->findChild<QQuickItem *>("fileList");
        m_actions = m_window->findChild<QObject *>("fileActions");
        QVERIFY(m_list && m_actions);
    }

    void cleanupTestCase()
    {
        delete m_engine;
        m_engine = nullptr;
    }

    void init()
    {
        m_folder.setPath(m_dir.filePath("home"));
        QVERIFY(QMetaObject::invokeMethod(m_actions, "clearSelection"));
        QCOMPARE(m_folder.rowCount(), 5);
        QTest::qWait(QApplication::styleHints()->mouseDoubleClickInterval() + 20);
    }

    void nothingIsSelectedAtStart() { QCOMPARE(selection(), QList<int>{}); }

    void clickCmdClickAndShiftClick()
    {
        click(rowPoint(1));
        QCOMPARE(selection(), QList<int>{1});
        click(rowPoint(3), Qt::ControlModifier); // Cmd on macOS
        QCOMPARE(selection(), (QList<int>{1, 3}));
        click(rowPoint(1), Qt::ControlModifier);
        QCOMPARE(selection(), QList<int>{3});
        click(rowPoint(1));
        click(rowPoint(4), Qt::ShiftModifier);
        QCOMPARE(selection(), (QList<int>{1, 2, 3, 4}));
        click(emptyPoint());
        QCOMPARE(selection(), QList<int>{});
    }

    void openingAFolderLeavesNothingSelected()
    {
        QTest::mouseDClick(m_window, Qt::LeftButton, Qt::NoModifier, rowPoint(0));
        QTRY_COMPARE(m_folder.path(), m_dir.filePath("home/sub"));
        QCOMPARE(m_folder.rowCount(), 1);
        QCOMPARE(selection(), QList<int>{});
    }

    void rubberBandSelectsTheRowsItCovers()
    {
        QQuickItem *band = m_window->findChild<QQuickItem *>("rubberBand");
        QVERIFY(band && !band->isVisible());
        drag(emptyPoint(), rowPoint(3), false);
        QVERIFY(band->isVisible());
        QCOMPARE(selection(), (QList<int>{3, 4})); // while dragging
        QTest::mouseRelease(m_window, Qt::LeftButton, Qt::NoModifier, rowPoint(3));
        QCOMPARE(selection(), (QList<int>{3, 4})); // the release does not clear it
    }

    void arrowKeysMoveAndExtendTheSelection()
    {
        click(rowPoint(1));
        QTest::keyClick(m_window, Qt::Key_Down);
        QCOMPARE(selection(), QList<int>{2});
        QTest::keyClick(m_window, Qt::Key_Down, Qt::ShiftModifier);
        QCOMPARE(selection(), (QList<int>{2, 3}));
        QTest::keyClick(m_window, Qt::Key_Escape);
        QCOMPARE(selection(), QList<int>{});
    }

    // A drop coming from another app is copied into the folder row it lands on.
    void dropFromAnotherAppCopiesIntoTheFolder()
    {
        QVERIFY(QDir(m_dir.path()).mkpath("outside"));
        QFile file(m_dir.filePath("outside/dropped.txt"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();

        const QJSValue drop = m_engine->evaluate(QStringLiteral(
            "({ source: null, formats: ['text/uri-list'], proposedAction: 2, accepted: true, action: 0,"
            "   urls: ['%1'], accept: function(action) { this.action = action } })")
                .arg(QUrl::fromLocalFile(file.fileName()).toString()));
        QVERIFY(!drop.isError());
        QVERIFY(QMetaObject::invokeMethod(m_list, "handleDrop", Q_ARG(QVariant, QVariant::fromValue(drop)),
                                          Q_ARG(QVariant, m_dir.filePath("home/sub"))));
        QTRY_VERIFY(QFile::exists(m_dir.filePath("home/sub/dropped.txt")));
        QVERIFY(QFile::exists(file.fileName())); // copied, not moved
        QCOMPARE(drop.property("action").toInt(), int(Qt::CopyAction));
        QTRY_VERIFY(!m_operations.isBusy());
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
        QObject *menu = m_window->findChild<QObject *>("contextMenu");
        QVERIFY(menu);
        click(rowPoint(1));
        QTest::mouseClick(m_window, Qt::RightButton, Qt::NoModifier, rowPoint(3));
        QCOMPARE(selection(), QList<int>{3});
        QCOMPARE(menu->property("open").toBool(), true);
        QVERIFY(menu->property("entries").toList().size() >= 8);

        // A press outside closes it without acting on what is underneath.
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, rowPoint(1));
        QCOMPARE(menu->property("open").toBool(), false);
        QCOMPARE(selection(), QList<int>{3});
        QTRY_VERIFY(m_list->isEnabled()); // the view is back once the menu has faded out

        // Keyboard: open on the folder row, go down to "Open" and choose it.
        QTest::mouseClick(m_window, Qt::RightButton, Qt::NoModifier, rowPoint(0));
        QCOMPARE(menu->property("open").toBool(), true);
        QTest::keyClick(m_window, Qt::Key_Down);
        QTest::keyClick(m_window, Qt::Key_Return);
        QCOMPARE(menu->property("open").toBool(), false);
        QTRY_COMPARE(m_folder.path(), m_dir.filePath("home/sub"));
    }

    void renameDialogStaysOpenWhenClickedInside()
    {
        QQuickItem *dialog = m_window->findChild<QQuickItem *>("nameDialog");
        QVERIFY(dialog);
        QQuickItem *card = dialog->findChild<QQuickItem *>("dialogCard");
        QVERIFY(card);

        click(rowPoint(1));
        QVERIFY(QMetaObject::invokeMethod(m_actions, "rename"));
        QCOMPARE(dialog->property("open").toBool(), true);
        QVERIFY(dialog->isVisible()); // at once, so the field can take the keyboard
        QTRY_COMPARE(card->opacity(), 1.0);

        // On the card, next to the title: not a control.
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, card->mapToScene(QPointF(12, 12)).toPoint());
        QCOMPARE(dialog->property("open").toBool(), true);
        // In the text field.
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier,
                          card->mapToScene(QPointF(card->width() / 2, 78)).toPoint());
        QCOMPARE(dialog->property("open").toBool(), true);
        // On the dimmed area outside the card.
        QTest::mouseClick(m_window, Qt::LeftButton, Qt::NoModifier, QPoint(m_window->width() - 20, m_window->height() - 20));
        QCOMPARE(dialog->property("open").toBool(), false);
        QCOMPARE(selection(), QList<int>{1}); // the click did not reach the view
        QTRY_VERIFY(m_list->isEnabled());
    }

    // The list must not wait for the file-system watcher after an operation.
    void listUpdatesAsSoonAsAnOperationEnds()
    {
        QVERIFY(m_operations.createFolder(m_dir.filePath("home"), "fresh").isEmpty());
        QCOMPARE(m_folder.rowCount(), 6);
        QVERIFY(QDir(m_dir.filePath("home")).rmdir("fresh"));
        m_folder.refreshNow();
    }

    void selectionFollowsFilesAcrossARefresh()
    {
        click(rowPoint(2)); // b.txt
        QFile file(m_dir.filePath("home/a0.txt")); // sorts before b.txt
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        QTRY_COMPARE(m_folder.rowCount(), 6);
        QCOMPARE(selection(), QList<int>{3}); // still b.txt
        QVERIFY(QFile::remove(m_dir.filePath("home/a0.txt")));
        QTRY_COMPARE(m_folder.rowCount(), 5);
    }
};

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv); // widgets give Qt.labs.platform its fallback menus offscreen
    UiTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_ui.moc"
