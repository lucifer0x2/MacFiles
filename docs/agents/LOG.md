# Agent log

### Project bootstrap — 2026-12-01

- Decision: rewrite in C++20/Qt 6/QML (not a source port); macOS wins for window buttons, menu bar, shortcuts.
- Result: app shell, theme system with user themes in `~/.nautilus/themes` (same-name override), Settings window, upstream icons in `assets/icons`. `tst_theme` passes; UI checked in the running app in a dark custom theme and an overridden light theme.
- Open: theme cross-fade and hover animations were not observed frame by frame.

### File operations and selection — 2026-12-01

- Decision: operations are plans of primitive steps; undo and redo run the inverse of what was recorded. Nothing is deleted, removed and replaced items go to the Trash.
- Decision: Cut, Copy, Paste and Select All menu items use `NoRole`; with the default role macOS treats them as text-editing commands and the QML handlers never run.
- Result: `tst_fileops` passes with a fake Trash. In the running app: copy and paste, New Folder, Move to Trash and its undo were checked against the disk.
- Open: rename dialog, cut and paste, conflict dialog, context menus, Shift/Cmd selection and keyboard navigation were not exercised in the running app.

### Drag and drop, rubber band, context menus — 2026-12-01

- Fixed: a row stayed highlighted after opening a folder (stale `ItemSelectionModel` indexes). Selection is now a plain row list owned by `FileActions`.
- Fixed: Cmd-click and Shift-click ignored the modifier (read from the event point, which has none). Found by `tst_ui`.
- Decision: the QML module moved into the static library `nautilus_ui` so `tst_ui` can load the real UI offscreen. Synthetic pointer input against the on-screen app was unreliable.
- Result: `tst_ui` covers click/Cmd/Shift selection, rubber band, arrow keys, selection after navigation and refresh, and a drop from another app.
- Open: starting a real drag (`Drag.Automatic`) and the context-menu icons were not seen in the running app.

### Drag image and refresh delay — 2026-12-01

- Fixed: the list waited for the file-system watcher after an operation; it now refreshes when the operation ends.
- Fixed: the drag image was drawn at device-pixel size with its corner on the pointer. Drags start in C++ with the right pixel ratio and the grab point as hot spot.
- Open: the drag image and its slide-back were not seen in the running app by an agent; the user reported the problem and has to confirm the fix.

### Drag image at half size — 2026-12-01

- Fixed: the drag picture was painted through the grab's own pixel ratio and filled a quarter of the image. `makeDragPixmap` now copies pixel for pixel; `tst_ui` checks size and coverage.
- Fixed: the rubber band also appeared when a drag started on a row, and a dragged folder highlighted itself as a drop target.

### Dragged row stayed dim after release — 2026-12-01

- Fixed: `App.dragging` followed the drag session, which returns only after the slide-back animation. It now ends when the mouse button is released (polled through AppKit during the drag).
- Open: a new drag cannot start until the previous session has returned; not seen in the running app by an agent.

### Native drag session — 2026-12-01

- Decision: file drags use `NSDraggingSession` directly. `QDrag::exec` blocked the next drag until the slide-back of a refused drop had finished.
- Result: in the running app, a refused drop followed at once by a second drag onto a folder moved the file (checked on disk).
- Note: `open build/Nautilus.app` reactivates an instance that is already running; a rebuilt binary needs the old instance quit first, or `open -n`.
- Open: the drag picture and its slide-back were not seen in flight by an agent.

### Phantom drop after a drag, themed context menu — 2026-12-01

- Fixed: after a native drag Qt's view kept the left button as held; the next right-click became a rubber band over every row plus a second drag that dropped at once. The swallowed mouse-up is now passed on, and a drag does not start without a held button.
- Fixed: dropped folder paths ended in a slash, so the drop was not recognized as the app's own and every folder counted as a conflict with the destination. Paths are normalized in the UI layer and again in `core`.
- Decision: the context menu is a themed `PopoverMenu`; native menus opened through Qt.labs.platform show no icons on macOS.
- Result: in the running app, four drags in quick succession behaved (two refused, two moved, checked on disk) and a right-click right after a drag selected one row and opened the menu with icons.

### Dialog closed on clicks inside — 2026-12-01

- Fixed: the scrim used a TapHandler, which also fired for clicks on the card above it. Scrim and card now use MouseAreas; `tst_ui` covers clicks on the card, in the field and outside.
- Added: I-beam cursor over the name field and the search field.

