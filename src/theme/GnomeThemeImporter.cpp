#include "GnomeThemeImporter.h"

#include "GnomeCss.h"
#include "ThemeLoader.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>

namespace theme {

namespace {

using gnome::Defines;

constexpr qint64 kMaxCssSize = 4 * 1024 * 1024;
constexpr int kMaxImportDepth = 4;
// The source's name leaves room for " Dark" and a number up to " 99"; past
// that, uniqueName shortens the name itself.
constexpr int kMaxSourceNameLength = kMaxNameLength - int(sizeof(" Dark") - 1) - int(sizeof(" 99") - 1);

// At most `length` characters, trimmed as the theme loader trims names.
QString fitName(const QString &name, int length)
{
    return name.trimmed().left(length).trimmed();
}

// Token, then the GNOME names that set it, preferred first: libadwaita's,
// then the GTK 3 names older themes still define.
struct Mapping {
    const char *token;
    QList<const char *> names;
};
const QList<Mapping> &mappings()
{
    static const QList<Mapping> table = {
        {"window_bg", {"window_bg_color", "theme_bg_color", "bg_color"}},
        {"window_fg", {"window_fg_color", "theme_fg_color", "fg_color"}},
        {"view_bg", {"view_bg_color", "theme_base_color", "base_color"}},
        {"view_fg", {"view_fg_color", "theme_text_color", "text_color"}},
        {"headerbar_bg", {"headerbar_bg_color"}},
        {"headerbar_fg", {"headerbar_fg_color"}},
        {"sidebar_bg", {"sidebar_bg_color"}},
        {"sidebar_fg", {"sidebar_fg_color"}},
        {"popover_bg", {"popover_bg_color"}},
        {"popover_fg", {"popover_fg_color"}},
        {"card_bg", {"card_bg_color"}},
        {"accent_bg", {"accent_bg_color", "theme_selected_bg_color", "selected_bg_color"}},
        {"accent_fg", {"accent_fg_color", "theme_selected_fg_color", "selected_fg_color"}},
        {"accent", {"accent_color"}},
        {"destructive", {"destructive_color", "error_color"}},
        {"border", {"borders"}},
        {"shade", {"shade_color"}},
    };
    return table;
}

// Tokens GNOME has no named color for, made the way the built-in themes make
// them: from a source token, with this alpha (or the source's own alpha when < 0).
struct Derivation {
    const char *token;
    const char *from;
    double alpha;
};
constexpr Derivation kDerivations[] = {
    {"headerbar_fg", "window_fg", -1}, {"sidebar_fg", "window_fg", -1}, {"popover_fg", "window_fg", -1},
    {"dim_fg", "window_fg", 0.55},     {"border", "window_fg", 0.12},   {"hover_bg", "window_fg", 0.07},
    {"active_bg", "window_fg", 0.16},  {"selected_bg", "window_fg", 0.10}, {"accent", "accent_bg", -1},
    {"rubberband_bg", "accent_bg", 0.2},
};

struct Variant {
    Defines defines;
    bool darkHint = false;
    QString label; // "" or "Dark"
};

struct Source {
    QString name;
    QString iconTheme;
    QString root; // the theme folder; imports may not leave it
    QList<QPair<QString, bool>> files; // css file, is the dark one
    QString error;
};

using Group = QHash<QString, QString>;

QHash<QString, Group> readIndex(const QString &path)
{
    QHash<QString, Group> groups;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 256 * 1024)
        return groups;
    QString group;
    const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            group = line.mid(1, line.size() - 2);
        } else if (const qsizetype equals = line.indexOf(QLatin1Char('=')); equals > 0 && !line.startsWith(QLatin1Char('#'))) {
            groups[group].insert(line.left(equals).trimmed(), line.mid(equals + 1).trimmed());
        }
    }
    return groups;
}

bool isGtkFolder(const QString &name)
{
    return name == QLatin1String("gtk-4.0") || name == QLatin1String("gtk-3.0");
}

