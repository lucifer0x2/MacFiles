// Dialogs and menus: the context menu, the name, conflict, Empty Trash and
// Properties dialogs, the menu bar, the popover menu, the toast, the Full Disk
// Access guide and the UI font.
#include "UiCase.h"

#include <QAccessible>
#include <QFontInfo>
#include <QImage>

class UiDialogsTest : public QObject, private UiCase
{
    Q_OBJECT

private slots:
    void initTestCase() { startCase(); }
    void init() { initCase(); }
    void cleanup() { cleanupCase(); }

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

    // A new folder is selected once listed. One with a hidden name never is,
    // and must not wipe the selections made after it.
    void newHiddenFolderDoesNotClearLaterSelections()
    {
        QObject *dialog = ui.window->findChild<QObject *>("nameDialog");
        QVERIFY(dialog);
        const auto create = [&](const char *name) {
            QVERIFY(QMetaObject::invokeMethod(ui.actions, "newFolder"));
            QVERIFY(dialog->property("open").toBool());
            type(name); // replaces the proposed name, which is selected
            QTest::keyClick(ui.window, Qt::Key_Return);
            QVERIFY(!dialog->property("open").toBool());
            QTRY_VERIFY(ui.view->isEnabled());
        };

        create("fresh");
        QTRY_COMPARE(ui.selectedPaths(), QStringList{ui.dir.filePath("home/fresh")});

        create(".secret");
        QVERIFY(QFileInfo(ui.dir.filePath("home/.secret")).isDir());
        QCOMPARE(ui.folder.rowCount(), 6); // hidden files are not shown
        ui.click(ui.rowPoint(3)); // b.txt
        ui.folder.refreshNow();
        QCOMPARE(ui.selectedPaths(), QStringList{ui.dir.filePath("home/b.txt")});
        ui.folder.refreshNow();
        QCOMPARE(ui.selectedPaths(), QStringList{ui.dir.filePath("home/b.txt")});

        QVERIFY(QDir(ui.home()).rmdir("fresh"));
        QVERIFY(QDir(ui.home()).rmdir(".secret"));
        ui.folder.refreshNow();
        QCOMPARE(ui.selection(), QList<int>{2}); // b.txt, a row up again
    }

