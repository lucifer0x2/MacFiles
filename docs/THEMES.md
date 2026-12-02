# Themes

A theme is one JSON file. The app ships two (`themes/adwaita-light.json`,
`themes/adwaita-dark.json`) and reads the user's own from `~/.macfiles/themes/` every time it
starts. **View ▸ Reload Themes** or the Reload button in Settings reads the folder again without
restarting.

Pick a theme in **Settings** (`Cmd+,`) or **View ▸ Theme**. "Automatic" follows the macOS
appearance and uses the themes named `Adwaita Light` and `Adwaita Dark`.

## Writing a theme

Save a file such as `~/.macfiles/themes/nord.json`:

```json
{
  "formatVersion": 2,
  "name": "Nord",
  "author": "Your name",
  "appearance": "dark",
  "iconTheme": "Papirus-Dark",
  "colors": {
    "window_bg": "#2e3440",
    "view_bg": "#2e3440",
    "headerbar_bg": "#3b4252",
    "sidebar_bg": "#3b4252",
    "accent_bg": "#88c0d0",
    "accent_fg": "#2e3440"
  },
  "metrics": {
    "radius_button": 6
  }
}
```

| Field | Required | Meaning |
| --- | --- | --- |
| `formatVersion` | yes | `2` (current) or `1`. Version 1 files load as before; `iconTheme` needs `2`. |
| `name` | yes | Shown in the picker; 1 to 64 characters. It is the theme's identity. |
| `appearance` | yes | `"light"` or `"dark"`. Decides which built-in theme supplies the tokens you leave out. |
| `author` | no | Free text. |
| `iconTheme` | no | (format 2) The icon theme this theme goes with: the folder name or the `Name` of an installed icon theme, or `Adwaita`. Used when the icon picker is on Automatic (see "Icon themes"). |
| `colors` | no | Any subset of the color tokens below. |
| `metrics` | no | Any subset of the metric tokens below. |

A theme only needs the tokens it changes. Everything else comes from the original
`Adwaita Light` or `Adwaita Dark`, depending on `appearance`.

### Color values

`#RGB`, `#RRGGBB`, `#RRGGBBAA` (alpha last, as in CSS), `rgb(r, g, b)` and `rgba(r, g, b, a)`
with `a` from 0 to 1. Named colors are not accepted.

### Color tokens

Names follow libadwaita where it has an equivalent.

| Token | Used for |
| --- | --- |
| `window_bg`, `window_fg` | Window background and text (Settings). |
| `view_bg`, `view_fg` | The file list. |
| `headerbar_bg`, `headerbar_fg` | Header bar of the content pane. |
| `sidebar_bg`, `sidebar_fg` | Sidebar, including its header. |
| `popover_bg`, `popover_fg` | Popovers and menus drawn by the app. |
| `card_bg` | Boxed groups. |
| `dim_fg` | Secondary text: dates, sizes, placeholders. |
| `accent_bg`, `accent_fg` | Selected row, focus ring, selected theme. |
| `accent` | Accent used as a foreground color on normal backgrounds. |
| `destructive` | Errors and destructive actions. |
| `border` | Separators and outlines. |
| `shade` | Dimming behind dialogs. Use a translucent color. |
| `rubberband_bg` | Fill of the rubber band that selects files by dragging. Use a translucent color; the built-in themes take `accent_bg` at 20 %, so set it too when you change `accent_bg`. |
| `hover_bg`, `active_bg`, `selected_bg` | Overlays for hovered, pressed and selected controls. Use translucent colors. |

### Metric tokens

| Token | Range | Meaning |
| --- | --- | --- |
| `radius_button` | 0–24 | Corner radius of buttons and the path bar, in points. |
| `radius_row` | 0–24 | Corner radius of list and sidebar rows. |
| `radius_card` | 0–32 | Corner radius of cards. |
| `radius_small` | 0–12 | Corner radius of small shapes: the rubber band, details of the theme previews. |
| `duration_hover` | 0–2000 | Fade-out of hover and press feedback, dialog and toast transitions and other short movements (the progress bar), in milliseconds. Hover, press and selection always appear at once. |
| `duration_theme` | 0–2000 | Cross-fade when the theme changes, in milliseconds. `0` switches instantly. |
| `duration_toast` | 1000–60000 | How long a message at the bottom of the view stays, in milliseconds. |