Source findSource(const QString &path)
{
    Source source;
    const QFileInfo info(path);
    QString cssFolder;
    if (info.isFile()) {
        if (info.suffix().compare(QLatin1String("css"), Qt::CaseInsensitive) != 0) {
            source.error = QStringLiteral("%1 is not a .css file or a theme folder").arg(info.fileName());
            return source;
        }
        cssFolder = info.absolutePath();
        source.files.append({info.absoluteFilePath(), info.completeBaseName() == QLatin1String("gtk-dark")});
    } else if (info.isDir()) {
        const QDir dir(info.absoluteFilePath());
        for (const QString &candidate : {QStringLiteral("gtk-4.0"), QStringLiteral("."), QStringLiteral("gtk-3.0")}) {
            const QDir folder(dir.filePath(candidate));
            for (const QString &name : {QStringLiteral("gtk.css"), QStringLiteral("gtk-dark.css")}) {
                if (QFileInfo(folder.filePath(name)).isFile())
                    source.files.append({QDir::cleanPath(folder.filePath(name)), name == QLatin1String("gtk-dark.css")});
            }
            if (!source.files.isEmpty()) {
                cssFolder = QDir::cleanPath(folder.absolutePath());
                break;
            }
        }
        if (source.files.isEmpty()) {
            source.error = QStringLiteral("%1 holds no gtk-4.0/gtk.css or gtk-dark.css").arg(info.fileName());
            return source;
        }
    } else {
        source.error = QStringLiteral("%1 cannot be found").arg(path);
        return source;
    }

    const QFileInfo folder(cssFolder);
    source.root = isGtkFolder(folder.fileName()) ? folder.absolutePath() : folder.absoluteFilePath();
    const bool namedFile = info.isFile() && info.completeBaseName() != QLatin1String("gtk")
                           && info.completeBaseName() != QLatin1String("gtk-dark");
    source.name = namedFile ? info.completeBaseName() : QFileInfo(source.root).fileName();

    const QHash<QString, Group> index = readIndex(QDir(source.root).filePath(QStringLiteral("index.theme")));
    const Group meta = index.value(QStringLiteral("X-GNOME-Metatheme"));
    const QString indexName = index.value(QStringLiteral("Desktop Entry")).value(QStringLiteral("Name"),
                                                                                    meta.value(QStringLiteral("Name")));
    if (!namedFile && !indexName.isEmpty())
        source.name = indexName;
    source.iconTheme = meta.value(QStringLiteral("IconTheme"));
    if (source.name.trimmed().isEmpty())
        source.name = QStringLiteral("Imported");
    source.name = fitName(source.name, kMaxSourceNameLength);
    return source;
}

// Reads `path` and the local files it imports, imports first, as CSS orders them.
void loadSheet(const QString &path, const QString &root, int depth, gnome::Sheet *merged, QStringList *dropped)
{
    QFile file(path);
    if (QFileInfo(path).size() > kMaxCssSize || !file.open(QIODevice::ReadOnly)) {
        dropped->append(QStringLiteral("%1: cannot be read or larger than 4 MB, skipped").arg(QFileInfo(path).fileName()));
        return;
    }
    const gnome::Sheet sheet = gnome::parseSheet(QString::fromUtf8(file.readAll()));
    for (QString target : sheet.imports) {
        if (target.startsWith(QLatin1String("file://")))
            target = target.mid(7);
        const QString resolved = QDir::cleanPath(QFileInfo(path).absoluteDir().filePath(target));
        const QString canonical = QFileInfo(resolved).canonicalFilePath();
        const QString canonicalRoot = QFileInfo(root).canonicalFilePath();
        if (target.contains(QLatin1String("://")) || canonical.isEmpty() || depth >= kMaxImportDepth
            || !canonical.startsWith(canonicalRoot + QLatin1Char('/'))) {
            dropped->append(QStringLiteral("@import \"%1\": not a file inside the theme folder, skipped").arg(target));
            continue;
        }
        loadSheet(canonical, root, depth + 1, merged, dropped);
    }
    merged->defines += sheet.defines;
    merged->darkDefines += sheet.darkDefines;
    merged->lightDefines += sheet.lightDefines;
    merged->ignoredRules += sheet.ignoredRules;
}