### Views (roadmap group 3) — 2026-12-01

- Result: grid view (default) and list view with column titles, zoom levels and icon sizes of upstream, sorting by name, size, date and type, hidden files, Adwaita icons per file type, thumbnails for image files. Covered by `tst_folder` and `tst_views`.
- Decision: full-color icons are drawn by AppKit, not Qt SVG, which paints a black box behind icons with masks.
- Decision: icons per type come from a table in `core`; Qt's type database on macOS has no generic icon names.
- Decision: a test instance takes `NAUTILUS_SETTINGS=<file>`; preferences are per user on macOS, and an instance with only its own `HOME` changed the real ones.
- Checked in the running app: grid, list, the view options menu, hidden files, sort by size. Not checked there: the View menu of the menu bar and its shortcuts (menu commands sent through accessibility had no effect, for old items too); `tst_views` triggers those items instead. Dark theme not looked at for the new views.
- Open: thumbnails for PDFs and videos; zoom by pinch or Cmd-scroll; `qml/FileView.qml` is 314 lines.

### Square grid tile, one-line names — 2026-12-02

- Changed: the tile behind a grid cell (hover, selection, drop target) is a square of icon size + 44, centered in the cell; the grid pitch follows it. A name takes one line and is elided in the middle, so the extension stays visible.
- Result: `tst_views` checks the square, the single line and that the name stays inside the tile. Seen in the running app in Adwaita Light and Adwaita Dark with long names selected.

### Path bar overflow, double click on header buttons — 2026-12-02

- Fixed: a path wider than the bar ran to the bar's right edge and cut the current folder. As upstream, the path stays scrolled to its end inside the bar's padding; all segments are shown, the start is cut off.
- Fixed: a double click or a drag on a header button also zoomed or moved the window, because pointer handlers see presses over items above theirs. `WindowDragArea` acts only where no control lies on top; both headers use it.
- Result: `tst_ui` covers both. In the running app a double click on the view toggle left the window frame as it was and one on the empty strip zoomed it; the long path ended on the current folder.

### Path bar: ellipsis first, then scrolling — 2026-12-02

- Decision (user): a path wider than the bar shortens its names with an ellipsis in their middle, from the left, one name down to the minimum before the next gives up room; only when all are at the minimum does the line scroll. The wheel's up and down scroll it sideways; a new path rests at its end.
- Result: `qml/PathBar.qml` holds the path; `tst_ui` covers the order of shortening, the wheel and the reset. Seen in the running app in Adwaita Dark, with a wheel scroll bringing the start into view.

### Navigation (roadmap group 4): path bar — 2026-12-02

