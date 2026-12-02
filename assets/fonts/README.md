# Fonts

Unmodified copies of upstream GNOME fonts.

| File | Source | Licence |
| --- | --- | --- |
| `AdwaitaSans-Regular.ttf` | Adwaita Fonts 51.0, `sans/AdwaitaSans-Regular.ttf` (tag `51.0`, commit `0c79765`, 2026-08-04), from `gitlab.gnome.org/GNOME/adwaita-fonts` | SIL Open Font License 1.1, see `LICENSE.adwaita-fonts` |

Adwaita Sans is GNOME's UI font, a variant of Inter. The file is a variable font holding every
weight from Thin to Black, so `Theme.nameWeight` (Medium) and bold text use real weights. The
UI uses no italic and no monospace text, so `AdwaitaSans-Italic.ttf` and Adwaita Mono are not
bundled; take them from the same release if that changes.

The font is compiled into the app (`fonts` resource in `CMakeLists.txt`) and loaded at start by
`theme::installUiFont` (`src/theme/UiFont.cpp`), which makes it the application's default font.

To update, download the release archive of the new tag from the upstream repository, copy the
files without editing them, replace `LICENSE.adwaita-fonts` with the release's `LICENSE`, and
update the version and commit above.