QList<Variant> variantsOf(const Source &source, int *ignoredRules, QStringList *dropped)
{
    QList<Variant> variants;
    bool hasDarkFile = false;
    for (const auto &[path, dark] : source.files)
        hasDarkFile = hasDarkFile || dark;
    for (const auto &[path, dark] : source.files) {
        gnome::Sheet sheet;
        loadSheet(path, source.root, 0, &sheet, dropped);
        *ignoredRules += sheet.ignoredRules;
        if (dark) {
            variants.append({sheet.defines + sheet.darkDefines, true, QStringLiteral("Dark")});
            continue;
        }
        variants.append({sheet.defines + sheet.lightDefines, false, QString()});
        if (!sheet.darkDefines.isEmpty() && !hasDarkFile)
            variants.append({sheet.defines + sheet.darkDefines, true, QStringLiteral("Dark")});
    }
    if (variants.size() == 1)
        variants.first().label.clear();
    return variants;
}

const ThemeData *builtin(bool dark)
{
    static const QList<ThemeData> themes = [] {
        QStringList ignored;
        return loadDirectory(QStringLiteral(":/themes"), false, &ignored);
    }();
    const QString name = dark ? QStringLiteral("Adwaita Dark") : QStringLiteral("Adwaita Light");
    for (const ThemeData &theme : themes) {
        if (theme.name == name)
            return &theme;
    }
    return nullptr;
}

// A reference to a name the sheet leaves out means libadwaita's own value.
gnome::Resolver::Fallback defaultsFor(bool dark)
{
    return [dark](const QString &name) -> std::optional<QColor> {
        if (const auto color = gnome::paletteColor(name))
            return color;
        const ThemeData *base = builtin(dark);
        for (const Mapping &mapping : mappings()) {
            if (base && QLatin1String(mapping.names.constFirst()) == name)
                return base->colors.value(QLatin1String(mapping.token));
        }
        return std::nullopt;
    };
}

bool definesAny(const Defines &defines, const QString &name)
{
    for (const auto &entry : defines) {
        if (entry.first == name)
            return true;
    }
    return false;
}

std::optional<ImportedTheme> convert(const Variant &variant, const Source &source, QStringList *dropped)
{
    // Light or dark: by the window background when the sheet sets it, else by the file.
    bool dark = variant.darkHint;
    for (const char *name : {"window_bg_color", "theme_bg_color", "view_bg_color"}) {
        if (!definesAny(variant.defines, QLatin1String(name)))
            continue;
        QString why;
        gnome::Resolver probe(variant.defines, defaultsFor(dark));
        if (const auto color = probe.resolve(QLatin1String(name), &why)) {
            dark = color->lightnessF() < 0.5;
            break;
        }
    }

    ImportedTheme result;
    result.theme.dark = dark;
    result.theme.user = true;
    result.theme.iconTheme = source.iconTheme;
    gnome::Resolver resolver(variant.defines, defaultsFor(dark));
    QSet<QString> mapped;
    for (const Mapping &mapping : mappings()) {
        for (const char *candidate : mapping.names) {
            const QString name = QLatin1String(candidate);
            if (!resolver.defines(name))
                continue;
            mapped.insert(name);
            QString why;
            if (const auto color = resolver.resolve(name, &why)) {
                result.theme.colors.insert(QLatin1String(mapping.token), *color);
                result.imported.append(QStringLiteral("%1 ← %2").arg(QLatin1String(mapping.token), name));
                break;
            }
            dropped->append(QStringLiteral("%1: %2").arg(name, why));
        }
    }
    if (result.theme.colors.isEmpty())
        return std::nullopt;

    for (const Derivation &derivation : kDerivations) {
        const QString token = QLatin1String(derivation.token);
        const QString from = QLatin1String(derivation.from);
        if (result.theme.colors.contains(token) || !result.theme.colors.contains(from))
            continue;
        QColor color = result.theme.colors.value(from);
        if (derivation.alpha >= 0)
            color.setAlphaF(derivation.alpha);
        result.theme.colors.insert(token, color);
        result.derived.append(QStringLiteral("%1 ← %2").arg(token, from));
    }

    QStringList unused;
    for (const auto &[name, value] : variant.defines) {
        if (!mapped.contains(name) && !resolver.used().contains(name) && !unused.contains(name))
            unused.append(name);
    }
    if (!unused.isEmpty()) {
        const QString label = variant.label.isEmpty() ? QString() : QStringLiteral(" (%1)").arg(variant.label);
        dropped->append(QStringLiteral("No matching token%1: %2").arg(label, unused.join(QStringLiteral(", "))));
    }
    return result;
}