    // The cut ends when the move runs; a dismissed conflict leaves it on the clipboard.
    void dismissedConflictKeepsTheCut()
    {
        const QString source = ui.dir.filePath("home/a.txt");
        const QString clash = ui.dir.filePath("home/sub/a.txt");
        QFile file(clash);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        QObject *dialog = ui.window->findChild<QObject *>("conflictDialog");
        QVERIFY(dialog);

        ui.click(ui.rowPoint(1)); // a.txt
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "cut"));
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "pasteInto", Q_ARG(QVariant, ui.dir.filePath("home/sub"))));
        QVERIFY(dialog->property("open").toBool());
        QVERIFY(QMetaObject::invokeMethod(dialog, "dismissed")); // Escape or a click outside
        QVERIFY(!dialog->property("open").toBool());
        QVERIFY(ui.clipboard.isCut());
        QCOMPARE(ui.clipboard.cutPaths(), QStringList{source});
        QTRY_VERIFY(ui.view->isEnabled());

        // Skipping the clash still runs the move: the cut is used up.
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "pasteInto", Q_ARG(QVariant, ui.dir.filePath("home/sub"))));
        QVERIFY(dialog->property("open").toBool());
        QVERIFY(QMetaObject::invokeMethod(dialog, "choose", Q_ARG(QVariant, 0)));
        QTRY_VERIFY(!ui.operations.isBusy());
        QVERIFY(!ui.clipboard.isCut());
        QVERIFY(QFile::exists(source)); // skipped, so not moved
        QTRY_VERIFY(ui.view->isEnabled());

        QVERIFY(QFile::remove(clash));
        ui.clipboard.clear();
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

    // An application is called what Finder calls it, by the platform's type database.
    void propertiesNameAnApplication()
    {
        QObject *dialog = ui.window->findChild<QObject *>("propertiesDialog");
        QVERIFY(dialog);
        QVERIFY(QDir().mkpath(ui.dir.filePath("home/Tool.app/Contents")));
        ui.folder.refreshNow();
        QCOMPARE(ui.folder.rowOf(ui.dir.filePath("home/Tool.app")), 5); // with the files, after d.txt
        ui.click(ui.rowPoint(5));
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "showProperties"));
        QCOMPARE(dialog->property("title").toString(), QString("Tool.app"));
        QQuickItem *kind = UiHarness::findVisual(ui.window->contentItem(), [](QQuickItem *candidate) {
            return candidate->objectName() == "propertyType" && candidate->isVisible();
        });
        QVERIFY(kind);
        QCOMPARE(kind->property("text").toString(), QString("Application"));
        QTest::keyClick(ui.window, Qt::Key_Escape);
        QTRY_VERIFY(ui.view->isEnabled());
    }

    // A dialog keeps the menu bar from acting on the window under it: Cmd+[
    // during New Folder once changed the folder the dialog would create in.
    // The dialog creates where it was opened, whatever the window shows by then.
    void dialogKeepsTheMenuBarFromActingBehindIt()
    {
        QObject *dialog = ui.window->findChild<QObject *>("nameDialog");
        QVERIFY(dialog);
        ui.folder.setPath(ui.dir.filePath("home/sub"));
        QVERIFY(ui.folder.canGoBack());
        ui.folder.goBack(); // home, with sub to go forward to
        QCOMPARE(ui.folder.path(), ui.home());
        const QStringList guarded{"Back", "Forward", "Enclosing Folder", "Search", "as Grid", "Zoom Out", "Reset Zoom",
                                  "Show Hidden Files", "Add to Bookmarks", "Enter Location…", "Close Window"};
        const auto enabledItems = [&] {
            QStringList enabled;
            for (const QString &text : guarded) {
                QObject *item = ui.menuItem(text);
                if (item && item->property("enabled").toBool())
                    enabled.append(text);
            }
            return enabled;
        };
        QCOMPARE(enabledItems(), guarded);

        QVERIFY(QMetaObject::invokeMethod(ui.actions, "newFolder"));
        QVERIFY(dialog->property("open").toBool());
        QCOMPARE(enabledItems(), QStringList{});
        QVERIFY(ui.menuItem("Settings…")->property("enabled").toBool()); // touches nothing under the dialog

        ui.folder.setPath(ui.dir.filePath("home/sub")); // the window moves on by other means
        type("made-here");
        QTest::keyClick(ui.window, Qt::Key_Return);
        QVERIFY(!dialog->property("open").toBool());
        QVERIFY(QFileInfo(ui.dir.filePath("home/made-here")).isDir());
        QVERIFY(!QFileInfo::exists(ui.dir.filePath("home/sub/made-here")));
        QVERIFY(ui.menuItem("Back")->property("enabled").toBool());
    }

    // As its context menu, the menu bar does not bookmark the Trash.
    void bookmarkItemIsOffInTheTrash()
    {
        QObject *item = ui.menuItem("Add to Bookmarks");
        QVERIFY(item && item->property("enabled").toBool());
        QVERIFY(QDir().mkpath(ui.trash.path()));
        ui.folder.setPath(ui.trash.path());
        QVERIFY(!item->property("enabled").toBool());
        ui.folder.setPath(ui.home());
        QVERIFY(item->property("enabled").toBool());
    }

    // Closing keeps what the card shows until it has faded out.
    void propertiesCardKeepsItsContentWhileItFades()
    {
        QQuickItem *dialog = ui.window->findChild<QQuickItem *>("propertiesDialog");
        QVERIFY(dialog);
        const auto shown = [this, dialog] {
            QStringList texts{dialog->property("title").toString()};
            for (const char *name : {"propertyType", "propertySize", "propertyParentFolder", "propertyModified"}) {
                QQuickItem *item = UiHarness::findVisual(dialog, [name](QQuickItem *candidate) {
                    return candidate->objectName() == QLatin1String(name) && candidate->isVisible();
                });
                texts.append(item ? item->property("text").toString() : QString());
            }
            return texts;
        };
        ui.click(ui.rowPoint(1)); // a.txt
        QVERIFY(QMetaObject::invokeMethod(ui.actions, "showProperties"));
        QQuickItem *card = dialog->findChild<QQuickItem *>("dialogCard");
        QTRY_COMPARE(card->opacity(), 1.0); // fully in, so it has a fade out to make
        const QStringList before = shown();
        QCOMPARE(before.constFirst(), QStringLiteral("a.txt"));
        QCOMPARE(before.at(3), ui.home());
        QTest::keyClick(ui.window, Qt::Key_Escape);
        QVERIFY(!dialog->property("open").toBool());
        QVERIFY(dialog->isVisible()); // fading out
        QCOMPARE(shown(), before);
        // Checked at every turn of the event loop until the card is gone.
        bool same = true;
        QTRY_VERIFY((same = same && (!dialog->isVisible() || shown() == before), !dialog->isVisible()));
        QVERIFY(same);
    }

    // Width and height of a picture, from its header; nothing of the kind for other files.
    void propertiesShowThePixelSizeOfAnImage()
    {
        QObject *dialog = ui.window->findChild<QObject *>("propertiesDialog");
        QVERIFY(dialog);
        QVERIFY(QDir().mkpath(ui.dir.filePath("pictures")));
        const QString picture = ui.dir.filePath("pictures/shot.png");
        QImage image(30, 20, QImage::Format_RGB32);
        image.fill(Qt::darkCyan);
        QVERIFY(image.save(picture));
        const auto value = [this](const QString &name) {
            QQuickItem *item = UiHarness::findVisual(ui.window->contentItem(), [&name](QQuickItem *candidate) {
                return candidate->objectName() == name && candidate->isVisible();
            });
            return item ? item->property("text").toString() : QString();
        };

        QVERIFY(QMetaObject::invokeMethod(dialog, "show", Q_ARG(QVariant, QStringList{picture})));
        QTRY_COMPARE(value("propertyWidth"), QStringLiteral("30 pixels"));
        QCOMPARE(value("propertyHeight"), QStringLiteral("20 pixels"));

        QVERIFY(QMetaObject::invokeMethod(dialog, "show", Q_ARG(QVariant, QStringList{ui.dir.filePath("home/a.txt")})));
        QTRY_COMPARE(dialog->property("title").toString(), QStringLiteral("a.txt"));
        QCOMPARE(value("propertyWidth"), QString());
        QCOMPARE(value("propertyHeight"), QString());
    }

    // File > Close Window (Cmd+W) closes the key window; here the Settings
    // window, so the test keeps its main window.
    void closeWindowClosesTheKeyWindow()
    {
        QWindow *settings = ui.window->findChild<QWindow *>("settingsWindow");
        QObject *close = ui.menuItem("Close Window");
        QVERIFY(settings && close);
        QVERIFY(QMetaObject::invokeMethod(ui.menuItem("Settings…"), "triggered"));
        QVERIFY(settings->isVisible());
        QTRY_COMPARE(QGuiApplication::focusWindow(), settings);
        QCoreApplication::processEvents(); // the activation it asked for may still be queued
        QCOMPARE(QGuiApplication::focusWindow(), settings);
        QVERIFY(close->property("enabled").toBool());
        QVERIFY(QMetaObject::invokeMethod(close, "triggered"));
        QVERIFY(!settings->isVisible());
        QVERIFY(ui.window->isVisible());
    }

    // With nothing highlighted, Up goes to the last entry that can be chosen
    // and Down to the first; an entry without "enabled" can be chosen.
    void popoverMenuArrowsStartAtEitherEnd()
    {
        QQuickItem *menu = ui.window->findChild<QQuickItem *>("contextMenu");
        QVERIFY(menu);
        const auto entry = [](const QString &text) { return QVariantMap{{"text", text}}; };
        const QVariantMap separator{{"separator", true}};
        QVariantMap disabled = entry("Disabled");
        disabled.insert("enabled", false);
        const auto highlightAfter = [&](const QVariantList &entries, Qt::Key key) {
            QMetaObject::invokeMethod(menu, "show", Q_ARG(QVariant, entries), Q_ARG(QVariant, 40), Q_ARG(QVariant, 40));
            QTest::keyClick(ui.window, key);
            const int current = menu->property("current").toInt();
            QTest::keyClick(ui.window, Qt::Key_Escape);
            return current;
        };

        QCOMPARE(highlightAfter({entry("A"), entry("B"), entry("C")}, Qt::Key_Up), 2);
        QCOMPARE(highlightAfter({entry("A"), entry("B"), disabled, separator}, Qt::Key_Up), 1);
        QCOMPARE(highlightAfter({separator, entry("A"), entry("B")}, Qt::Key_Down), 1);
        QCOMPARE(highlightAfter({disabled, entry("A")}, Qt::Key_Down), 1);
        QTRY_VERIFY(!menu->isVisible());
    }

    // The toast's Undo works for assistive technology, not only for a click.
    void toastUndoRunsFromItsAccessiblePressAction()
    {
        QObject *toast = ui.window->findChild<QObject *>("toast");
        QQuickItem *undo = ui.window->findChild<QQuickItem *>("toastAction");
        QVERIFY(toast && undo);
        const QString original = ui.tempPath("home/d.txt");
        const QString moved = ui.tempPath("home/sub/d.txt");
        ui.operations.move({original}, ui.tempPath("home/sub"), core::FileOperations::Skip);
        QTRY_VERIFY(toast->property("shown").toBool());
        QVERIFY(undo->isVisible());
        QVERIFY(QFileInfo::exists(moved));

        QAccessibleInterface *button = QAccessible::queryAccessibleInterface(undo);
        QVERIFY(button && button->actionInterface());
        QCOMPARE(button->role(), QAccessible::Button);
        button->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
        QTRY_VERIFY(QFileInfo::exists(original));
        QVERIFY(!QFileInfo::exists(moved));
        toast->setProperty("shown", false);
    }

    // Without Full Disk Access the guide is offered once a run; its buttons
    // open System Settings (a fake here) and check again.
    void fullDiskAccessGuideIsOfferedOnce()
    {
        QQuickItem *dialog = ui.window->findChild<QQuickItem *>("fullDiskAccessDialog");
        QVERIFY(dialog);
        QVERIFY(!dialog->property("open").toBool()); // the harness starts with access

        ui.fullDiskAccess = false;
        ui.access.check();
        QVERIFY(QMetaObject::invokeMethod(ui.window, "offerAccessGuide"));
        QVERIFY(dialog->property("open").toBool());
        QVERIFY(!ui.view->isEnabled()); // an overlay

        ui.click(UiHarness::centerOf(dialog->findChild<QQuickItem *>("fullDiskAccessOpenSettings")));
        QCOMPARE(ui.privacySettingsOpened, 1);
        QVERIFY(dialog->property("open").toBool());

        QQuickItem *stillOff = dialog->findChild<QQuickItem *>("fullDiskAccessStillOff");
        QVERIFY(stillOff && !stillOff->isVisible());
        ui.click(UiHarness::centerOf(dialog->findChild<QQuickItem *>("fullDiskAccessCheck")));
        QVERIFY(stillOff->isVisible());
        QVERIFY(dialog->property("open").toBool());

        ui.click(UiHarness::centerOf(dialog->findChild<QQuickItem *>("fullDiskAccessClose")));
        QVERIFY(!dialog->property("open").toBool());
        QTRY_VERIFY(ui.view->isEnabled());
        QVERIFY(QMetaObject::invokeMethod(ui.window, "offerAccessGuide"));
        QVERIFY(!dialog->property("open").toBool()); // not twice in a run
        QCOMPARE(ui.privacySettingsOpened, 1);
    }

    // Once access is on, Check Again closes the guide and says so.
    void fullDiskAccessGuideClosesWhenGranted()
    {
        QQuickItem *dialog = ui.window->findChild<QQuickItem *>("fullDiskAccessDialog");
        QObject *toast = ui.window->findChild<QObject *>("toast");
        QVERIFY(dialog && toast);
        ui.fullDiskAccess = false;
        ui.access.check();
        dialog->setProperty("open", true);
        QTRY_COMPARE(dialog->findChild<QQuickItem *>("dialogCard")->opacity(), 1.0);

        ui.fullDiskAccess = true; // turned on in System Settings meanwhile
        ui.click(UiHarness::centerOf(dialog->findChild<QQuickItem *>("fullDiskAccessCheck")));
        QVERIFY(ui.access.hasFullDiskAccess());
        QVERIFY(!dialog->property("open").toBool());
        QVERIFY(toast->property("shown").toBool());
        toast->setProperty("shown", false);
    }

    // "Do not show this again" turns the guide at start off, and Settings back on.
    void fullDiskAccessGuideCanBeTurnedOff()
    {
        QQuickItem *dialog = ui.window->findChild<QQuickItem *>("fullDiskAccessDialog");
        QVERIFY(dialog);
        ui.fullDiskAccess = false;
        ui.access.check();
        dialog->setProperty("open", true);
        QQuickItem *dontShow = dialog->findChild<QQuickItem *>("fullDiskAccessDontShow");
        QVERIFY(dontShow);
        QTRY_COMPARE(dialog->findChild<QQuickItem *>("dialogCard")->opacity(), 1.0);
        QVERIFY(!dontShow->property("checked").toBool());

        ui.click(UiHarness::centerOf(dontShow));
        QVERIFY(!ui.access.guideAtStart());
        QVERIFY(dontShow->property("checked").toBool());
        dialog->setProperty("open", false);

        // Settings has the same guide, its buttons and the switch back.
        QQuickWindow *settings = ui.window->findChild<QQuickWindow *>("settingsWindow");
        QVERIFY(settings);
        settings->show();
        QVERIFY(QTest::qWaitForWindowExposed(settings));
        // The whole section in sight, below the theme and icon pickers, nothing to scroll. Resized
        // once shown: a window shown before keeps its old content size when resized while hidden.
        settings->resize(settings->width(), 1400);
        QTRY_COMPARE(settings->contentItem()->height(), 1400.0);
        QQuickItem *section = settings->findChild<QQuickItem *>("settingsFolderAccess");
        QVERIFY(section);
        const auto press = [settings, section](const char *name) {
            QQuickItem *item = section->findChild<QQuickItem *>(name);
            QVERIFY(item && item->isVisible());
            QTest::mouseClick(settings, Qt::LeftButton, Qt::NoModifier, UiHarness::centerOf(item));
        };
        const int opened = ui.privacySettingsOpened;
        press("settingsOpenPrivacy");
        QCOMPARE(ui.privacySettingsOpened, opened + 1);
        ui.waitOutDoubleClick();
        press("settingsGuideAtStart");
        QVERIFY(ui.access.guideAtStart());
        QVERIFY(!dontShow->property("checked").toBool());
        ui.waitOutDoubleClick();
        ui.fullDiskAccess = true;
        press("settingsCheckAccess");
        QVERIFY(ui.access.hasFullDiskAccess());
        QVERIFY(!section->findChild<QQuickItem *>("settingsOpenPrivacy")->isVisible());
    }

    // The UI font is the bundled Adwaita Sans, with real weights for names.
    void textUsesAdwaitaSans()
    {
        QObject *theme = ui.engine.singletonInstance<QObject *>("MacFiles", "Theme");
        QVERIFY(theme);
        QCOMPARE(theme->property("fontFamily").toString(), QString("Adwaita Sans"));
        QCOMPARE(QGuiApplication::font().family(), QString("Adwaita Sans")); // theme::installUiFont
        QQuickItem *title = UiHarness::findVisual(ui.window->contentItem(), [](QQuickItem *item) {
            return QByteArray(item->metaObject()->className()).startsWith("QQuickText")
                && item->property("text").toString() == "a.txt";
        });
        QVERIFY(title);
        QFont font = title->property("font").value<QFont>();
        QCOMPARE(QFontInfo(font).family(), QString("Adwaita Sans"));
        QCOMPARE(font.weight(), QFont::Medium); // Theme.nameWeight
        QCOMPARE(QFontInfo(font).styleName(), QString("Medium"));
    }
};

UI_TEST_MAIN(UiDialogsTest)

#include "tst_ui_dialogs.moc"