- Changed (user): a shortened path name keeps at least 64 points.
- Result: path names are buttons; the path starts at "Home" or "Computer"; a click on the empty part of the bar or Go > Enter Location (Cmd+L) opens a text field for a typed location, and a location that does not exist shows a toast. Covered by `tst_folder` and `tst_ui`.
- Decision: the root is named "File System" (user's word, 2026-12-02; first "Computer").
- Checked in the running app: typing a location, a click on a name (light), the entry and the toast (dark). Not seen there: hover feedback on names, the Cmd+L shortcut from the keyboard.
- Open in group 4: completion while typing; see the next entry for the rest.

### Navigation (roadmap group 4): sidebar — 2026-12-02

- Result: hidden files that are shown are dimmed. The sidebar has three groups: places with the Trash, disks (File System and mounted volumes, with Eject), bookmarks (Cmd+D, a folder's context menu; removed from the row's context menu). The path bar starts at the Trash or the volume a folder is in. Covered by `tst_folder` and `tst_ui` (fake volumes and a fake eject).
- Found: the `QFileInfo` objects of a directory listing do not report dot files as hidden; `FolderModel` works the flag out itself.
- Found: volumes mounted as not browsable are not listed by Qt, as in Finder.
- Checked in the running app with a synthetic home and a small disk image made for it: dimming, the groups, a volume appearing on mount, Eject (the mount point was gone afterwards), the Trash (light); dimming and the bookmark menu (dark).
- Not checked: the real Trash, which macOS may keep from an app without Full Disk Access; adding a bookmark from the menu bar and the context menu in the running app (the tests add through the object).
- Open in group 4: tabs, multiple windows, Recent, Starred, network, trashes of other volumes, reordering and renaming bookmarks.

### Trash: same as Finder, restore, empty — 2026-12-02

- Found: the app's Trash is Finder's folder, but macOS refuses to list it without Full Disk Access, so the view was empty where Finder showed items. The view now explains this and opens the privacy settings.
- Decision (user): Empty Trash is allowed although it deletes. It asks first and is carried out by Finder; the app has no deleting code. AGENTS.md records the exception.
- Result: Restore from Trash for items this app trashed (origins kept in the settings), Empty Trash from the Trash's sidebar menu and the view's background menu, Add to/Remove from Bookmarks in the background menu. Covered by the new `tst_trash` and by `tst_ui` (fake emptying).
- Checked in the running app (dark, synthetic home): the locked-Trash message with its button, the Empty Trash dialog (cancelled), Cmd+D adding a bookmark.
- Not checked, on purpose: emptying for real and anything in the user's real Trash, including reading it with Full Disk Access granted and restoring from it. A test instance trashes into the real Trash, so nothing was trashed there either.
- Open: Finder's consent prompt and the wait while Finder empties block the window; trashes of other volumes and iCloud Drive are not shown; no Put Back for items trashed by other apps.

### Full-screen band, header line, sidebar width, name weight — 2026-12-02

- Fixed (user report): in full screen an opaque strip covered the top of the window. macOS gives the toolbar a strip of its own there, over content drawn under the title bar; the toolbar is now hidden while the window is full screen.
- Changed (user): no line under the content header; file and folder names use the medium weight (`Theme.nameWeight`); the sidebar's right edge can be dragged from 48 points (icons only) to 50 past the default, and the width is remembered. Narrower than the window buttons, the content header starts after them and the sidebar's Search button and the Eject buttons are hidden.
- Result: `tst_ui` covers the drag and its limits. Seen in the running app (light): the sidebar at its minimum, the header without its line, the heavier names.
- Open: the full-screen fix was not seen by an agent (full screen takes over the user's display); the user has to confirm it. Dragging the edge in the running app and the dark theme were not looked at for this change.

### Sidebar: full or icons only — 2026-12-02

- Changed (user): the sidebar has two states. Full: from just wide enough for the window buttons and Search up to 50 past the default. Dragged below that it snaps to icons only, where the window buttons and Search form a strip of their own in the header bar's color and the content header starts after it. This replaces the continuous minimum of the entry above.
- Result: `tst_ui` covers the snap, the strip and the way back. Seen in the running app: icons only (light), the smallest full width (dark).
- Open: dragging the edge with the pointer was not done in the running app; full screen still awaits the user's word.

### Header line while scrolled, compact sidebar spacing — 2026-12-02

- Corrected (user): upstream does draw a line under the header, but only while the view is scrolled away from its top. `ContentHeader.raised` follows `FileView.scrolled`.
- Changed (user): in the icons-only sidebar a line parts the icons from the header strip, and the icons start a little lower.
- Result: `tst_views` covers the line appearing and going. Seen in the running app (light): the line with the view scrolled, none at the top, the compact sidebar's line and spacing. Dark theme not looked at.

### Header line gap, Properties — 2026-12-02

- Confirmed by the user: the full-screen strip is gone.
- Fixed (user report): with the icons-only sidebar and the view scrolled, the header line had a gap over the strip of window buttons and Search, and the sidebar's own line sat one point lower. The sidebar's line is level with the header's and runs under the whole strip while the view is scrolled.
- Fixed, found on the way: dialogs were drawn under the sidebar since it was raised for its compact header, so the scrim left the sidebar undimmed. Dialogs are raised above it.
- Result (user request): Properties for the selection or the current folder (`core::ItemProperties`, `qml/PropertiesDialog.qml`; Cmd+I, File menu, context menus). Covered by `tst_folder` and `tst_ui`. Seen in the running app: a folder with its content counted (light), a file (dark), the continuous line.
- Open: Properties is read-only (no permission changes, no volume usage, no rename in place) and a card in the window where upstream opens a window of its own; several dialogs cannot be open at once.

### Properties icon, sidebar weight, bookmark drag and drop — 2026-12-02

- Changed (user): the Properties menu entry has its Adwaita icon; sidebar labels use the same medium weight as file names.
- Result (user request): folders dropped on the sidebar's empty part become bookmarks, with a "New bookmark" row while they hover; bookmark rows are dragged to reorder, the held row following the pointer and the others sliding aside (user: the first version, which only swapped rows, was too plain). Covered by `tst_ui`.
- Found: a sidebar row is given its place one frame after it is created; a test that presses at once misses it. This cost a long search for an app bug that was not there.
- Checked in the running app: a bookmark dragged one place down ended there. Not seen by an agent: the motion itself, and a folder dragged from the view onto the sidebar (a synthetic drag starts the native drag session but its drop is not delivered); the user has to try both.

### Search (roadmap group 5) — 2026-12-02

- Research (user question): upstream's architecture and relevance are worth keeping; its matcher is plain substring with half-done accent folding (#2264) and its crawl is sequential. Alternatives compared: fzf/fzy/nucleo/frizbee scoring, getattrlistbulk/fts/parallel walkers, Everything-style indexes, Spotlight (still excluded).
- Decision (user): walk with fd for now, fetched at build time from its GitHub release and shipped in the bundle; a walker of our own may replace it later. Names are matched in C++ (`NameMatcher`): accent and "đ" folding, word-start ranking.
- Result: recursive search with upstream relevance, type and period filters (`qml/SearchFilters.qml`), the hit's folder under its name in the list view, "Searching…" bar, "No Results Found". Covered by the new `tst_search` and a `tst_ui` case.
- Found: fd prints names as stored (NFD); Qt lists them as NFC, so fd's output goes through `QFile::decodeName`. Qt Quick maps AXPress on a check box to its toggle action. `MultiEffect` colorization drops the alpha of its color, so dim icons were drawn at full strength. AppKit draws nothing of GTK "grappa" SVGs, and upstream's current folder-search icon only draws in GTK.
- Checked in the running app (synthetic home): hits by relevance with their folders, package contents skipped, filter popover and date drop-down (light); accent-insensitive hit, active filters, no-results page (dark).
- Open: no Stop button or custom date range; column sorting is ignored while searching; speed on a large real tree not measured; the fd fetch needs network on the first build.

### Search cancellation, large-folder speed — 2026-12-02

- Confirmed (user question): fd runs on a worker thread; a new query stops the previous walk (fd killed, its late batches dropped). Now covered by `tst_search` with a slow fake walker; typing within the 500 ms delay never starts the earlier walk.
- Found (measured with the new `bench_scroll`, 20,000 items): the views already build only visible rows, and wheel steps cost well under a frame; real-app frame timing (`QSG_RENDER_TIMING`) showed 16 ms frames while scrolling. The cost was relisting on the GUI thread, 1.2 s per change: type lookup per name, type descriptions and collator compares dominated.
- Result: types, descriptions and icons cached per extension or type, sort by collator keys (4x faster sort), item reuse in both views (page-sized steps about 40% cheaper). Relisting 20,000 items now takes about 0.25 s. `tst_views` checks reused items show their own row.
- Open: relisting still blocks the GUI thread; a mouse wheel scrolls in 60-point jumps without animation; thumbnails of real photos were not part of the measurement.

### Scrolling while search hits arrive — 2026-12-02

- Reported (user, with a recording): in a large search the view hitched while scrolling and went blank at its end.
- Found: hits inserted above the rows in sight move the view's `originY`; `FileView.scrollBy` clamped to `[0, contentHeight - height]`, so the view ended past its content. The hitch was `FolderModel::addHits` inserting hits one by one with an element-wise move of the list's tail (about a tenth of the main thread during a 50,000-hit search).
- Result: scrolling, the scrolled flag, scroll restore and rubber-band rows count from `originY`; hit batches are sorted on the worker and inserted a run at a time into a relocatable `FolderEntry` list (main-thread share down about tenfold, measured with `sample`). `tst_ui` covers reaching both ends while more relevant hits arrive.
- Open: Qt sometimes warns `DelegateModel::cancel: index out range` when a search is cleared while an item is still being built ahead of the view; no visible effect found.

### Project review with the Qt agent skills — 2026-12-02

- Assignment (user): review the whole project with the Qt skills (`qt-cpp-review`, `qt-qml-review`, `qt-cmake-project`), installed locally and untracked. Six read-only reviewers: src/core, app layer and platform, three QML shards, CMake and tests. No code changed.
- Confirmed against the source (main session): selection kept as row numbers goes stale when search hits are inserted (`FileActions.qml`, `FolderModel::addHits`); `fs::movePath` falls back to copy plus permanent removal on any rename failure, against the never-delete rule; `fs::isInside` compares strings only (symlink aliases); copied symlinks become absolute; stale `build/Nautilus/qmldir` shadows the module because `qt_add_qml_module` has no output directory; `tst_fileops::init` removes `m_dir.path()` without `isValid()`; `tst_trash` calls the real Empty Trash path, guarded only by the check under test; Empty Trash runs AppleScript on the GUI thread; `Devices::eject` posts to a raw `this` from a pool thread.
- Open: the fixes, in that order of risk; the full finding list is in the session report, not in the repository.

### Fixes from the Qt skills review — 2026-12-02

- Decision (user): a move to another volume removes the original only after a complete copy (recorded in `AGENTS.md`); cancel and byte progress for long copies are a later feature (`docs/ROADMAP.md`, group 1 note).
- Result: every confirmed finding fixed by subagents in three waves (core file operations, types and icons, Trash/eject, CMake and the `check_layers` test, selection by path and `RubberBand.qml`, menus/dialogs, tokens and components, declarative QML types in `src/QmlTypes.*`, `tst_ui` split by area). Added on request: image width and height in Properties (`platform::imagePixelSize`, ImageIO header only). Found while checking the app: sidebar places used `QStandardPaths`, which ignores `HOME` on macOS, so a test instance listed the real folders; places now come from the given home.
- Checked: `cmake --build build && ctest --test-dir build`, 11/11 passed three times; running app (synthetic home): Properties of a HEIC shows its size, menus off behind a dialog, Settings and main window in light and dark.
- Open: HEIC files get no thumbnail; `core::FileIcons` special-folder icons still use `QStandardPaths`; toast hover and rubber band not looked at in the app; real Finder emptying (osascript) and a real cross-volume move not exercised; qmllint still reports 32 older warnings (nested-component ids, `Flickable`-typed properties).
- Roadmap (user ideas, feasibility in `docs/ROADMAP.md`): 9 folder access, 10 Open With and Terminal, 11 Preview, 12 theming (colors and icons, no GTK CSS), 13 Liquid Glass (spike first).

### Rename to MacFiles, README, first push — 2026-12-02

- Decision (user): the product is now MacFiles; repository `github.com/lucifer0x2/MacFiles`.
- Result: bundle, executable, QML module (`MacFiles`), libraries (`macfiles_*`), bundle id, settings (`MACFILES_SETTINGS`, `~/.macfiles/themes`) and docs renamed; references to upstream Nautilus and upstream icon names kept. On first start MacFiles copies the old app's settings and user themes once (`src/main.cpp`). New README with screenshots of made-up files (`docs/images/`).
- Open: the Settings window's title bar stays light in a dark theme; the "Automatic" card's dark half blends into a dark card.

### Roadmap groups 7, 8, 9, 12 — 2026-12-02

- Assignment (user): subagents build groups 7, 8+9 and 12 in parallel worktrees; the main session only checks, merges into `feat/roadmap-7-8-9-12` (not `main`, not pushed) and has a Qt-skills review run at the end.
- Decisions (user): the package menu item is "Show Contents"; translations dropped entirely; `typeof.net` allowed in `check-public-content.sh` for the Adwaita fonts licence; non-English test fixtures removed (CONTRIBUTING: English only); a test file name changed from a private product name to `walk_`.
- Result: 7 packages as single items (`core::setPackageKindFunction`, UTType); 8 Adwaita Sans 51.0, Nautilus app icon (`scripts/make-app-icon.sh`), `MACFILES_SIGN_IDENTITY` + `sign_app`, `package_app` dmg with licence notices; 9 `DiskAccess` with a Full Disk Access guide; 12 GNOME CSS import, freedesktop icon themes in `~/.macfiles/icons`, icon picker, theme format 2. Each checked by its subagent in a test instance, light and dark.
- Checked (main session): `cmake --build build && ctest --test-dir build`, 15/15 passed on the merged branch.
- Open: notarization; drop onto apps; icon theme archives, `.symbolic.png`/XPM, shortened-name fallback; on macOS 26 the system puts the Nautilus icon on a grey tile. A stale `build/` from the old name broke QML after the Qt 6.12.1 upgrade; a fresh build directory avoids it.

### Review findings on groups 7, 8, 9, 12 — 2026-12-02

- Assignment (main session): fix nine verified review findings on `feat/roadmap-7-8-9-12`.
- Result: GNOME CSS resolver memoises names and bounds nesting (128) and expression length (2048); imported names always fit 64 characters and a failed second file is reported as a partial import; packages in a multi-selection count as one item; `sign-bundle.sh` resolves a SHA-1 identity; `fileIcon` renders through Core Graphics (Main Thread Checker silent before and after; output matched pixel for pixel).
- Checked: `cmake --build build && ctest --test-dir build`, 15/15 passed.
