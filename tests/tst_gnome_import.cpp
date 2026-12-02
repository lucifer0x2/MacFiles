// Importing GNOME (libadwaita) color themes, on synthetic style sheets
// written into a temporary folder.
#include "theme/GnomeCss.h"
#include "theme/GnomeThemeImporter.h"
#include "theme/ThemeLoader.h"
#include "theme/ThemeManager.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace theme;

namespace {

bool writeFile(const QString &path, const QByteArray &content)
{
    if (!QDir().mkpath(QFileInfo(path).path()))
        return false;
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
}

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool near(const QColor &a, const QColor &b)
{
    return std::abs(a.red() - b.red()) <= 1 && std::abs(a.green() - b.green()) <= 1
           && std::abs(a.blue() - b.blue()) <= 1 && std::abs(a.alpha() - b.alpha()) <= 1;
}

#define COMPARE_COLOR(actual, expected) \
    QVERIFY2(near(actual, expected), qPrintable(QColor(actual).name(QColor::HexArgb) + " != " + QColor(expected).name(QColor::HexArgb)))

// A libadwaita theme folder: light gtk.css (with an imported file), gtk-dark.css, index.theme.
bool writeLibadwaitaTheme(const QString &root)
{
    return writeFile(root + "/index.theme",
                     "[Desktop Entry]\nType=X-GNOME-Metatheme\nName=Synthetic\n\n"
                     "[X-GNOME-Metatheme]\nGtkTheme=Synthetic\nIconTheme=Synthetic Icons\n")
           && writeFile(root + "/gtk-4.0/colors.css", "@define-color shade_color rgba(0, 0, 0, 0.3);\n")
           && writeFile(root + "/gtk-4.0/gtk.css",
                        "@import url(\"colors.css\");\n"
                        "@import url(\"resource:///org/gnome/theme/gtk.css\");\n"
                        "/* helpers; @define-color in a comment is ignored */\n"
                        "@define-color my_base #fdf6e3;\n"
                        "@define-color window_bg_color @my_base;\n"
                        "@define-color window_fg_color rgba(0, 43, 54, 0.8);\n"
                        "@define-color view_bg_color shade(@my_base, 1.02);\n"
                        "@define-color accent_bg_color @orange_4;\n"
                        "@define-color accent_fg_color white;\n"
                        "@define-color headerbar_bg_color mix(@my_base, #000000, 0.1);\n"
                        "@define-color card_bg_color alpha(#ffffff, 0.5);\n"
                        "@define-color sidebar_bg_color color-mix(in srgb, #ff0000 25%, #0000ff);\n"
                        "@define-color warning_bg_color #e5a50a;\n"
                        "@define-color popover_bg_color currentColor;\n"
                        "@define-color destructive_color @undefined_thing;\n"
                        "window { background: red; }\n"
                        ".navigation-sidebar row:selected { color: @accent_fg_color; }\n")
           && writeFile(root + "/gtk-4.0/gtk-dark.css",
                        "@define-color window_bg_color #1e1e2e;\n"
                        "@define-color window_fg_color #cdd6f4;\n"
                        "@define-color accent_bg_color hsl(267, 84%, 81%);\n"
                        "@define-color accent_color lighter(@accent_bg_color);\n");
}

} // namespace

class GnomeImportTest : public QObject
{
    Q_OBJECT

private slots:
    void parsesDefinesAndCountsWidgetRules()
    {
        const gnome::Sheet sheet = gnome::parseSheet(
            "@charset \"utf-8\";\n/* @define-color hidden #fff; */\n@import 'a.css';\n"
            "@define-color a #111;\nbutton:hover { color: @a; }\n"
            "@media (prefers-color-scheme: dark) { @define-color a #eee; window { color: red; } }\n"
            "@media (prefers-color-scheme:light){@define-color b #222}\n"
            "@media (min-width: 400px) { x { y: z; } }\n@keyframes spin { from { a: b; } }\n");
        QCOMPARE(sheet.imports, QStringList{"a.css"});
        QCOMPARE(sheet.defines.size(), 1);
        QCOMPARE(sheet.defines.at(0).second, QString("#111"));
        QCOMPARE(sheet.darkDefines.size(), 1);
        QCOMPARE(sheet.darkDefines.at(0).second, QString("#eee"));
        QCOMPARE(sheet.lightDefines.size(), 1); // the last statement of a block needs no semicolon
        QCOMPARE(sheet.ignoredRules, 5); // @charset, button, window (in @media), @media width, @keyframes
    }

