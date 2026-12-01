# Architecture

A rewrite of GNOME Nautilus for macOS in C++20, Qt 6 and QML. Upstream is the reference for
behavior and look; nothing links against GTK, GLib or GVfs.

## Layers

| Layer | Path | May depend on | Responsibility |
| --- | --- | --- | --- |
| Core | `src/core` | Qt Core, Qt Concurrent | Folder listing, navigation history, places, file operations. No UI, no platform headers. |
| Theme | `src/theme` | Qt Gui | Theme files to tokens; registry, user overrides, selection. |
| Platform | `src/platform/macos` | Qt Gui, AppKit | Objective-C++. The only code that includes AppKit. |
| UI library | `qml`, `src/AppController.*`, `src/FileClipboard.*`, `src/QmlRegistration.*` | all of the above | The QML module `Nautilus` (views and components, no business logic) and the objects it talks to. A static library, so the app and the UI tests load the same UI. |
| App | `src/main.cpp` | UI library | Creates the objects and starts the engine. |

Dependencies point downward only. QML reaches C++ through singletons registered by
`registerQmlBackend` under `Nautilus.Native`: `ThemeManager`, `Folder` (a `core::FolderModel`), `FileOps`
(`core::FileOperations`), `Clipboard` (`FileClipboard`) and `App`.

## Window chrome

The main window sets `Qt.ExpandedClientAreaHint | Qt.NoTitleBarBackgroundHint`, so QML draws
under the title bar while macOS keeps drawing the close, minimize and zoom buttons.
`platform::installUnifiedTitleBar` attaches an empty unified `NSToolbar`, which makes the title
bar tall enough for a header bar, and returns the height that puts the buttons on the header's
vertical center. The header bars start a system move on drag and zoom on double-click.

The sidebar header carries the window buttons on the left and Search on the right, with no
title. The hamburger menu of the GNOME header bar is replaced by the system menu bar
(`qml/AppMenuBar.qml`).

## File operations

`core::FileOperations` turns every request (copy, move, trash, new folder, rename) into a plan of
primitive steps and records the steps that actually ran. Undo executes the inverse of that
record, and the result of the undo is what redo inverts, so both directions share one executor.
Nothing is deleted: removed and replaced items go to the Trash, which is what makes every step
reversible. Plans with more than one step run on a worker thread; one operation runs at a time.

`FileClipboard` (app layer) puts file URLs on the system clipboard, so copy and paste work with
Finder. "Cut" is remembered inside the app and becomes a move on paste.

In QML, `FileActions.qml` owns the selection (a sorted list of rows) and is the single entry
point for what the user can do with it; the menu bar, context menus (`FileMenus.qml`), drag and
drop and keyboard handling call it. `Folder` rebuilds its listing when the directory changes on
disk, and at once when a file operation ends (the watcher alone lags by up to a second);
`FileActions` carries the selection across by path.

Drag and drop: dragging a row drags the whole selection as file URLs, so it also works towards
Finder. The drag is a native AppKit session (`platform::beginFileDrag`), not a `QDrag`:
`QDrag::exec` returns only after the slide-back animation of a refused drop, and until then no
new drag can start. A native session returns at once and several may be in flight. Its picture is
laid exactly over the dragged row, so it stays where the row was grabbed and slides back onto it.
AppKit wants the real event of the press, so a local event monitor keeps the latest one. AppKit
also swallows the mouse-up of a drag: `AppController` polls for the release and passes a mouse-up
on to Qt's view (`finishFileDragPress`). Without it Qt goes on believing the left button is held
and takes the next right-click for a drag.
Drops land on folder rows, sidebar places or the empty space of the view. Inside the app
a drop moves, or copies with Option held; a drop from another app always copies. The list view
does not flick with the mouse, because a drag there selects (rubber band) or moves files.

## Overlays

Dialogs (`DialogCard`) and the context menu (`PopoverMenu`) are drawn by the app inside the
window, themed like everything else; native menus opened through Qt show no icons. Pointer
handlers of items underneath still receive presses through an overlay item, so `Main.qml`
disables the sidebar, header and file view while an overlay is visible.

Paths that arrive from outside (drops, clipboard) are cleaned before use: folder URLs end in a
slash, and `core::fs::normalized` makes sure such a path names the folder itself.

## Theming

See `docs/THEMES.md`. Components never use literal colors; they bind to the `Theme` QML
singleton, whose color properties animate, so a theme change cross-fades the whole app.

## Icons

Unmodified upstream SVGs in `assets/icons` (sources and licences in its README).
`qml/components/Icon.qml` tints symbolic icons at runtime and draws full-color icons as they are.

## Tests

`tests/` holds Qt Test cases. `tst_theme` and `tst_fileops` cover C++ logic; `tst_ui` loads the
real QML on the offscreen platform and drives it with mouse and key events, so no window
appears. All of them use temporary directories and never touch the real `~/.nautilus`, the Trash
or the user's clipboard.
