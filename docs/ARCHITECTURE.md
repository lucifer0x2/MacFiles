# Architecture

A rewrite of GNOME Nautilus for macOS in C++20, Qt 6 and QML. Upstream is the reference for
behavior and look; nothing links against GTK, GLib or GVfs.

## Layers

| Layer | Path | May depend on | Responsibility |
| --- | --- | --- | --- |
| Core | `src/core` | Qt Core, Qt Concurrent | Folder listing (sorting, hidden files, icon per file type), navigation history, places, file operations. No UI, no platform headers. |
| Theme | `src/theme` | Qt Gui | Theme files to tokens; registry, user overrides, selection. |
| Platform | `src/platform/macos` | Qt Gui, AppKit | Objective-C++. The only code that includes AppKit. |
| UI library | `qml`, `src/AppController.*`, `src/FileClipboard.*`, `src/ViewSettings.*`, `src/IconProvider.*`, `src/ThumbnailProvider.*`, `src/QmlRegistration.*` | all of the above | The QML module `Nautilus` (views and components, no business logic) and the objects it talks to. A static library, so the app and the UI tests load the same UI. |
| App | `src/main.cpp` | UI library | Creates the objects and starts the engine. |

Dependencies point downward only. QML reaches C++ through singletons registered by
`registerQmlBackend` under `Nautilus.Native`: `ThemeManager`, `Folder` (a `core::FolderModel`), `FileOps`
(`core::FileOperations`), `Clipboard` (`FileClipboard`), `ViewSettings` and `App`.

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

## Views

A folder is shown as a grid (the default, as upstream) or a list. `ViewSettings` holds the choice,
the zoom level of each view, the sort order and whether hidden files appear, and saves them;
icon sizes per zoom level are upstream's. `registerQmlBackend` passes the sort order and the
hidden-files switch on to `Folder`, which sorts in `core` (`FolderSort`: folders first, names
compared the way a person reads them).

`qml/FileView.qml` holds both views and everything they share: selection, rubber band, keyboard,
drag and drop and the context menus work on model rows and on a grid of `columns` items per
line, where the list is the case of one column. Only the view in use has the model, so only it
builds items. `FileItem.qml` is what a file is in either view (data, pointer handling, state);
`FileRow.qml` and `FileCell.qml` add the looks. `ListHeader.qml` sorts by column.

The icon of a file comes from its type (`core::iconNameFor`). The type database Qt ships on
macOS names no generic icons, so a table in `FileIcons.cpp` maps type names to the Adwaita
mimetype icons. Types are taken from the file name; only names without a known extension are
settled by reading the start of the file.

Image files show a thumbnail: the model gives `<modification time>/<path>` and
`ThumbnailProvider` (`image://thumbnail/`) decodes the file on a worker thread at the size it
is shown. The time is part of the URL only so that a changed file is not served from the cache.
Other file types have no thumbnail yet.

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
Full-color icons are rasterized by AppKit (`IconProvider`, `platform::renderSvg`): Qt's SVG
renderer paints a black box behind icons that use masks, as several Adwaita icons do.

## Tests

`tests/` holds Qt Test cases. `tst_theme`, `tst_fileops` and `tst_folder` cover C++ logic; `tst_ui`
and `tst_views` load the real QML on the offscreen platform (`tests/UiHarness.h`) and drive it
with mouse and key events, so no window appears. All of them use temporary directories and never touch the real `~/.nautilus`, the Trash
or the user's clipboard.

A test instance of the app is started with its own `HOME` and with `NAUTILUS_SETTINGS` naming a
settings file: macOS stores preferences per user, not under `HOME`, so without it the instance
would read and change the user's own settings.
