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
  "formatVersion": 1,
  "name": "Nord",
  "author": "Your name",
  "appearance": "dark",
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
| `formatVersion` | yes | Must be `1`. |
| `name` | yes | Shown in the picker; 1 to 64 characters. It is the theme's identity. |
| `appearance` | yes | `"light"` or `"dark"`. Decides which built-in theme supplies the tokens you leave out. |
| `author` | no | Free text. |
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
- A file is skipped when it is not valid JSON, `formatVersion` is not `1`, `name` is missing or
  too long, or `appearance` is not `light`/`dark`.
- A bad value for one token (wrong color syntax, number out of range, unknown token name) only
  drops that token; the rest of the theme loads.
- Every skipped file and dropped token is listed in Settings under "Problems in theme files".
- If the selected theme disappears, the app goes back to Automatic.

## For developers

- Token list: `src/theme/ThemeTokens.cpp`. Parsing: `ThemeLoader`. Registry, override order and
  selection: `ThemeManager`. QML reads tokens only through the `Theme` singleton
  (`qml/Theme.qml`), which also animates color changes.
- Adding a token: add it to `ThemeTokens.cpp`, both built-in themes, `qml/Theme.qml` and the
  tables above. `tests/tst_theme.cpp` fails when a built-in theme lacks a token. A new token is
  not a format change: files written without it still load and take it from the built-in theme.
- Changing the file format: bump `kFormatVersion`, keep reading version 1, update this document.
- Fixed tokens: a few values in `qml/Theme.qml` are not read from theme files: `headerHeight`,
  `sidebarWidth`, `fontSize`, `nameWeight` and `fontFamily`. `fontFamily` is the UI font,
  Adwaita Sans, bundled in `assets/fonts` and made the application's default font by
  `theme::installUiFont` (`src/theme/UiFont.cpp`) before the UI loads, so a `Text` uses it
  without naming it; the token names the same family for code that builds a font itself.
