#include "theme/ThemeColor.h"
#include "theme/ThemeLoader.h"
#include "theme/ThemeManager.h"
#include "theme/ThemeTokens.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>

using namespace theme;

namespace {

void writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

QByteArray themeJson(const char *name, const char *appearance, const char *colors = "{}")
{
    return QByteArray("{\"formatVersion\":1,\"name\":\"") + name + "\",\"appearance\":\"" + appearance
           + "\",\"colors\":" + colors + "}";
}

} // namespace

class ThemeTest : public QObject
{
    Q_OBJECT

private slots:
    void parsesColors()
    {
        QCOMPARE(parseColor("#fff"), QColor(255, 255, 255));
        QCOMPARE(parseColor("#3584E4"), QColor(0x35, 0x84, 0xe4));
        QCOMPARE(parseColor("#00000080"), QColor(0, 0, 0, 128)); // alpha last
        QCOMPARE(parseColor("rgb(1, 2, 3)"), QColor(1, 2, 3));
        QCOMPARE(parseColor("rgba(0, 0, 6, 0.5)")->alpha(), 128);
        QVERIFY(!parseColor("red"));
        QVERIFY(!parseColor("#12345"));
        QVERIFY(!parseColor("rgba(300, 0, 0, 1)"));
    }

    void builtinThemesAreComplete()
    {
        QTemporaryDir empty;
        ThemeManager manager(empty.path());
        QVERIFY2(manager.problems().isEmpty(), qPrintable(manager.problems().join('\n')));
        QCOMPARE(manager.themes().size(), 2);
        for (const QString &name : {ThemeManager::kLightName, ThemeManager::kDarkName}) {
            manager.select(name);
            QCOMPARE(manager.currentName(), name);
            for (const QString &token : colorTokens())
                QVERIFY2(manager.colors().contains(token), qPrintable(name + " lacks " + token));
            for (const NumberToken &token : numberTokens())
                QVERIFY2(manager.metrics().contains(token.name), qPrintable(name + " lacks " + token.name));
        }
    }

    // Tokens added after format 1 shipped: the built-in themes define them, and a
    // user theme written before them still loads and gets the built-in values.
    void laterTokensComeFromTheBuiltinTheme()
    {
        QVERIFY(colorTokens().contains("rubberband_bg"));
        const QStringList metrics{"radius_small", "duration_toast"};
        for (const QString &name : metrics) {
            QVERIFY2(std::any_of(numberTokens().cbegin(), numberTokens().cend(),
                                 [&name](const NumberToken &token) { return token.name == name; }),
                     qPrintable(name));
        }

        QTemporaryDir dir;
        writeFile(dir.filePath("old.json"),
                  "{\"formatVersion\":1,\"name\":\"Old\",\"appearance\":\"light\",\"colors\":{\"accent_bg\":\"#ff0000\"},"
                  "\"metrics\":{\"radius_button\":4}}");
        ThemeManager manager(dir.path());
        QVERIFY2(manager.problems().isEmpty(), qPrintable(manager.problems().join('\n')));

        manager.select(ThemeManager::kLightName);
        const QVariant builtinFill = manager.colors().value("rubberband_bg");
        const QVariantMap builtinMetrics = manager.metrics();
        QCOMPARE(builtinFill.value<QColor>(), QColor(53, 132, 228, 51));
        QCOMPARE(builtinMetrics.value("radius_small").toDouble(), 3.0);
        QCOMPARE(builtinMetrics.value("duration_toast").toDouble(), 5000.0);

        manager.select("Old");
        QCOMPARE(manager.currentName(), QString("Old"));
        QCOMPARE(manager.colors().value("rubberband_bg"), builtinFill);
        QCOMPARE(manager.metrics().value("radius_small"), builtinMetrics.value("radius_small"));
        QCOMPARE(manager.metrics().value("duration_toast"), builtinMetrics.value("duration_toast"));
        QCOMPARE(manager.metrics().value("radius_button").toDouble(), 4.0);

        manager.select(ThemeManager::kDarkName);
        QCOMPARE(manager.colors().value("rubberband_bg").value<QColor>(), QColor(53, 132, 228, 51));
    }

