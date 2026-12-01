# Agent log

### Project bootstrap — 2026-12-01

- Decision: rewrite in C++20/Qt 6/QML (not a source port); macOS wins for window buttons, menu bar, shortcuts.
- Result: app shell, theme system with user themes in `~/.nautilus/themes` (same-name override), Settings window, upstream icons in `assets/icons`. `tst_theme` passes; UI checked in the running app in a dark custom theme and an overridden light theme.
- Open: theme cross-fade and hover animations were not observed frame by frame.
