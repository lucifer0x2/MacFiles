# Architecture

MacFiles is a rewrite of GNOME Nautilus for macOS in C++20, Qt 6 and QML. Upstream is the reference for
behavior and look; nothing links against GTK, GLib or GVfs.

## Layers

| Layer | Path | May depend on | Responsibility |
| --- | --- | --- | --- |
| Core | `src/core` | Qt Core, Qt Concurrent | Folder listing (sorting, hidden files, icon per file type, packages), search, navigation history, places, file operations, icon theme lookup. No UI, no platform headers. |
| Theme | `src/theme` | Qt Gui | Theme files to tokens; registry, user overrides, selection; GNOME theme import. |
| Platform | `src/platform/macos` | Qt Gui, AppKit | Objective-C++. The only code that includes AppKit. |
| UI library | `qml`, `src/AppController.*`, `src/FileClipboard.*`, `src/ViewSettings.*`, `src/IconProvider.*`, `src/IconThemes.*`, `src/ThemeImport.*`, `src/ThumbnailProvider.*`, `src/QmlRegistration.*`, `src/QmlTypes.*` | all of the above | The QML module `Nautilus` (views and components, no business logic) and the objects it talks to. A static library, so the app and the UI tests load the same UI. |
| App | `src/main.cpp` | UI library | Creates the objects and starts the engine. |

Dependencies point downward only; `scripts/check-layers.sh` (the `check_layers` test) fails on an include from a higher layer. QML reaches C++ through singletons of the `MacFiles` module, declared as foreign types in
`src/QmlTypes.h` so qmllint and qmlcachegen know them: `ThemeManager`, `Folder` (a `core::FolderModel`),
`FileOps` (`core::FileOperations`), `Clipboard` (`FileClipboard`), `ViewSettings`, `App`, `Devices`,
`Bookmarks`, `Trash`, `DiskAccess`, `IconThemes`, `ThemeImport`, and the creatable `ItemProperties`. `registerQmlBackend` hands over the objects;
each engine keeps the set it was given first, and the JS engine never owns them.

## Window chrome

The main window sets `Qt.ExpandedClientAreaHint | Qt.NoTitleBarBackgroundHint`, so QML draws
under the title bar while macOS keeps drawing the close, minimize and zoom buttons.
`platform::installUnifiedTitleBar` attaches an empty unified `NSToolbar`, which makes the title
bar tall enough for a header bar, and returns the height that puts the buttons on the header's
vertical center. The header bars start a system move on drag and zoom on double-click.
In full screen macOS shows a toolbar in an opaque strip of its own, which would cover the top of
the content; the toolbar is hidden for that time.

The sidebar header carries the window buttons on the left and Search on the right, with no
title. The hamburger menu of the GNOME header bar is replaced by the system menu bar
(`qml/AppMenuBar.qml`).

## File operations

`core::FileOperations` turns every request (copy, move, trash, new folder, rename) into a plan of
primitive steps and records the steps that actually ran. Undo executes the inverse of that
record, and the result of the undo is what redo inverts, so both directions share one executor.
Nothing is deleted: removed and replaced items go to the Trash, which is what makes every step
reversible. The one removal is a move to another volume (`rename` fails with `EXDEV`): the item
is copied under a temporary `.macfiles-partial-*` name, renamed into place only when every entry
copied, and only then is the original removed; whatever of it cannot be removed goes to the
Trash. A copy that fails leaves no partial tree. "Inside itself" and "same folder" compare device
and inode, so symlink aliases and letter case do not fool them. Plans with more than one step run on a worker thread; one operation runs at a time.

`FileClipboard` (app layer) puts file URLs on the system clipboard, so copy and paste work with
Finder. "Cut" is remembered inside the app and becomes a move on paste.

In QML, `FileActions.qml` owns the selection, kept by path (`selectedPaths`, with a `Set` for the
delegates, and the Shift anchor and keyboard cursor as paths too), so rows inserted by a
running search do not move it, and is the single entry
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
compared the way a person reads them, through collator sort keys made once per name).

