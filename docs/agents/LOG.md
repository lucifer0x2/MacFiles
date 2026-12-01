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
