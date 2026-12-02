# Icons

Unmodified copies of upstream GNOME icons.

| File | Source | Licence |
| --- | --- | --- |
| `nautilus-edit-find.svg` | GNOME Nautilus, `src/resources/icons/scalable/actions/edit-find.svg` (commit `df2a35d`, 2026-11-30) | CC0-1.0 (file metadata); Nautilus itself is GPL-3.0-or-later |
| `nautilus-search-filters-symbolic.svg`, `rich-text-symbolic.svg`, `paper-symbolic.svg`, `image-print-symbolic.svg` | GNOME Nautilus, `src/resources/icons/scalable/actions/` (commit `fdf2728`, 2026-12-01) | no notice in the files; Nautilus is GPL-3.0-or-later |
| `nautilus-folder-search-symbolic.svg` | GNOME Nautilus, same folder, commit `695a437` (2026-10-30): the last plain SVG before upstream moved it to GTK-only "grappa" strokes, which other renderers do not draw | as above |
| `*-symbolic.svg`; `folder*.svg`, `user-desktop.svg`; the mimetype icons (`text-*`, `image-*`, `audio-*`, `video-*`, `font-*`, `application-*`, `package-*`, `x-office-*`, `x-package-*`, `model.svg`) | adwaita-icon-theme, `Adwaita/symbolic/`, `Adwaita/scalable/places/` and `Adwaita/scalable/mimetypes/` (commit `2066120`, 2026-11-12) | LGPL-3.0 or CC BY-SA 3.0, see `COPYING.adwaita-icon-theme` |
| `org.gnome.Nautilus.svg` (the app icon) | GNOME Nautilus, `data/icons/hicolor/scalable/apps/org.gnome.Nautilus.svg` (commit `fdf2728`, 2026-12-01; blob `dea3e0f`) | CC BY-SA 4.0 (file metadata); Nautilus itself is GPL-3.0-or-later |

To add an icon, copy it from the same upstream trees without editing it, keep the upstream file
name, add it to the `icons` resource in `CMakeLists.txt`, and update the commits above when you
refresh the set. Symbolic icons are tinted at runtime by `qml/components/Icon.qml`; do not bake
colors into them.

The app icon `packaging/MacFiles.icns` is made from `org.gnome.Nautilus.svg` by
`scripts/make-app-icon.sh` (rendered by AppKit at every size an `.icns` holds, joined by
`iconutil`); run it again when the SVG is refreshed. The SVG is not in the `icons` resource.
macOS 26 and later draw an icon that is not a rounded square on a grey rounded square; the
upstream icon is kept as it is.

`NOTICE.nautilus-icons` states the licences of the files taken from Nautilus, including the app
icon. The build copies it, `COPYING.adwaita-icon-theme`, the fonts licence and `LICENSE` into the
app bundle under `Contents/Resources/licenses` (`bundled_licenses` in `CMakeLists.txt`); update it
when Nautilus icons are added or refreshed.
