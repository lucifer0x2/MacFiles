#pragma once

#include "ThemeData.h"

#include <QList>
#include <QString>
#include <QStringList>

// Turns a GNOME (GTK 4 / libadwaita) theme into MacFiles theme files: the
// `@define-color` overrides of Adwaita's named colors become color tokens;
// widget CSS is dropped. See docs/THEMES.md, "Importing a GNOME theme".
namespace theme {

struct ImportedTheme {
    ThemeData theme;
    QStringList imported; // "accent_bg ← accent_bg_color"
    QStringList derived;  // "dim_fg ← window_fg_color" for tokens GNOME has no name for
    QString filePath;     // set once written
};

struct GnomeImport {
    QList<ImportedTheme> themes; // one, or a light and a dark one
    QStringList dropped;         // what the source holds that is not used, and why
    QString error;               // set when nothing, or not every theme, could be imported
};

// Reads `source`: a theme folder (gtk-4.0/gtk.css, gtk-4.0/gtk-dark.css,
// index.theme), a gtk-4.0 folder or one .css file. Writes nothing.
GnomeImport readGnomeTheme(const QString &source);

// readGnomeTheme, then writes each theme as a new file in `themesDirectory`.
// Never overwrites: a name in `takenNames` or of a theme written before gets
// a number, and so does a file name already present. Names always fit the
// loader's limit. When a file cannot be written, `error` says so and `themes`
// holds only the ones written before it, which stay.
GnomeImport importGnomeTheme(const QString &source, const QString &themesDirectory, const QStringList &takenNames);

} // namespace theme
