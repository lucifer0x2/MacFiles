#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QMutex>
#include <QString>
#include <QStringList>

#include <optional>

namespace core {

// One subdirectory of an icon theme, as its `index.theme` describes it
// (freedesktop Icon Theme Specification, "Directory Layout").
struct IconDirectory {
    enum class Type { Fixed, Scalable, Threshold };
    QString path; // relative to the theme folder
    int size = 0;
    int scale = 1;
    int minSize = 0;
    int maxSize = 0;
    int threshold = 2;
    Type type = Type::Threshold;

    bool matchesSize(int iconSize, int iconScale) const;
    int sizeDistance(int iconSize, int iconScale) const;
};

// The `[Icon Theme]` group of an `index.theme` and its directories.
struct IconThemeIndex {
    QString id;   // the theme's folder name; what `Inherits` and settings refer to
    QString name; // shown to the user
    QString comment;
    QStringList inherits;
    bool hidden = false;
    QList<IconDirectory> directories;
};

// Parses an `index.theme`. Returns nullopt, with the reason in `problem`, when
// the file has no `[Icon Theme]` group or no directories.
std::optional<IconThemeIndex> parseIconThemeIndex(const QByteArray &text, const QString &id, QString *problem);

// The icon themes installed in one base folder (`~/.macfiles/icons`): each
// subfolder with an `index.theme` is a theme. Finds the file of an icon by
// freedesktop name following the spec: the theme, then the themes it
// inherits, then `hicolor` when installed. SVG and PNG files only. Answers
// are cached until the next `rescan`. Safe to call from any thread.
class IconThemeLibrary
{
public:
    explicit IconThemeLibrary(const QString &baseDirectory);

    QString baseDirectory() const { return m_base; }

    // Reads every theme again and forgets cached answers. `problems` gets one
    // line per folder that is not a usable theme.
    void rescan(QStringList *problems = nullptr);

    // Every installed theme, hidden ones included, sorted by name.
    QList<IconThemeIndex> themes() const;
    // The id of an installed theme named `idOrName` (folder name first, then
    // display name, ignoring case); empty when none matches.
    QString resolveId(const QString &idOrName) const;

    // The file of `icon` at `size` pixels in theme `themeId` or what it
    // inherits; empty when none of them has it (the caller then uses the
    // bundled Adwaita icon).
    QString lookup(const QString &themeId, const QString &icon, int size, int scale = 1) const;

private:
    QString lookupInChain(const QString &themeId, const QString &icon, int size, int scale) const;
    QString lookupIn(const IconThemeIndex &theme, const QString &icon, int size, int scale) const;

    const QString m_base;
    mutable QMutex m_mutex;
    QHash<QString, IconThemeIndex> m_themes; // by id
    mutable QHash<QString, QString> m_cache;
};

} // namespace core