## Loading rules

- Only `*.json` files directly inside `~/.macfiles/themes/` are read, in file-name order.
  Subfolders are ignored. Files over 256 KB are skipped.
- **Overriding a built-in theme:** a user theme whose `name` equals a built-in name replaces it.
  Names are compared without regard to case. The replacement still inherits missing tokens from
  the original built-in theme, so `{"name": "Adwaita Light", "appearance": "light", "colors":
  {"accent_bg": "#e66100"}}` is a complete override of one color.
- Two user files with the same `name`: the later file name wins and Settings reports it.
- A file is skipped when it is not valid JSON, `formatVersion` is not `1` or `2`, `name` is missing or
  too long, or `appearance` is not `light`/`dark`.
- A bad value for one token (wrong color syntax, number out of range, unknown token name) only
  drops that token; the rest of the theme loads.
- Every skipped file and dropped token is listed in Settings under "Problems in theme files".
  So is an `iconTheme` in a version 1 file, which is ignored.
- If the selected theme disappears, the app goes back to Automatic.

## Importing a GNOME theme

**Settings ▸ Import GNOME Theme…** reads a GTK 4 / libadwaita theme and writes MacFiles theme
files into `~/.macfiles/themes/`. Choose the theme's folder (the one holding `gtk-4.0/`), its
`gtk-4.0` folder, or a single `.css` file. Archives (`.tar.xz`, `.zip`) must be unpacked first.

Only colors are imported. libadwaita themes are mostly `@define-color` overrides of Adwaita's
named colors, and the color tokens above follow those names:

| GNOME color | Token |
| --- | --- |
| `window_bg_color`, `window_fg_color` | `window_bg`, `window_fg` |
| `view_bg_color`, `view_fg_color` | `view_bg`, `view_fg` |
| `headerbar_bg_color`, `headerbar_fg_color` | `headerbar_bg`, `headerbar_fg` |
| `sidebar_bg_color`, `sidebar_fg_color` | `sidebar_bg`, `sidebar_fg` |
| `popover_bg_color`, `popover_fg_color` | `popover_bg`, `popover_fg` |
| `card_bg_color` | `card_bg` |
| `accent_bg_color`, `accent_fg_color`, `accent_color` | `accent_bg`, `accent_fg`, `accent` |
| `destructive_color` (else `error_color`) | `destructive` |
| `borders` | `border` |
| `shade_color` | `shade` |

GTK 3 names stand in when the libadwaita name is missing: `theme_bg_color`/`bg_color`,
`theme_fg_color`/`fg_color`, `theme_base_color`/`base_color`, `theme_text_color`/`text_color`,
`theme_selected_bg_color`/`selected_bg_color`, `theme_selected_fg_color`/`selected_fg_color`.

- **Files.** `gtk-4.0/gtk.css` makes one theme; `gtk-4.0/gtk-dark.css`, or an
  `@media (prefers-color-scheme: dark)` block, makes a second one named "… Dark". Without a
  `gtk-4.0` folder, `gtk-3.0` is read. `@import` of a file inside the theme folder is followed;
  other imports (`resource://`, files outside) are skipped.
- **Values.** Hex colors, `rgb()`/`rgba()`, `hsl()`/`hsla()`, CSS color names, `transparent`,
  references (`@name`, including the libadwaita palette `blue_1` … `dark_5`), and GTK's
  `alpha()`, `mix()`, `shade()`, `lighter()`, `darker()`, plus `color-mix(in srgb, …)`. A
  reference to an Adwaita color the theme does not define takes the built-in value.
- **Appearance** comes from the lightness of the imported window background; without one, from
  the file (`gtk-dark.css` or the dark block is dark).
- **Made from others.** Tokens GNOME has no named color for are made the way the built-in themes
  make them, when the theme sets their source: `dim_fg` (window foreground at 55 %), `border`,
  `hover_bg`, `active_bg`, `selected_bg` (window foreground at 12, 7, 16, 10 %), `headerbar_fg`,
  `sidebar_fg`, `popover_fg` (window foreground), `accent` (accent background) and
  `rubberband_bg` (accent background at 20 %).
- **Icon theme.** `IconTheme=` in the `[X-GNOME-Metatheme]` group of the theme's `index.theme`
  becomes `iconTheme`.