    void evaluatesGtkColorExpressions()
    {
        gnome::Resolver resolver({{"a", "@b"}, {"b", "@a"}, {"base", "#336699"}}, gnome::paletteColor);
        QString why;
        COMPARE_COLOR(*resolver.evaluate("#f008", &why), QColor(255, 0, 0, 136));
        COMPARE_COLOR(*resolver.evaluate("rgb(100% 0% 0% / 50%)", &why), QColor(255, 0, 0, 128));
        COMPARE_COLOR(*resolver.evaluate("rgba(10, 20, 30, .5)", &why), QColor(10, 20, 30, 128));
        COMPARE_COLOR(*resolver.evaluate("hsla(120deg, 100%, 50%, 1)", &why), QColor(0, 255, 0));
        COMPARE_COLOR(*resolver.evaluate("transparent", &why), QColor(0, 0, 0, 0));
        COMPARE_COLOR(*resolver.evaluate("@blue_3", &why), QColor(0x35, 0x84, 0xe4));
        COMPARE_COLOR(*resolver.evaluate("alpha(@base, 0.5)", &why), QColor(0x33, 0x66, 0x99, 128));
        COMPARE_COLOR(*resolver.evaluate("shade(#808080, 0.5)", &why), QColor(64, 64, 64));
        COMPARE_COLOR(*resolver.evaluate("darker(#808080)", &why), *resolver.evaluate("shade(#808080, 0.7)", &why));
        COMPARE_COLOR(*resolver.evaluate("mix(#000000, #ffffff, 0.25)", &why), QColor(64, 64, 64));
        COMPARE_COLOR(*resolver.evaluate("color-mix(in srgb, #ffffff, transparent)", &why), QColor(255, 255, 255, 128));

        QVERIFY(!resolver.resolve("a", &why));
        QVERIFY(why.contains("itself"));
        QVERIFY(!resolver.evaluate("color-mix(in oklab, #fff, #000)", &why));
        QVERIFY(why.contains("oklab"));
        QVERIFY(!resolver.evaluate("image(red)", &why));
        QVERIFY(!resolver.evaluate("@nowhere", &why));
        QVERIFY(why.contains("@nowhere"));
    }

    // A hostile sheet cannot make the import slow or overflow the stack: each
    // name is evaluated once and nesting has a limit.
    void boundsTheCostOfHostileSheets()
    {
        QElapsedTimer timer;
        timer.start();
        gnome::Defines doubling{{"a0", "#336699"}};
        for (int i = 1; i <= 40; ++i)
            doubling.append({QString("a%1").arg(i), QString("mix(@a%1, @a%1, .5)").arg(i - 1)});
        gnome::Resolver resolver(doubling, gnome::paletteColor);
        QString why;
        COMPARE_COLOR(*resolver.resolve("a40", &why), QColor(0x33, 0x66, 0x99)); // 2^40 paths without the memo

        const auto nested = [](int levels) {
            return QString("alpha(").repeated(levels) + "#336699" + QString(",1)").repeated(levels);
        };
        QVERIFY(resolver.evaluate(nested(100), &why));
        QVERIFY(!resolver.evaluate(nested(200), &why));
        QVERIFY2(why.contains("levels deep"), qPrintable(why));
        QVERIFY(!resolver.evaluate(nested(100000), &why));
        QVERIFY2(why.contains("too long"), qPrintable(why));
        QVERIFY(resolver.evaluate("alpha(alpha(@a40, 1), 1)", &why)); // the limit is not left behind

        // Too deep depends on where a name is reached from, so it is not remembered.
        gnome::Defines chain{{"c0", "#ffffff"}};
        for (int i = 1; i <= 200; ++i)
            chain.append({QString("c%1").arg(i), QString("@c%1").arg(i - 1)});
        gnome::Resolver chained(chain, gnome::paletteColor);
        QVERIFY(!chained.resolve("c200", &why));
        QVERIFY2(why.contains("levels deep"), qPrintable(why));
        COMPARE_COLOR(*chained.resolve("c100", &why), QColor(255, 255, 255));
        QVERIFY(timer.elapsed() < 2000);
    }

