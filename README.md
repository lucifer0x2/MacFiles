# Nautilus for macOS

A rewrite of [GNOME Nautilus](https://gitlab.gnome.org/GNOME/nautilus) (Files) for macOS in
C++20, Qt 6 and QML. It keeps the look and behavior of Nautilus and follows macOS in three
places: native window buttons, the system menu bar, and keyboard shortcuts.

The name is provisional. Status: early shell (folder browsing, themes); no file operations yet.

## Build and run

Requirements: macOS, Xcode command line tools, CMake 3.21+, Ninja, Qt 6.9+
(`brew install qtbase qtdeclarative qtsvg cmake ninja`).

```bash
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="$(brew --prefix)"
cmake --build build
ctest --test-dir build --output-on-failure
open build/Nautilus.app
```

## Themes

Choose a theme in Settings (`Cmd+,`) or View ▸ Theme. Put your own themes in
`~/.nautilus/themes/`; the format is described in [docs/THEMES.md](docs/THEMES.md).

## Documentation

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): layers and module boundaries.
- [docs/THEMES.md](docs/THEMES.md): theme file format and loading rules.
- [CONTRIBUTING.md](CONTRIBUTING.md): how to prepare a change.
- [AGENTS.md](AGENTS.md): rules for coding agents.

## Licence

GPL-3.0-or-later, as upstream Nautilus. Icons come from GNOME projects under their own licences;
see [assets/icons/README.md](assets/icons/README.md).