Large folders: both views create items only for the rows in sight and reuse the items scrolled
away (`reuseItems`), so an item takes its data from its row alone. Rows inserted above the rows in
sight (search hits) move the view's `originY` so that what is shown stays put; scrolling limits
and the rubber band's row arithmetic count from `originY`, never from 0 (counting from 0 once
left the view blank at its end). A listing looks the type of
a file up once per extension and keeps the type's description and icon (`FolderEntry.cpp`).
`build/bench_scroll [count]` measures scrolling and relisting a large folder offscreen; on a
busy machine compare runs of one build, not numbers across builds. Relisting still runs on the
GUI thread.

`qml/FileView.qml` holds both views and everything they share; the rubber band is
`qml/RubberBand.qml`, which keeps its start in content coordinates so scrolling during a drag
does not move it. Keyboard, drag and drop and the context menus work on model rows and on a grid of `columns` items per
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

## Packages

A package is a folder that macOS shows and opens as one item: an application, a `.bundle`, an
`.rtfd` document, a Photos library. `core::packageKindOf` decides per extension and remembers
the answer, so a listing asks once per extension whatever its size; the question goes to a
function the app injects (`core::setPackageKindFunction`, set in `registerQmlBackend` to
`platform::isPackageExtension`, which asks the system's type database for a declared type that
conforms to `com.apple.package`). Without it a short list of well-known extensions stands in;
the same list keeps fd out of package contents. Folders without an extension, and the bundle
bit Finder also honors, are not looked at.

In the listing a package is a file in all but its size: `isDir` is false, so a double-click or
File > Open hands it to the default app (`App.openExternally`; an application launches), it is
no drop target, and it sorts with the files, as in Finder. Its picture goes through the
thumbnail path: the `thumbnail` role names it, and `ThumbnailProvider` draws the icon Finder
shows (`platform::fileIcon`, `NSWorkspace iconForFile:`) for a folder instead of decoding an
image; until that has loaded a generic application or package icon stands in. The drag picture
is a grab of the item, so it shows the same icon. "Show Contents" in the context menu
enters it as a folder. Properties name its kind as the type database does ("Application") and
do not count its content as items.

## Path bar

`qml/PathBar.qml` shows `Folder.crumbs` (`core::pathCrumbs`): the folders down to the current
one, starting at "Home" inside the home folder and at "Computer" (the root) elsewhere. A click on
a name goes there. A path wider than the bar shortens its names in their middle, from the left,
down to a minimum width, and scrolls only when that is not enough; the wheel scrolls it sideways.
A click on the empty part of the bar, or Go > Enter Location (Cmd+L), swaps the names for
`qml/LocationEntry.qml`. What is typed goes through `core::resolveLocation` (`~`, relative
paths, file URLs; a file stands for its folder). Names are not completed while typing yet.

The path starts at the innermost known root it lies in: Home, the Trash, a mounted volume, else
"File System" (the root folder).

## Sidebar

Three groups, in upstream's order: places, disks, bookmarks.

- Places come from `core::standardPlaces`; the Trash (`<home>/.Trash`, the folder Finder shows
  for the start-up disk) is the last of them. macOS keeps that folder from apps without Full
  Disk Access; the view then says so and offers to open the privacy settings
  (`qml/EmptyState.qml`). Finder also shows the trashes of other volumes and of iCloud Drive;
  this app does not yet.
- `TrashBin` (app layer) restores and empties. macOS does not tell where a trashed item came
  from, so it remembers that for what this app trashes (`FileOperations::trashed`), in the
  settings, and only those items can be restored; a restore is a move and can be undone. Each
  origin is stored with the item's identity (volume, inode, creation time); an item replaced or
  gone from the Trash is not restorable and its entry is pruned.
  Empty Trash is the one action that deletes: it asks first (`qml/EmptyTrashDialog.qml`) and
  then has Finder do it (`platform::emptyTrashThroughFinder`, which runs `osascript` in the
  background, so the window stays responsive), so the app holds no deleting
  code and the result is Finder's own. macOS asks once whether the app may control Finder
  (`NSAppleEventsUsageDescription` in `packaging/Info.plist.in`). With a home folder other than
  the logged-in user's, as a test instance has, emptying is refused.