    void readsALibadwaitaThemeFolder()
    {
        QTemporaryDir dir;
        QVERIFY(writeLibadwaitaTheme(dir.filePath("Synth")));
        const GnomeImport result = readGnomeTheme(dir.filePath("Synth"));
        QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
        QCOMPARE(result.themes.size(), 2);

        const ImportedTheme &light = result.themes.at(0);
        QCOMPARE(light.theme.name, QString("Synthetic"));
        QVERIFY(!light.theme.dark);
        QCOMPARE(light.theme.iconTheme, QString("Synthetic Icons"));
        const auto color = [&light](const char *token) { return light.theme.colors.value(token); };
        COMPARE_COLOR(color("window_bg"), QColor(0xfd, 0xf6, 0xe3));
        COMPARE_COLOR(color("window_fg"), QColor(0, 43, 54, 204));
        COMPARE_COLOR(color("accent_bg"), QColor(0xe6, 0x61, 0x00));
        COMPARE_COLOR(color("accent_fg"), QColor(255, 255, 255));
        COMPARE_COLOR(color("headerbar_bg"), QColor(228, 221, 204));
        COMPARE_COLOR(color("card_bg"), QColor(255, 255, 255, 128));
        COMPARE_COLOR(color("sidebar_bg"), QColor(64, 0, 191));
        COMPARE_COLOR(color("shade"), QColor(0, 0, 0, 77)); // from the imported colors.css
        QVERIFY(color("view_bg").lightnessF() > color("window_bg").lightnessF());
        QVERIFY(light.imported.contains("accent_bg ← accent_bg_color"));

        // Tokens GNOME has no name for are made as the built-in themes make them.
        COMPARE_COLOR(color("dim_fg"), QColor(0, 43, 54, 140));
        COMPARE_COLOR(color("rubberband_bg"), QColor(0xe6, 0x61, 0x00, 51));
        COMPARE_COLOR(color("accent"), QColor(0xe6, 0x61, 0x00));
        COMPARE_COLOR(color("hover_bg"), QColor(0, 43, 54, 18));
        QVERIFY(light.derived.contains("dim_fg ← window_fg"));
        QVERIFY(!light.theme.colors.contains("popover_bg") && !light.theme.colors.contains("destructive"));

        const ImportedTheme &dark = result.themes.at(1);
        QCOMPARE(dark.theme.name, QString("Synthetic Dark"));
        QVERIFY(dark.theme.dark);
        COMPARE_COLOR(dark.theme.colors.value("window_bg"), QColor(0x1e, 0x1e, 0x2e));
        QVERIFY(dark.theme.colors.value("accent").lightnessF() > dark.theme.colors.value("accent_bg").lightnessF());

        const QString dropped = result.dropped.join('\n');
        QVERIFY2(dropped.contains("warning_bg_color"), qPrintable(dropped));
        QVERIFY(!dropped.contains("my_base")); // used by others
        QVERIFY(dropped.contains("popover_bg_color: uses currentColor"));
        QVERIFY(dropped.contains("destructive_color: refers to @undefined_thing"));
        QVERIFY(dropped.contains("resource:///org/gnome/theme/gtk.css"));
        QVERIFY(dropped.contains("Widget style rules, as only colors are imported: 2"));
    }

    // One sheet with an @media block for dark makes two themes; the name is the file's.
    void readsOneCssFileWithADarkMediaBlock()
    {
        QTemporaryDir dir;
        QVERIFY(writeFile(dir.filePath("ocean.css"),
                          "@define-color window_bg_color #e0f0ff;\n@define-color accent_bg_color #0077aa;\n"
                          "@media (prefers-color-scheme: dark) {\n  @define-color window_bg_color #001020;\n}\n"));
        const GnomeImport result = readGnomeTheme(dir.filePath("ocean.css"));
        QCOMPARE(result.themes.size(), 2);
        QCOMPARE(result.themes.at(0).theme.name, QString("ocean"));
        QCOMPARE(result.themes.at(1).theme.name, QString("ocean Dark"));
        QVERIFY(!result.themes.at(0).theme.dark && result.themes.at(1).theme.dark);
        // Both variants keep the defines outside the block.
        COMPARE_COLOR(result.themes.at(1).theme.colors.value("accent_bg"), QColor(0, 0x77, 0xaa));
        COMPARE_COLOR(result.themes.at(1).theme.colors.value("window_bg"), QColor(0, 0x10, 0x20));
        QVERIFY(result.themes.at(0).theme.iconTheme.isEmpty());
    }

