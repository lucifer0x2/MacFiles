// The real QML UI on the offscreen platform, for the UI tests: no window
// appears and the user's files, Trash, settings and clipboard are not touched.
#pragma once

#include "AppController.h"
#include "Bookmarks.h"
#include "Devices.h"
#include "DiskAccess.h"
#include "FileClipboard.h"
#include "IconThemes.h"
#include "QmlRegistration.h"
#include "ThemeImport.h"
#include "TrashBin.h"
#include "ViewSettings.h"
#include "core/FileOperations.h"
#include "core/FolderModel.h"
#include "theme/ThemeManager.h"
#include "theme/UiFont.h"

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <functional>

struct UiHarness {
    QTemporaryDir dir;
    // A path inside `dir`; empty when the directory could not be made, and start() then fails.
    QString tempPath(const QString &name) const { return dir.isValid() ? dir.filePath(name) : QString(); }
    core::FolderModel folder;
    core::FileOperations operations;
    FileClipboard clipboard;
    AppController controller;
    ViewSettings settings; // not saved anywhere
    QList<core::Volume> volumes; // what the sidebar shows as mounted; call devices.refresh() after a change
    QStringList ejected;         // volumes the UI asked to eject
    Devices devices;
    Bookmarks bookmarks; // not saved anywhere
    TrashBin trash{&operations, tempPath("home")};
    int trashEmptied = 0; // times the UI emptied the Trash; nothing is deleted
    QStringList opened;   // what the UI opened with its default app; nothing is launched
    theme::ThemeManager themes{tempPath("themes")};
    DiskAccess access; // not saved anywhere; granted unless a test says otherwise
    bool fullDiskAccess = true; // what the fake check answers
    int privacySettingsOpened = 0; // times the UI opened System Settings; it never really opens
    IconThemes icons{tempPath("icons")}; // not saved anywhere
    ThemeImport themeImport{&themes};
    QString importChoice; // what the stand-in for the Open panel answers; empty = cancel
    QQmlApplicationEngine engine;
    QQuickWindow *window = nullptr;
    QQuickItem *view = nullptr;
    QObject *actions = nullptr;

    static constexpr int kRowPitch = 42;    // list rows at the default zoom
    static constexpr int kViewMargin = 6;
    static constexpr int kListHeader = 30;

    // Creates `home` with the given entries (a trailing slash makes a folder),
    // then loads the UI showing it. The engine's singletons are this
    // harness's objects, registered just before the engine loads the UI.
    bool start(const QStringList &entries)
    {
        if (!dir.isValid())
            return false;
        for (const QString &entry : entries) {
            const QString path = tempPath("home/" + entry);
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
        controller.setOpenFunction([this](const QString &path) { opened.append(path); });
        access.setCheckFunction([this] { return fullDiskAccess; });
        access.setOpenFunction([this] { ++privacySettingsOpened; });
        access.check();
        themeImport.setChooseFunction([this] { return importChoice; });
        theme::installUiFont();
        registerQmlBackend({&themes, &folder, &operations, &clipboard, &controller, &settings, &devices, &bookmarks,
                            &trash, &access, &icons, &themeImport});
        installImageProviders(&engine, &icons);
        folder.setHomePath(home());
        folder.setPath(home());
        settings.setGrid(false);
        engine.loadFromModule("MacFiles", "Main");
        if (engine.rootObjects().isEmpty())
            return false;
        window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        if (!window || !QTest::qWaitForWindowExposed(window))
            return false;
        view = window->findChild<QQuickItem *>("fileView");
        actions = window->findChild<QObject *>("fileActions");
        return view && actions;
    }

    QString home() const { return tempPath("home"); }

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

    // The selected paths, in the order they were selected.
    QStringList selectedPaths() const { return actions->property("selectedPaths").toStringList(); }

    // Rows of the selected items, sorted; a selected path that is not listed is -1.
    QList<int> selection() const
    {
        QList<int> rows;
        const QStringList paths = selectedPaths();
        for (const QString &path : paths)
            rows.append(folder.rowOf(path));
        std::sort(rows.begin(), rows.end());
        return rows;
    }

    QStringList names() const
    {
        QStringList result;
        for (int row = 0; row < folder.rowCount(); ++row)
            result.append(folder.data(folder.index(row), core::FolderModel::NameRole).toString());
        return result;
    }

    // An item of the system menu bar, by its text.
    QObject *menuItem(const QString &text) const
    {
        const QList<QObject *> objects = window->findChildren<QObject *>();
        for (QObject *object : objects) {
            if (object->property("text").toString() == text
                && QByteArray(object->metaObject()->className()).contains("MenuItem"))
                return object;
        }
        return nullptr;
    }

    // A stand-in for the search walker that prints the paths of `first` (shell
    // words, globs allowed), then waits until the file `gate` exists before it
    // prints those of `second`: hits in two runs, the second exactly when the
    // test asks for it, however slow the machine is. It gives up after 30 s.
    QString twoStageWalker(const QString &name, const QString &first, const QString &second, const QString &gate) const
    {
        const QString path = tempPath(name);
        QFile script(path);
        if (path.isEmpty() || !script.open(QIODevice::WriteOnly))
            return {};
        script.write(QStringLiteral("#!/bin/sh\nprintf '%s\\0' %1\ni=0\n"
                                    "while [ ! -e \"%2\" ] && [ $i -lt 600 ]; do sleep 0.05; i=$((i+1)); done\n"
                                    "printf '%s\\0' %3\n")
                         .arg(first, gate, second)
                         .toUtf8());
        script.close();
        return script.setPermissions(script.permissions() | QFileDevice::ExeOwner) ? path : QString();
    }

    static bool touch(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::WriteOnly);
    }

    // Removes from `folder` every entry not named in `keep`, hidden ones too:
    // what a test made there, so the next test finds the folder as it began.
    static void removeAllBut(const QString &folder, const QStringList &keep)
    {
        QDir dir(folder);
        const QFileInfoList entries = dir.entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
        for (const QFileInfo &entry : entries) {
            if (keep.contains(entry.fileName()))
                continue;
            if (entry.isDir() && !entry.isSymLink())
                QDir(entry.absoluteFilePath()).removeRecursively();
            else
                dir.remove(entry.fileName());
        }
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