- **Dropped**, and listed in the message Settings shows after the import: widget style rules,
  named colors with no token, values that cannot be read (`currentColor`, unknown functions,
  references to undefined colors, cycles, values nested more than 128 levels deep or longer
  than 2048 characters).
- **Never overwrites.** A name already taken (built-in or user theme) gets a number ("Nord 2"),
  and so does a file name already present. Names are shortened to fit the 64-character limit,
  " Dark" and the number included. The imported theme that matches the macOS appearance is
  selected, among those that load; tokens the import left out come from the built-in theme as
  usual. When the second file cannot be written, the first one stays and the message says the
  import was partial.

## Icon themes

Icon themes are folders in `~/.macfiles/icons/`, laid out as the
[freedesktop Icon Theme Specification](https://specifications.freedesktop.org/icon-theme-spec/latest/)
describes: `~/.macfiles/icons/<Theme>/index.theme` with `Name`, `Comment`, `Inherits`,
`Directories` (and `ScaledDirectories`), and a group per directory with `Size`, `Scale`, `Type`
(`Fixed`, `Scalable`, `Threshold`), `MinSize`, `MaxSize` and `Threshold`. The app ships only
Adwaita; install other themes by copying their folder there.

- **Lookup** follows the spec: the theme, then the themes it inherits (each once), then
  `hicolor` when installed; in each theme a directory made for the size, else the closest one.
  `.png` and `.svg` files are used. A name no theme in the chain has comes from the bundled
  Adwaita icons, so a partial theme works.
- **Symbolic icons** (`*-symbolic`) are tinted with the theme colors like the bundled ones;
  full-color SVGs are drawn by AppKit, symbolic SVGs by Qt unless they use masks.
- **Picking.** Settings ▸ Icons lists Automatic, Adwaita and every installed theme (themes with
  `Hidden=true`, `hicolor` and `default` are left out), with a few of each theme's icons.
  The choice is remembered.
- **Which one is used.** A theme picked in Settings wins. Automatic uses the `iconTheme` of the
  current color theme when that icon theme is installed, else Adwaita; a missing one is
  reported under "Problems with icon themes". A picked theme that is uninstalled later counts
  as Automatic until it comes back.
- **Reload.** View ▸ Reload Themes reads the icon themes again too, and every icon in sight is
  drawn again.

## For developers

- Token list: `src/theme/ThemeTokens.cpp`. Parsing: `ThemeLoader`. Registry, override order and
  selection: `ThemeManager`. QML reads tokens only through the `Theme` singleton
  (`qml/Theme.qml`), which also animates color changes.
- Adding a token: add it to `ThemeTokens.cpp`, both built-in themes, `qml/Theme.qml` and the
  tables above. `tests/tst_theme.cpp` fails when a built-in theme lacks a token. A new token is
  not a format change: files written without it still load and take it from the built-in theme.
- Changing the file format: bump `kFormatVersion`, keep reading every version from
  `kOldestFormatVersion`, update this document and `tests/tst_theme.cpp`
  (`readsFormatVersionsOneAndTwo`). Version 2 added `iconTheme`.
- Fixed tokens: a few values in `qml/Theme.qml` are not read from theme files: `headerHeight`,
  `sidebarWidth`, `fontSize`, `nameWeight` and `fontFamily`. `fontFamily` is the UI font,
  Adwaita Sans, bundled in `assets/fonts` and made the application's default font by
  `theme::installUiFont` (`src/theme/UiFont.cpp`) before the UI loads, so a `Text` uses it
  without naming it; the token names the same family for code that builds a font itself.
- GNOME import: `GnomeCss` (`@define-color` and color expressions) and `GnomeThemeImporter`
  (files, mapping, writing) in `src/theme`; `ThemeImport` (app layer) runs it from Settings with
  the native Open panel (`platform::chooseFileOrFolder`). Tests: `tests/tst_gnome_import.cpp`.
- Icon themes: `core::IconThemeLibrary` (`src/core/IconTheme.*`) parses `index.theme` and finds
  files; `IconThemes` (app layer) holds the choice; `IconProvider` draws. Tests:
  `tests/tst_icontheme.cpp`, `tests/tst_ui_settings.cpp`.
