# Roadmap

Feature groups in the order they are built. Upstream Nautilus is the reference for each item.
Update the status column when a group changes state; details of finished work belong in git
history and the docs, not here.

| # | Group | Items | Status |
| --- | --- | --- | --- |
| 1 | File operations | Open with the default app, copy/cut/paste, rename, move to Trash, new folder, undo/redo, conflict dialog, progress | Done, except progress within a single large item and cancelling a running operation |
| 2 | Selection and interaction | Multiple selection (Shift/Cmd, rubber band), context menus, drag and drop, keyboard navigation | Done, except auto-scroll while dragging near an edge |
| 3 | Views | Grid view, thumbnails, zoom, column sorting, hidden files, icons per file type | Done, except thumbnails for anything but images, and zoom by pinch or Cmd-scroll |
| 4 | Navigation | Clickable path bar and typed locations, tabs, multiple windows, Recent, Starred, Trash, volumes and network, bookmarks | In progress. Done: clickable path bar, typed locations, Trash (browse, restore of own items, empty), File System, volumes with eject, bookmarks. Left: tabs, multiple windows, Recent, Starred, network |
| 5 | Search | Upstream's search design (query, hit ranking, current-folder and recursive providers): recursive search, filters by date and type. No Spotlight. | In progress. Done: recursive search with fd as the walker, accent-insensitive matching with word-start ranking, upstream relevance, type and period filters, folder under each hit in the list view. Left: custom date range, a Stop button on the searching bar, sorting hits by a column, a faster walker of our own |
| 6 | Other | Properties window, compress/extract, batch rename | In progress: Properties shows type, size, contents, parent folder, dates and access; changing permissions and volume usage are left |
| 7 | macOS adaptation | Bundles (`.app` and other packages) show their own icon, open on double-click, and offer "Show Contents" in the context menu; further Finder conventions found along the way | Done: packages show their own icon, open with the default app, "Show Contents", Finder kind in Properties. Left: dropping files onto an app, other Finder conventions listed in the note |
| 8 | Polish | Adwaita Sans font, app icon, signed `.app` packaging; translations dropped (user, 2026-12-02) | Done: Adwaita Sans, Nautilus app icon, signed `.app` and disk image (`package_app`) with licence notices. Left: notarization, which needs an Apple Developer ID |
| 9 | Folder access | Builds signed with a stable identity so macOS keeps granted folder access; Full Disk Access asked once, with a check and a guide page | Done: every build signed with one identity (`MACFILES_SIGN_IDENTITY`, local self-signed by default); Full Disk Access check with a guide at start and in Settings |
| 10 | Open With and Terminal | Open With list and chooser, "always open with" (default app per type), Open in Terminal with a chosen terminal app, a Settings page for both | Not started |
| 11 | Preview | Space bar preview inside the window: fast stepping through large image batches, video and audio, PDF, text; Quick Look for everything else | Not started |
| 12 | Theming | Import GNOME (libadwaita) color themes, freedesktop icon themes, an icon theme picker next to the color theme; colors and icons only, no GTK CSS (user, 2026-12-02) | Done: GNOME color theme import, freedesktop icon themes with Adwaita fallback, icon theme picker, theme format 2 (`iconTheme`). Left: theme archives, `.symbolic.png`/XPM icons, GTK shortened-name fallback |
| 13 | Liquid Glass | macOS 26+ glass material for the sidebar and header bar, switched on and off in Settings | Not started; needs a spike first |

## Notes per group

- **1–2** are built together: operations need selection and a context menu to be usable.
- **5** follows upstream GPL code (`src/nautilus-search-engine*.c`, `nautilus-query.c`,
  `nautilus-search-hit.c`) for its design and relevance; walking is done by fd and names are
  matched by our own `NameMatcher` (see `docs/ARCHITECTURE.md`, Search). Content search upstream depends on LocalSearch, which does not exist
  on macOS; a content provider is out of scope until someone designs an index.