- Disks are `Devices` (app layer): "File System" for the root folder, then `core::mountedVolumes`
  (what is mounted under the system's volumes folder), refreshed when that folder changes.
  `platform::isEjectable` and `platform::ejectVolume` decide on and perform Eject; unmounting
  runs off the main thread, and the view leaves the volume first.
- `Bookmarks` (app layer) keeps a list of folders in the settings. Go > Add to Bookmarks (Cmd+D)
  and the context menu of a folder add one; a right-click on its sidebar row removes it.
  Folders dropped on the sidebar's empty part are added too (a drop on a row still goes into
  that row's folder). `qml/SidebarBookmarks.qml` places the rows by hand so that a row can be
  dragged to another place: it follows the pointer, the others slide aside, and the order is
  stored (`Bookmarks::move`) once the released row has settled. The sidebar scrolls by wheel
  only, so a drag there is never a flick.

Hidden files that are shown are drawn at half opacity, as upstream does.

The header bars are also the window's title bar. `qml/components/WindowDragArea.qml` moves and
zooms the window only where no control lies on top of it, because a pointer handler also sees
presses over items above its own.

## Properties

`core::ItemProperties` describes one item or several: name, type, size, parent folder, dates,
what the user may do with it. What folders hold is counted on a worker thread, without
following symbolic links; a new request or a closed dialog stops a count that is still running.
`qml/PropertiesDialog.qml` shows it for the selection, or for the current folder when nothing
is selected (File > Properties, Cmd+I, and both context menus). It is read-only so far.

## Search

A port of upstream's search design with a different walker and matcher. While the search entry
holds text or a filter is set, `core::FolderModel` lists search hits instead of the folder
(`searchActive`). It matches the folder's own items at once, like upstream's model provider,
and 500 ms after typing pauses `core::SearchEngine` walks the subfolders, like upstream's
crawler. Hits arrive in batches every 250 ms, sorted on the worker, and are inserted at their
place by relevance, a run of rows at a time (`FolderEntry` is relocatable, so a run costs one
memmove), so the view keeps its items. Opening a folder or closing the entry ends
the search with its filters.

- Walking: fd (MIT/Apache-2.0), fetched at build time by `scripts/fetch-fd.sh` (pinned version
  and SHA-256) and shipped as `Contents/MacOS/fd` with its licences under `Resources/licenses/fd`.
  It runs with `--no-ignore --no-follow`, hidden files only when they are shown, and never
  enters package contents (`.app` and alike). Its output is decoded as Qt decodes file names
  (NFC), so paths compare equal to listed ones. A faster walker can replace it behind
  `SearchEngine` later.
- Matching (`core::NameMatcher`): every word of the query must appear in the name. Both are
  folded first: accents removed, case folded, and "đ", "ł", "ø" written as their base letters,
  which upstream does not do. The rank keeps upstream's range but rewards where a word is found:
  the whole name, the start of the name, the start of a later word (after a separator, a
  camelCase capital or a digit), inside a word.
- Relevance (`core::SearchMatcher`): upstream's sum of proximity (by depth), recency (for
  files in subfolders) and ten times the name's rank.
- Filters: upstream's file types (several at once, grouped by type and its parent types) and
  a period (Today to Past Year) for the date modified, used or created. The popover is
  `qml/SearchFilters.qml`; no custom date range and no content search yet.

In the list view a hit below the searched folder names the folder that holds it under its
name (`location` role), as upstream; the grid shows no path, as upstream.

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

The UI font is Adwaita Sans, bundled (`assets/fonts`) and made the application's default font
by `theme::installUiFont` before the UI loads; components do not name a font family.

