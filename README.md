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
> and rough edges. The app is not notarized: build it yourself (see [Signing](#signing)).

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
- **macOS packages**: applications and other bundles show their own icon, open with a
  double-click, and offer Show Contents in the context menu.
- **Themes**: light and dark Adwaita themes, Automatic follows macOS, your own themes as small
  JSON files, GNOME color themes imported, freedesktop icon themes ([docs/THEMES.md](docs/THEMES.md)).
  The interface uses GNOME's Adwaita Sans font and the Nautilus app icon.
- **Folder access**: builds are signed with one identity, so macOS keeps the folder access you
  granted across rebuilds; a guide helps turn on Full Disk Access ([Signing](#signing)).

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

## Signing

macOS remembers folder access (Desktop, Documents, Downloads, other disks) and Full Disk Access
per code signature. Every build is signed with the identity in the CMake option
`MACFILES_SIGN_IDENTITY`. The default, `auto`, takes a self-signed identity named
`Local Code Signing` when the keychain has one and otherwise signs ad hoc, with a warning:
an ad hoc signature changes with every build, so macOS asks for access again each time.
Create the local identity once per Mac (it asks for your password to trust the certificate
for code signing):

```bash
scripts/create-signing-identity.sh
```

Then configure again (`cmake -S . -B build`). To use another identity, such as an Apple
Development certificate, pass `-DMACFILES_SIGN_IDENTITY="<name or SHA-1>"`; `-` forces ad hoc.
Check a build with `codesign -dv --verbose=2 build/MacFiles.app`.

Without Full Disk Access the app shows a short guide when it starts, until you tick "Do not
show this again"; the guide is always in **Settings ▸ Folder Access**. It opens System Settings at Privacy &
Security ▸ Full Disk Access, since apps cannot ask for it themselves.

A self-contained app (Qt inside, signed and verified with `codesign --verify --deep --strict`)
and a disk image of it:

```bash
cmake --build build --target package_app
```

Both land in `build/package/`. A local identity is trusted only on the Mac that made it.
To give the app to others it must be signed with an Apple Developer ID certificate, with the
hardened runtime (`codesign --options runtime`), and notarized (`xcrun notarytool submit`,
then `xcrun stapler staple`); that needs an Apple Developer account and is not automated.

## Themes

Pick a theme in **Settings** (`Cmd+,`) or **View ▸ Theme**. A theme is a JSON file in
`~/.macfiles/themes/` that sets any of the Adwaita color names and a few metrics; tokens you
leave out come from the built-in theme of the same appearance. The format and an example are in
[docs/THEMES.md](docs/THEMES.md).

**Settings ▸ Import GNOME Theme…** turns a GTK 4 / libadwaita theme into such a theme (colors
only, from its `@define-color` lines). Choose the theme's folder (the one holding `gtk-4.0/`),
its `gtk-4.0` folder, or a single `.css` file; unpack archives first. `gtk.css` gives one theme,
and `gtk-dark.css` or a dark `@media` block adds a "… Dark" one. A card lists the colors that
were imported, made from others, or dropped. Themes that set their colors directly in widget
rules rather than with `@define-color` import only partly.

### Icon themes

Freedesktop icon themes, such as those packaged for Linux desktops, work as they are. An icon
theme is a folder with an `index.theme` file next to its icon folders (`scalable`, `16`, `24`,
`symbolic` and so on). Unpacked downloads nest it differently: the folder you need may be the
unpacked folder itself (`~/Downloads/Tela-blue`) or one inside it
(`~/Downloads/Tela-blue/Tela-blue`), and some downloads hold several variants side by side.
Find it by its `index.theme`:

```bash
find ~/Downloads/Tela-blue -maxdepth 3 -name index.theme
```

Copy the folder that holds the `index.theme` you want into `~/.macfiles/icons/`, under any
folder name:

```bash
mkdir -p ~/.macfiles/icons
```

```bash
cp -R ~/Downloads/Tela-blue/Tela-blue ~/.macfiles/icons/tela
```

Then pick it in **Settings ▸ Icons** (use **View ▸ Reload Themes** if MacFiles was already
open). The picker shows the `Name=` from `index.theme`; edit that line in the copy to rename the
theme. Icons a theme lacks come from the themes in its `Inherits=` line that are installed, and
then from the bundled Adwaita icons. A variant (for example `Tela-blue-dark`) usually inherits
from its base theme, so copy the base too, keeping its folder name.

## Roadmap

Planned next, with a feasibility note for each, in [docs/ROADMAP.md](docs/ROADMAP.md): tabs and
windows, Recent and Starred, Open With and Open in Terminal, a fast space-bar preview, and an
optional Liquid Glass look.

## Documentation

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): layers, modules and their boundaries.
- [docs/ROADMAP.md](docs/ROADMAP.md): feature groups and their status.
- [docs/THEMES.md](docs/THEMES.md): theme file format, loading rules, GNOME import, icon themes.
- [CONTRIBUTING.md](CONTRIBUTING.md): how to prepare a change.
- [AGENTS.md](AGENTS.md): rules for coding agents working on the project.

## Licence

GPL-3.0-or-later, as upstream Nautilus ([LICENSE](LICENSE)). Icons are unmodified files from
GNOME projects under their own licences; see [assets/icons/README.md](assets/icons/README.md).
The UI font, Adwaita Sans, is under the SIL Open Font License 1.1
([assets/fonts/README.md](assets/fonts/README.md)); the app icon is upstream Nautilus's.
fd is MIT/Apache-2.0. The app bundle carries all these licences in `Contents/Resources/licenses`.

MacFiles is an independent project and is not affiliated with GNOME or Apple.