    // "Automatic" shows the window colors of the themes it switches between,
    // including a user theme that replaces one of them.
    void automaticPreviewFollowsTheBuiltinNames()
    {
        QTemporaryDir dir;
        ThemeManager manager(dir.path());
        QVariantMap preview = manager.automaticPreview();
        QCOMPARE(preview.value("light").toMap().value("window_bg").value<QColor>(), QColor(0xfa, 0xfa, 0xfb));
        QCOMPARE(preview.value("dark").toMap().value("window_bg").value<QColor>(), QColor(0x22, 0x22, 0x26));

        writeFile(dir.filePath("override.json"), themeJson("Adwaita Dark", "dark", "{\"window_bg\":\"#123456\"}"));
        manager.reload();
        preview = manager.automaticPreview();
        QCOMPARE(preview.value("dark").toMap().value("window_bg").value<QColor>(), QColor(0x12, 0x34, 0x56));
        QCOMPARE(preview.value("light").toMap().value("window_bg").value<QColor>(), QColor(0xfa, 0xfa, 0xfb));
    }

    void rejectsBrokenFiles()
    {
        QVERIFY(!parseTheme("not json", "a.json").theme);
        QVERIFY(!parseTheme("{\"formatVersion\":3,\"name\":\"X\",\"appearance\":\"dark\"}", "a.json").theme);
        QVERIFY(!parseTheme("{\"formatVersion\":0,\"name\":\"X\",\"appearance\":\"dark\"}", "a.json").theme);
        QVERIFY(!parseTheme("{\"formatVersion\":1,\"name\":\" \",\"appearance\":\"dark\"}", "a.json").theme);
        QVERIFY(!parseTheme("{\"formatVersion\":1,\"name\":\"X\",\"appearance\":\"sepia\"}", "a.json").theme);
    }

    // Format 2 added "iconTheme". Version 1 files still load as before; in a
    // version 1 file the field is reported and ignored.
    void readsFormatVersionsOneAndTwo()
    {
        QCOMPARE(kFormatVersion, 2);
        QCOMPARE(kOldestFormatVersion, 1);

        const ParseResult v1 = parseTheme(themeJson("Old", "light", "{\"accent_bg\":\"#ff0000\"}"), "old.json");
        QVERIFY(v1.theme && v1.problems.isEmpty());
        QVERIFY(v1.theme->iconTheme.isEmpty());

        const ParseResult v1WithIcons = parseTheme(
            "{\"formatVersion\":1,\"name\":\"X\",\"appearance\":\"dark\",\"iconTheme\":\"Papirus\"}", "x.json");
        QVERIFY(v1WithIcons.theme);
        QVERIFY(v1WithIcons.theme->iconTheme.isEmpty());
        QCOMPARE(v1WithIcons.problems.size(), 1);
        QVERIFY(v1WithIcons.problems.constFirst().contains("formatVersion"));

        const ParseResult v2 = parseTheme(
            "{\"formatVersion\":2,\"name\":\"New\",\"appearance\":\"dark\",\"iconTheme\":\" Papirus \"}", "new.json");
        QVERIFY(v2.theme && v2.problems.isEmpty());
        QCOMPARE(v2.theme->iconTheme, QString("Papirus"));

        const ParseResult badName = parseTheme(
            "{\"formatVersion\":2,\"name\":\"Bad\",\"appearance\":\"dark\",\"iconTheme\":\"../x\"}", "bad.json");
        QVERIFY(badName.theme && badName.theme->iconTheme.isEmpty());
        QCOMPARE(badName.problems.size(), 1);

        // What themeJson writes reads back the same, at the current version.
        ThemeData theme = *v2.theme;
        theme.colors.insert("window_bg", QColor(1, 2, 3));
        theme.colors.insert("shade", QColor(0, 0, 6, 64));
        theme.metrics.insert("radius_button", 4);
        const QByteArray json = themeJson(theme);
        QVERIFY(json.contains("\"formatVersion\": 2"));
        const ParseResult again = parseTheme(json, "again.json");
        QVERIFY2(again.theme && again.problems.isEmpty(), qPrintable(again.problems.join('\n')));
        QCOMPARE(again.theme->iconTheme, QString("Papirus"));
        QCOMPARE(again.theme->colors.value("window_bg"), QColor(1, 2, 3));
        QCOMPARE(again.theme->colors.value("shade").alpha(), 64);
        QCOMPARE(again.theme->metrics.value("radius_button"), 4.0);

        // The manager tells QML which icon theme the current theme asks for.
        QTemporaryDir dir;
        writeFile(dir.filePath("new.json"), json);
        writeFile(dir.filePath("old.json"), themeJson("Old", "light"));
        ThemeManager manager(dir.path());
        QVERIFY2(manager.problems().isEmpty(), qPrintable(manager.problems().join('\n')));
        manager.select("New");
        QCOMPARE(manager.iconTheme(), QString("Papirus"));
        manager.select("Old");
        QCOMPARE(manager.currentName(), QString("Old"));
        QVERIFY(manager.iconTheme().isEmpty());
    }