## Folder access and signing

macOS keeps Files and Folders grants and Full Disk Access per code signature, so every build is
signed with one identity (`scripts/sign-bundle.sh`, run by the `sign_app` target after each
build; identity from the CMake option `MACFILES_SIGN_IDENTITY`, see README). `package_app`
(`scripts/package.sh`) adds Qt with macdeployqt, signs and verifies a copy and makes a disk image.

Full Disk Access cannot be requested. `platform::hasFullDiskAccess` reads the system's privacy
database (`/Library/Application Support/com.apple.TCC/TCC.db`): it is readable by everyone by
its file permissions, exists on every Mac since 10.14, and only the Full Disk Access protection
refuses it (`EPERM`); opening it asks the user nothing. Safari's data folder and a system app's
container are fallbacks; when none exists the answer is "granted", so the app never nags about
what it cannot confirm. `DiskAccess` (app layer, QML singleton) holds the answer, checks again
on request and when the app becomes active, opens System Settings at Privacy & Security ▸ Full
Disk Access (`platform::openFullDiskAccessSettings`), and remembers whether the guide is wanted
at start. `qml/FullDiskAccessDialog.qml` is offered once a run when access is missing;
`qml/FullDiskAccessGuide.qml` is its body, shared with the Settings window. Tests replace the
check and the opener.

## Icons

Unmodified upstream SVGs in `assets/icons` (sources and licences in its README).
`qml/components/Icon.qml` tints symbolic icons at runtime and draws full-color icons as they are.
Every icon, symbolic or not, is one lookup by freedesktop name: `image://icon/<kind>/<theme
key>/<name>` (`IconProvider`). The key names the icon theme and the reload generation
(`IconThemes`), so a theme change or a reload changes every icon URL and the views fetch their
icons again; the QML image cache does the rest. `core::IconThemeLibrary` finds the file in an
installed freedesktop theme (`~/.macfiles/icons`, see `docs/THEMES.md`) and caches the answer
until the next reload; a name no theme has comes from the bundled set.
Full-color SVGs are rasterized by AppKit (`platform::renderSvg`): Qt's SVG renderer paints a
black box behind icons that use masks, as several Adwaita icons do. Symbolic SVGs that contain a
mask take the same path; the others stay with Qt, because AppKit draws nothing of GTK's
"grappa" icons. PNG icons are scaled by Qt. Upstream moved its folder-search icon to grappa
strokes that only GTK draws, so the last plain version is used.

## Tests

`tests/` holds Qt Test cases. `tst_theme`, `tst_gnome_import`, `tst_icontheme`, `tst_fileops`, `tst_folder`, `tst_access` and `tst_search` cover C++ logic (`tst_search` and the
search case of `tst_ui_search` run the fd the build fetched); `tst_ui`
and `tst_views` load the real QML on the offscreen platform (`tests/UiHarness.h`) and drive it
with mouse and key events, so no window appears. The UI cases are split by area and share one fixture (`tests/UiCase.h`):
`tst_ui` (selection, keyboard, drops), `tst_ui_dialogs` (dialogs, menus, Properties, toast), `tst_ui_navigation`
(path bar, sidebar, bookmarks), `tst_ui_search` (search, filters, hits arriving) and `tst_ui_settings` (icon theme picker, GNOME theme import, with a stand-in for the Open panel). All of them use temporary directories and never touch the real `~/.macfiles`, the Trash
or the user's clipboard.

`tests/bench_scroll.cpp` is a benchmark, not a test: it is built but not run by `ctest`.

The QML module is generated in `<build>/qml/MacFiles`. A `qmldir` next to a test binary would be
found before the module in the resources, so the module is kept out of the executables' folder. `cmake --build build --target macfiles_ui_qmllint` lints the QML.

A test instance of the app is started with its own `HOME` and with `MACFILES_SETTINGS` naming a
settings file: macOS stores preferences per user, not under `HOME`, so without it the instance
would read and change the user's own settings.
