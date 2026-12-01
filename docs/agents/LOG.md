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
