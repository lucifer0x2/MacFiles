# MacFiles

A file manager for macOS that brings the look and feel of
[GNOME Files (Nautilus)](https://gitlab.gnome.org/GNOME/nautilus) to the Mac. It is a rewrite in
C++20, Qt 6 and QML, not a port: upstream Nautilus is the reference for behavior and design,
while three things stay native to macOS: the window buttons, the system menu bar, and keyboard
shortcuts and scrolling.

![Pictures in the grid view, light theme](docs/images/grid-light.png)

| List view, dark theme | Recursive search |
| --- | --- |
| ![Documents in the list view, dark theme](docs/images/list-dark.png) | ![Search results with the folder of each hit](docs/images/search-dark.png) |

<sub>Screenshots use made-up files.</sub>

> **Status: early development.** Everyday browsing and file operations work, but expect gaps
> and rough edges. Builds are not signed yet, so macOS asks again for folder access after every
> build (see the [roadmap](docs/ROADMAP.md), group 9).

## Features

- **Views**: grid and list views with zoom, column sorting, hidden files, icons per file type
  and thumbnails for images.
- **File operations**: copy, cut, paste, rename, new folder, move to Trash, with undo and redo
  for every step and a conflict dialog. Nothing is deleted behind your back: removed and
  replaced items go to the Trash. A move to another disk removes the original only after the
  copy is complete.
- **Selection**: click, Shift and Cmd selection, rubber band, keyboard navigation, native drag
  and drop to and from other apps.
- **Navigation**: clickable path bar, typed locations, sidebar with standard places, bookmarks
  (drag to reorder), disks with eject, the Trash with restore and Empty Trash.
- **Search**: recursive search from the current folder, ranked like upstream, accent-insensitive,
  with type and date filters. Walking is done by [fd](https://github.com/sharkdp/fd).
- **Properties**: type, size, folder contents, dates, access, and the pixel size of images.
- **Themes**: light and dark Adwaita themes, Automatic follows macOS, your own themes as small
  JSON files, GNOME color themes imported, freedesktop icon themes ([docs/THEMES.md](docs/THEMES.md)).

## Build and run

Requirements: macOS, Xcode command line tools, CMake 3.21+, Ninja and Qt 6.9+ (developed with
Qt 6.12 from Homebrew).

```bash
brew install qtbase qtdeclarative qtsvg cmake ninja
```

```bash
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="$(brew --prefix)"
```

```bash
cmake --build build
```

```bash
open build/MacFiles.app
```

The first build downloads fd; `scripts/fetch-fd.sh` pins its version and checksums, and the app
bundle ships it.

Run the tests (Qt Test, the UI tests run offscreen without opening a window):

```bash
ctest --test-dir build --output-on-failure
```

To try the app without touching your own settings, give it a home folder and a settings file of
its own:

```bash
HOME="$TMPDIR/macfiles-home" MACFILES_SETTINGS="$TMPDIR/macfiles.ini" build/MacFiles.app/Contents/MacOS/MacFiles
```

## Themes

Pick a theme in **Settings** (`Cmd+,`) or **View ▸ Theme**. A theme is a JSON file in
`~/.macfiles/themes/` that sets any of the Adwaita color names and a few metrics; tokens you
leave out come from the built-in theme of the same appearance. The format and an example are in
[docs/THEMES.md](docs/THEMES.md).

**Settings ▸ Import GNOME Theme…** turns a GTK 4 / libadwaita theme folder or `.css` file into
such a theme (colors only). Freedesktop icon themes copied into `~/.macfiles/icons/` appear
under **Settings ▸ Icons**; icons a theme lacks come from Adwaita.

## Roadmap

Planned next, with a feasibility note for each, in [docs/ROADMAP.md](docs/ROADMAP.md): tabs and
windows, Recent and Starred, Open With and Open in Terminal, a fast space-bar preview, folder
access asked once, and an optional Liquid Glass look.

## Documentation

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): layers, modules and their boundaries.
- [docs/ROADMAP.md](docs/ROADMAP.md): feature groups and their status.
- [docs/THEMES.md](docs/THEMES.md): theme file format, loading rules, GNOME import, icon themes.
- [CONTRIBUTING.md](CONTRIBUTING.md): how to prepare a change.
- [AGENTS.md](AGENTS.md): rules for coding agents working on the project.

## Licence

GPL-3.0-or-later, as upstream Nautilus ([LICENSE](LICENSE)). Icons are unmodified files from
GNOME projects under their own licences; see [assets/icons/README.md](assets/icons/README.md).
fd is MIT/Apache-2.0 and its licences ship inside the app bundle.

MacFiles is an independent project and is not affiliated with GNOME or Apple.