    // GTK 3 themes use other names; a dark window background makes a dark theme.
    void readsGtk3Names()
    {
        QTemporaryDir dir;
        QVERIFY(writeFile(dir.filePath("Old/gtk-3.0/gtk.css"),
                          "@define-color theme_bg_color #333333;\n@define-color theme_fg_color #eeeeee;\n"
                          "@define-color theme_selected_bg_color #00aa00;\n"));
        const GnomeImport result = readGnomeTheme(dir.filePath("Old"));
        QCOMPARE(result.themes.size(), 1);
        QCOMPARE(result.themes.at(0).theme.name, QString("Old"));
        QVERIFY(result.themes.at(0).theme.dark);
        COMPARE_COLOR(result.themes.at(0).theme.colors.value("accent_bg"), QColor(0, 0xaa, 0));
    }

    void importsLocalFilesOnlyInsideTheThemeFolder()
    {
        QTemporaryDir dir;
        QVERIFY(writeFile(dir.filePath("outside.css"), "@define-color accent_bg_color #ff0000;\n"));
        QVERIFY(writeFile(dir.filePath("T/gtk-4.0/gtk.css"),
                          "@import url(\"../../outside.css\");\n@define-color window_bg_color #ffffff;\n"));
        const GnomeImport result = readGnomeTheme(dir.filePath("T"));
        QCOMPARE(result.themes.size(), 1);
        QVERIFY(!result.themes.at(0).theme.colors.contains("accent_bg"));
        QVERIFY(result.dropped.join('\n').contains("outside.css"));
    }

    void reportsWhatCannotBeImported()
    {
        QTemporaryDir dir;
        QVERIFY(writeFile(dir.filePath("widgets.css"), "button { color: red; }\n@define-color unrelated #fff;\n"));
        QVERIFY(writeFile(dir.filePath("notes.txt"), "@define-color window_bg_color #fff;"));
        QVERIFY(QDir().mkpath(dir.filePath("Empty")));
        for (const char *name : {"widgets.css", "notes.txt", "Empty", "missing"}) {
            const GnomeImport result = importGnomeTheme(dir.filePath(name), dir.filePath("themes"), {});
            QVERIFY2(!result.error.isEmpty(), name);
            QVERIFY(result.themes.isEmpty());
        }
        QVERIFY(!QFileInfo::exists(dir.filePath("themes")) || QDir(dir.filePath("themes")).isEmpty());
    }

    // The files load as user themes, and a second import never overwrites the first.
    void writesThemeFilesThatLoadAndNeverOverwrites()
    {
        QTemporaryDir dir;
        QVERIFY(writeLibadwaitaTheme(dir.filePath("Synth")));
        const QString themes = dir.filePath("themes");
        const GnomeImport first = importGnomeTheme(dir.filePath("Synth"), themes, {"Adwaita Light", "Adwaita Dark"});
        QVERIFY2(first.error.isEmpty(), qPrintable(first.error));
        QCOMPARE(QFileInfo(first.themes.at(0).filePath).fileName(), QString("synthetic.json"));
        QCOMPARE(QFileInfo(first.themes.at(1).filePath).fileName(), QString("synthetic-dark.json"));
        const QByteArray written = readFile(first.themes.at(0).filePath);
        QVERIFY(written.contains("\"formatVersion\": 2"));
        QVERIFY(written.contains("\"iconTheme\": \"Synthetic Icons\""));

        ThemeManager manager(themes);
        QVERIFY2(manager.problems().isEmpty(), qPrintable(manager.problems().join('\n')));
        manager.select("Synthetic");
        QCOMPARE(manager.currentName(), QString("Synthetic"));
        QCOMPARE(manager.iconTheme(), QString("Synthetic Icons"));
        COMPARE_COLOR(manager.colors().value("accent_bg").value<QColor>(), QColor(0xe6, 0x61, 0x00));
        // Left out by the import: from the built-in theme of the same appearance.
        COMPARE_COLOR(manager.colors().value("destructive").value<QColor>(), QColor(0xc3, 0, 0));

        const GnomeImport second = importGnomeTheme(dir.filePath("Synth"), themes, manager.names());
        QCOMPARE(second.themes.at(0).theme.name, QString("Synthetic 2"));
        QCOMPARE(QFileInfo(second.themes.at(0).filePath).fileName(), QString("synthetic-2.json"));
        QCOMPARE(second.themes.at(1).theme.name, QString("Synthetic Dark 2"));
        QCOMPARE(readFile(first.themes.at(0).filePath), written);
        manager.reload();
        QCOMPARE(manager.themes().size(), 6);
        QVERIFY(manager.problems().isEmpty());
    }