    void badValuesFallBackWithAProblem()
    {
        const ParseResult result = parseTheme(
            themeJson("X", "dark", "{\"window_bg\":\"nope\",\"bogus\":\"#fff\",\"accent_bg\":\"#ff0000\"}"), "x.json");
        QVERIFY(result.theme);
        QCOMPARE(result.problems.size(), 2);
        QVERIFY(!result.theme->colors.contains("window_bg"));
        QCOMPARE(result.theme->colors.value("accent_bg"), QColor(255, 0, 0));
    }

    void userThemeIsListedAndInheritsMissingTokens()
    {
        QTemporaryDir dir;
        writeFile(dir.filePath("mine.json"), themeJson("Mine", "dark", "{\"accent_bg\":\"#ff0000\"}"));
        ThemeManager manager(dir.path());
        QCOMPARE(manager.themes().size(), 3);

        manager.select("mine"); // names match case-insensitively
        QCOMPARE(manager.selection(), QString("Mine"));
        QVERIFY(manager.isDark());
        QCOMPARE(manager.colors().value("accent_bg").value<QColor>(), QColor(255, 0, 0));
        QCOMPARE(manager.colors().value("window_bg").value<QColor>(), QColor(0x22, 0x22, 0x26));
    }

    void userThemeOverridesBuiltinOfTheSameName()
    {
        QTemporaryDir dir;
        writeFile(dir.filePath("override.json"), themeJson("adwaita light", "light", "{\"window_bg\":\"#123456\"}"));
        ThemeManager manager(dir.path());
        QCOMPARE(manager.themes().size(), 2);

        manager.select(ThemeManager::kLightName);
        QCOMPARE(manager.colors().value("window_bg").value<QColor>(), QColor(0x12, 0x34, 0x56));
        // Tokens the override leaves out still come from the original built-in theme.
        QCOMPARE(manager.colors().value("view_bg").value<QColor>(), QColor(255, 255, 255));

        bool flagged = false;
        for (const QVariant &entry : manager.themes())
            flagged = flagged || entry.toMap().value("overridesBuiltin").toBool();
        QVERIFY(flagged);
    }

    void reloadPicksUpNewFilesAndDroppedSelectionFollowsSystem()
    {
        QTemporaryDir dir;
        ThemeManager manager(dir.path());
        manager.setSystemDark(true);
        QCOMPARE(manager.currentName(), ThemeManager::kDarkName);

        writeFile(dir.filePath("late.json"), themeJson("Late", "light"));
        manager.reload();
        manager.select("Late");
        QCOMPARE(manager.currentName(), QString("Late"));

        QVERIFY(QFile::remove(dir.filePath("late.json")));
        manager.reload();
        QCOMPARE(manager.currentName(), ThemeManager::kDarkName);
    }
};

QTEST_GUILESS_MAIN(ThemeTest)
#include "tst_theme.moc"