QString uniqueName(const QString &base, const QStringList &taken)
{
    const auto isTaken = [&taken](const QString &name) {
        return std::any_of(taken.cbegin(), taken.cend(),
                           [&name](const QString &other) { return other.compare(name, Qt::CaseInsensitive) == 0; });
    };
    // The base is shortened when the number would not fit, so the name always loads.
    QString name = fitName(base, kMaxNameLength);
    for (int n = 2; isTaken(name); ++n) {
        const QString suffix = QLatin1Char(' ') + QString::number(n);
        name = fitName(base, kMaxNameLength - int(suffix.size())) + suffix;
    }
    return name;
}

QString fileStem(const QString &name)
{
    QString stem = name.toLower();
    stem.replace(QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("-"));
    stem.remove(QRegularExpression(QStringLiteral("^-+|-+$")));
    return stem.isEmpty() ? QStringLiteral("imported") : stem;
}

} // namespace

GnomeImport readGnomeTheme(const QString &path)
{
    GnomeImport result;
    const Source source = findSource(path);
    if (!source.error.isEmpty()) {
        result.error = source.error;
        return result;
    }
    int ignoredRules = 0;
    const QList<Variant> variants = variantsOf(source, &ignoredRules, &result.dropped);
    for (const Variant &variant : variants) {
        std::optional<ImportedTheme> theme = convert(variant, source, &result.dropped);
        if (!theme)
            continue;
        theme->theme.name = variant.label.isEmpty() ? source.name : source.name + QLatin1Char(' ') + variant.label;
        theme->theme.author = QStringLiteral("Imported from the GNOME theme \"%1\"").arg(source.name);
        result.themes.append(*theme);
    }
    if (ignoredRules > 0)
        result.dropped.append(QStringLiteral("Widget style rules, as only colors are imported: %1").arg(ignoredRules));
    if (result.themes.isEmpty())
        result.error = QStringLiteral("No @define-color for a color MacFiles uses was found");
    return result;
}

GnomeImport importGnomeTheme(const QString &source, const QString &themesDirectory, const QStringList &takenNames)
{
    GnomeImport result = readGnomeTheme(source);
    if (!result.error.isEmpty())
        return result;
    if (!QDir().mkpath(themesDirectory)) {
        result.error = QStringLiteral("The themes folder cannot be created");
        result.themes.clear();
        return result;
    }
    QStringList taken = takenNames;
    const QDir dir(themesDirectory);
    for (qsizetype i = 0; i < result.themes.size(); ++i) {
        ImportedTheme &imported = result.themes[i];
        imported.theme.name = uniqueName(imported.theme.name, taken);
        taken.append(imported.theme.name);
        const QString stem = fileStem(imported.theme.name);
        QString path = dir.filePath(stem + QStringLiteral(".json"));
        for (int n = 2; QFileInfo::exists(path); ++n)
            path = dir.filePath(QStringLiteral("%1-%2.json").arg(stem, QString::number(n)));
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly) || file.write(themeJson(imported.theme)) < 0) {
            // What was written stays (nothing is deleted); the result lists only that.
            result.error = QStringLiteral("%1 cannot be written, so \"%2\" was not imported")
                               .arg(QFileInfo(path).fileName(), imported.theme.name);
            result.themes.resize(i);
            return result;
        }
        imported.filePath = path;
        imported.theme.filePath = path;
    }
    return result;
}

} // namespace theme