    // However long the source's name, every name written loads: trimmed and
    // within the loader's limit, with " Dark" and a number.
    void longNamesStillFitAndLoad()
    {
        QTemporaryDir dir;
        const QString longName = QString("abc ").repeated(20).trimmed(); // a cut can end on a space
        QVERIFY(writeFile(dir.filePath(longName + ".css"),
                          "@define-color window_bg_color #ffffff;\n"
                          "@media (prefers-color-scheme: dark) {\n  @define-color window_bg_color #000000;\n}\n"));
        const QString themes = dir.filePath("themes");
        ThemeManager manager(themes);
        QStringList written;
        for (int round = 0; round < 2; ++round) {
            const GnomeImport result = importGnomeTheme(dir.filePath(longName + ".css"), themes, manager.names());
            QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
            QCOMPARE(result.themes.size(), 2);
            QVERIFY(result.themes.at(1).theme.name.contains(" Dark"));
            for (const ImportedTheme &theme : result.themes) {
                QVERIFY2(theme.theme.name.size() <= kMaxNameLength, qPrintable(theme.theme.name));
                QCOMPARE(theme.theme.name, theme.theme.name.trimmed());
                written.append(theme.theme.name);
            }
            manager.reload();
            QVERIFY2(manager.problems().isEmpty(), qPrintable(manager.problems().join('\n')));
            for (const QString &name : written)
                QVERIFY2(manager.names().contains(name), qPrintable(name));
        }
        QCOMPARE(written.size(), 4);

        // Past " 99" the name itself gets shorter.
        const QString solid = QString("x").repeated(80);
        QVERIFY(writeFile(dir.filePath(solid + ".css"), readFile(dir.filePath(longName + ".css"))));
        const QString dark = QString("x").repeated(kMaxNameLength - 8) + " Dark";
        QStringList taken{dark};
        for (int n = 2; n <= 99; ++n)
            taken.append(dark + " " + QString::number(n));
        const GnomeImport crowded = importGnomeTheme(dir.filePath(solid + ".css"), themes, taken);
        QVERIFY2(crowded.error.isEmpty(), qPrintable(crowded.error));
        const QString name = crowded.themes.at(1).theme.name;
        QVERIFY2(name.endsWith(" 100") && name.size() <= kMaxNameLength && name == name.trimmed(), qPrintable(name));
        manager.reload();
        QVERIFY(manager.names().contains(name));
    }

    void numbersAreAddedToNamesWithPercentSigns()
    {
        QTemporaryDir dir;
        QVERIFY(writeFile(dir.filePath("a%1b.css"), "@define-color window_bg_color #ffffff;\n"));
        const GnomeImport result = importGnomeTheme(dir.filePath("a%1b.css"), dir.filePath("themes"), {"a%1b"});
        QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
        QCOMPARE(result.themes.at(0).theme.name, QString("a%1b 2"));
    }

    // When the second file cannot be written, the first stays and is the only one reported.
    void aFailedSecondFileLeavesAPartialImport()
    {
        QTemporaryDir dir;
        QVERIFY(writeFile(dir.filePath("sea.css"),
                          "@define-color window_bg_color #ffffff;\n"
                          "@media (prefers-color-scheme: dark) {\n  @define-color window_bg_color #000000;\n}\n"));
        const QString themes = dir.filePath("themes");
        QVERIFY(QDir().mkpath(themes));
        // A link to nothing: not "there" for the name check, yet never written through.
        QVERIFY(QFile::link(dir.filePath("nowhere"), themes + "/sea-dark.json"));
        const GnomeImport result = importGnomeTheme(dir.filePath("sea.css"), themes, {});
        QVERIFY(result.error.contains("sea-dark.json"));
        QVERIFY(result.error.contains("sea Dark"));
        QCOMPARE(result.themes.size(), 1);
        QCOMPARE(result.themes.at(0).theme.name, QString("sea"));
        QVERIFY(QFileInfo::exists(result.themes.at(0).filePath));
        QVERIFY(!QFileInfo::exists(dir.filePath("nowhere")));
        ThemeManager manager(themes);
        QVERIFY(manager.names().contains("sea"));
    }
};

QTEST_GUILESS_MAIN(GnomeImportTest)
#include "tst_gnome_import.moc"
