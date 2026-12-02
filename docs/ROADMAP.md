# Roadmap

Feature groups in the order they are built. Upstream Nautilus is the reference for each item.
Update the status column when a group changes state; details of finished work belong in git
history and the docs, not here.

| # | Group | Items | Status |
| --- | --- | --- | --- |
| 1 | File operations | Open with the default app, copy/cut/paste, rename, move to Trash, new folder, undo/redo, conflict dialog, progress | Done, except progress within a single large item |
| 2 | Selection and interaction | Multiple selection (Shift/Cmd, rubber band), context menus, drag and drop, keyboard navigation | Done, except auto-scroll while dragging near an edge |
| 3 | Views | Grid view, thumbnails, zoom, column sorting, hidden files, icons per file type | Done, except thumbnails for anything but images, and zoom by pinch or Cmd-scroll |
| 4 | Navigation | Clickable path bar and typed locations, tabs, multiple windows, Recent, Starred, Trash, volumes and network, bookmarks | In progress. Done: clickable path bar, typed locations, Trash (browse, restore of own items, empty), File System, volumes with eject, bookmarks. Left: tabs, multiple windows, Recent, Starred, network |
| 5 | Search | Port of the upstream search engine (query, hit ranking, `simple` and `model` providers): recursive search, filters by date and type. No Spotlight. | Not started |
| 6 | Other | Properties window, Open With, compress/extract, batch rename, Quick Look | In progress: Properties shows type, size, contents, parent folder, dates and access; changing permissions and volume usage are left |
| 7 | macOS adaptation | Bundles (`.app` and other packages) show their own icon, open on double-click, and offer "Show Package Contents" in the context menu; further Finder conventions found along the way | Not started |
| 8 | Polish | Adwaita Sans font, translations, app icon, signed `.app` packaging | Not started |

## Notes per group

- **1–2** are built together: operations need selection and a context menu to be usable.
- **5** is a derivative of upstream GPL code (`src/nautilus-search-engine*.c`, `nautilus-query.c`,
  `nautilus-search-hit.c`). Content search upstream depends on LocalSearch, which does not exist
  on macOS; a content provider is out of scope until someone designs an index.
- **7** covers behavior that differs from Linux because of the platform, not styling. Until it
  is done a bundle behaves like a plain folder.