- **7** covers behavior that differs from Linux because of the platform, not styling. Packages
  are done (see `docs/ARCHITECTURE.md`, Packages). Left for later: a drop on an application
  opens the files with it; packages known only by the bundle bit (no extension); the trashes of
  other volumes; Finder Kind for other files (Qt's type names are used); Get Info size of a
  package counted as Finder does (allocated size).
- **1, cancel**: `QFile::copy` cannot stop inside a file, so a cross-volume move of a large
  file cannot be cancelled and its progress stays at 0 until it ends. Plan: copy in chunks (or
  `copyfile(3)` with its progress callback, behind a function the platform layer injects, like
  the Trash), check a cancel flag per chunk, report bytes; the copy already goes to a temporary
  name, so cancelling only removes that. A Cancel button on the progress bar.
- **8** Adwaita Sans 51.0 is bundled and is the app's default font; the app icon is upstream
  Nautilus's, converted by `scripts/make-app-icon.sh`; `package_app` makes a signed,
  self-contained app and disk image with the licence notices of bundled assets. Translations
  were dropped (user, 2026-12-02). Left: notarization needs an Apple Developer ID (README,
  Signing).
- **9** (feasibility: high, small; can go before 4–8). The repeated prompts for Desktop,
  Documents, Downloads and volumes are macOS's Files and Folders protection. Grants belong to
  the app's code signature; a build signed ad hoc is a new app every time and loses
  them. Sign each build with one stable identity (an Apple Development certificate, or a local
  self-signed code-signing certificate) and grants survive rebuilds. "Ask once" means Full Disk
  Access: no API can request it, so the app checks for it (reading a protected path) and opens
  System Settings at Privacy & Security ▸ Full Disk Access with a short guide, as other file
  managers do. Without it the per-folder prompts stay.
  Built: `sign_app` signs every build with `MACFILES_SIGN_IDENTITY` (a local self-signed
  identity by default, `scripts/create-signing-identity.sh`), and `DiskAccess` with its guide
  covers Full Disk Access (see `docs/ARCHITECTURE.md`, Folder access and signing).
- **10** (feasibility: high, medium). `NSWorkspace` gives the apps that can open a file
  (`URLsForApplicationsToOpenURL:`), the default one, opening with a chosen app, and changing
  the default per type (`setDefaultApplicationAtURL:toOpenContentTypeOfFileAtURL:`, macOS 12+).
  Rules: offer only apps LaunchServices lists, never run a file directly, leave Gatekeeper and
  quarantine to the system, confirm a default change and list changed defaults in Settings so
  they can be reverted. Open in Terminal opens the folder in the chosen terminal; each terminal
  app needs its own launch recipe (Terminal and iTerm2 accept a folder, others may need
  arguments). Upstream reference: the Open With dialog and the terminal extension.
- **11** (feasibility: high for images, PDF and text; medium for video; other types only
  through Quick Look). Upstream's equivalent is Sushi. Images are decoded downsampled to the
  screen size with ImageIO (`CGImageSourceCreateThumbnailAtIndex` with a max pixel size) on
  worker threads, with the next and previous items prefetched and a memory-bounded cache; that is
  what keeps a batch of 4K or RAW photos smooth. Video and audio through AVFoundation or Qt
  Multimedia, PDF through PDFKit or Qt PDF, text and Markdown in QML. Anything else opens in the
  system Quick Look panel (`QLPreviewPanel`), which any app may host. Thumbnails for non-image
  types (group 3) can share the work through `QLThumbnailGenerator`.
- **12** (feasibility: high for colors and icons; GTK widget CSS cannot be used). Themes for
  libadwaita apps are mostly `@define-color` overrides of Adwaita's named colors in
  `gtk-4.0/gtk.css`, and our color tokens are those names; an importer (in the app, "Import
  GNOME Theme…", or a small tool, not Python) maps them to a theme file and drops rules it cannot
  use. Icon themes follow the freedesktop Icon Theme spec (`index.theme`, inheritance, sized and
  scalable folders); icons are already looked up by freedesktop name, so a loader for themes in
  `~/.macfiles/icons/` with fallback to the bundled Adwaita icons fits. Users install third-party
  themes themselves; the app ships only Adwaita. Naming an icon theme in a theme file is a
  format change (see the Theme file rule in `AGENTS.md`).
  Done (2026-12-02): the importer (`src/theme/GnomeThemeImporter.*`), the icon theme loader
  (`src/core/IconTheme.*`), the picker in Settings and `iconTheme` in theme format 2; the
  picker's choice wins over the theme's field. Not done: GNOME archives must be unpacked by
  hand, `.symbolic.png` and XPM icons are not read, and an icon name a theme lacks falls back
  to Adwaita's file for that name, not to a shorter name of the theme (GTK's dash fallback).
  Details in `docs/THEMES.md`.
- **13** (feasibility: medium; spike first). The material is AppKit's `NSGlassEffectView`
  (macOS 26+, in the current SDK). Qt 6.12 has no glass support, and QML draws the whole window
  in one Metal layer, so only native parts (window buttons, the `NSToolbar` from
  `WindowChrome.mm`, the menu bar) get glass from the system. Options:
  1. *Native glass under a transparent QML area* (recommended): put an `NSGlassEffectView`
     below the Qt view, make the Qt Quick window transparent and leave the sidebar and header
     bar see-through in glass mode. Real system material, Reduce Transparency handled by the
     system, events stay with QML because the glass is underneath. The spike checks that Qt's
     Metal layer composites correctly over it and how the glass looks there.
  2. *Glass views hosting separate Qt Quick views* (embedding a `QWindow`'s `NSView` in the
     glass view's `contentView`): glass that refracts the app's own content, as in Finder, but
     several scene graphs per window break drag and drop, focus and overlays across them. Only
     if option 1 falls short.
  3. *A QML imitation* (backdrop blur and edge highlight with `MultiEffect`/shaders): works on
     every macOS version and is themeable, but it is not the system material and costs GPU time
     while scrolling (measure with `bench_scroll`).
  The Settings switch appears only on macOS 26+; glass mode needs translucent sidebar and header
  colors, which means new tokens or a per-theme glass variant (a theme format change).
