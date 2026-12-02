// The real QML UI on the offscreen platform, for the UI tests: no window
// appears and the user's files, Trash, settings and clipboard are not touched.
#pragma once

#include "AppController.h"
#include "Bookmarks.h"
#include "Devices.h"
#include "FileClipboard.h"
#include "QmlRegistration.h"
#include "TrashBin.h"
#include "ViewSettings.h"
#include "core/FileOperations.h"
#include "core/FolderModel.h"
#include "theme/ThemeManager.h"

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTest>

#include <functional>

struct UiHarness {
    QTemporaryDir dir;
    core::FolderModel folder;
    core::FileOperations operations;
    FileClipboard clipboard;
    AppController controller;
    ViewSettings settings; // not saved anywhere
    QList<core::Volume> volumes; // what the sidebar shows as mounted; call devices.refresh() after a change
    QStringList ejected;         // volumes the UI asked to eject
    Devices devices;
    Bookmarks bookmarks; // not saved anywhere
    TrashBin trash{&operations, dir.filePath("home")};
    int trashEmptied = 0; // times the UI emptied the Trash; nothing is deleted
    theme::ThemeManager themes{dir.filePath("themes")};
    QQmlApplicationEngine engine;
    QQuickWindow *window = nullptr;
    QQuickItem *view = nullptr;
    QObject *actions = nullptr;

    static constexpr int kRowPitch = 42;    // list rows at the default zoom
    static constexpr int kViewMargin = 6;
    static constexpr int kListHeader = 30;

    // Creates `home` with the given entries (a trailing slash makes a folder),
    // then loads the UI showing it. One engine per test program: the
    // singleton instances belong to a single engine.
    bool start(const QStringList &entries)
    {
        for (const QString &entry : entries) {
            const QString path = dir.filePath("home/" + entry);
            if (entry.endsWith('/')) {
                if (!QDir().mkpath(path))
                    return false;
                continue;
            }
            QFile file(path);
            if (!QDir().mkpath(QFileInfo(path).path()) || !file.open(QIODevice::WriteOnly))
                return false;
        }
        operations.setTrashFunction([](const QString &, QString *) { return false; });
        // No real disks in the sidebar, and nothing is unmounted.
        devices.setSources([this] { return volumes; }, [](const QString &) { return true; },
                           [this](const QString &path, QString *) { ejected.append(path); return true; });
        trash.setEmptyFunction([this](QString *) { ++trashEmptied; return true; });
        registerQmlBackend({&themes, &folder, &operations, &clipboard, &controller, &settings, &devices, &bookmarks,
                            &trash});
        installImageProviders(&engine);
        folder.setHomePath(home());
        folder.setPath(home());
        settings.setGrid(false);
        engine.loadFromModule("Nautilus", "Main");
        if (engine.rootObjects().isEmpty())
            return false;
        window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        if (!window || !QTest::qWaitForWindowExposed(window))
            return false;
        view = window->findChild<QQuickItem *>("fileView");
        actions = window->findChild<QObject *>("fileActions");
        return view && actions;
    }

    QString home() const { return dir.filePath("home"); }

    // The first item under `root` that matches. Delegates are visual
    // children of their view, not QObject children, so findChild misses them.
    static QQuickItem *findVisual(QQuickItem *root, const std::function<bool(QQuickItem *)> &matches)
    {
        if (matches(root))
            return root;
        const QList<QQuickItem *> children = root->childItems();
        for (QQuickItem *child : children) {
            if (QQuickItem *found = findVisual(child, matches))
                return found;
        }
        return nullptr;
    }

    QQuickItem *sidebarRow(const QString &text) const
    {
        return findVisual(window->contentItem(), [&text](QQuickItem *item) {
            return item->objectName() == "sidebarRow" && item->property("text").toString() == text;
        });
    }

    // The row exists and has its place below the first row: rows are laid
    // out a moment after they are created, and sit on the first one until then.
    bool sidebarRowReady(const QString &text) const
    {
        QQuickItem *row = sidebarRow(text);
        QQuickItem *first = sidebarRow(QStringLiteral("Home"));
        return row && first && row->mapToScene(QPointF(0, 0)).y() > first->mapToScene(QPointF(0, 0)).y() + 30;
    }

    static QPoint centerOf(QQuickItem *item)
    {
        return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    }

    // Center of a list row, in window coordinates.
    QPoint rowPoint(int row) const
    {
        return view->mapToScene(QPointF(200, kListHeader + kViewMargin + row * kRowPitch + 20)).toPoint();
    }
    // A point in the empty space at the bottom of the view.
    QPoint emptyPoint() const { return view->mapToScene(QPointF(300, view->height() - 30)).toPoint(); }

    QList<int> selection() const
    {
        QList<int> rows;
        const QVariantList values = actions->property("selectedRows").toList();
        for (const QVariant &value : values)
            rows.append(value.toInt());
        return rows;
    }

    QStringList names() const
    {
        QStringList result;
        for (int row = 0; row < folder.rowCount(); ++row)
            result.append(folder.data(folder.index(row), core::FolderModel::NameRole).toString());
        return result;
    }

    void waitOutDoubleClick() const { QTest::qWait(QApplication::styleHints()->mouseDoubleClickInterval() + 20); }

    void click(const QPoint &point, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
    {
        QTest::mouseClick(window, Qt::LeftButton, modifiers, point);
        waitOutDoubleClick(); // so the next click is a new one
    }

    void drag(const QPoint &from, const QPoint &to, bool release = true)
    {
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, from);
        for (int step = 1; step <= 10; ++step)
            QTest::mouseMove(window, from + (to - from) * step / 10, 10);
        if (release)
            QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, to);
    }
};

// Offscreen, with widgets: they give Qt.labs.platform its fallback menus.
#define UI_TEST_MAIN(TestClass) \
    int main(int argc, char *argv[]) \
    { \
        qputenv("QT_QPA_PLATFORM", "offscreen"); \
        QApplication app(argc, argv); \
        TestClass test; \
        return QTest::qExec(&test, argc, argv); \
    }
