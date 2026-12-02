// The Settings window: the icon theme picker and Import GNOME Theme….
#include "UiCase.h"

#include <QImage>
#include <QQuickImageProvider>
#include <QScopeGuard>

namespace {

bool writeFile(const QString &path, const QByteArray &content)
{
    if (!QDir().mkpath(QFileInfo(path).path()))
        return false;
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
}

// The channel that stands out: AppKit draws through color management, so
// pure colors come back near, not equal.
QChar dominant(const QColor &color)
{
    if (color.alpha() < 200)
        return QLatin1Char('-');
    if (color.red() > 180 && color.green() < 80 && color.blue() < 80)
        return QLatin1Char('r');
    if (color.green() > 180 && color.red() < 80 && color.blue() < 80)
        return QLatin1Char('g');
    if (color.blue() > 180 && color.red() < 80 && color.green() < 80)
        return QLatin1Char('b');
    return QLatin1Char('?');
}

QByteArray squareSvg(const char *color)
{
    return QByteArray("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"16\" height=\"16\">"
                      "<rect width=\"16\" height=\"16\" fill=\"")
           + color + "\"/></svg>";
}

} // namespace

class UiSettingsTest : public QObject, private UiCase
{
    Q_OBJECT

    QWindow *m_settings = nullptr;

    // Opens Settings, tall enough that every section is in sight.
    void openSettings()
    {
        m_settings = ui.window->findChild<QWindow *>("settingsWindow");
        QVERIFY(m_settings);
        QVERIFY(QMetaObject::invokeMethod(ui.menuItem("Settings…"), "triggered"));
        m_settings->resize(560, 1400);
        QTRY_VERIFY(m_settings->isExposed());
    }

    QQuickItem *settingsItem(const std::function<bool(QQuickItem *)> &matches) const
    {
        auto *quick = qobject_cast<QQuickWindow *>(m_settings);
        return quick ? UiHarness::findVisual(quick->contentItem(), matches) : nullptr;
    }

    QQuickItem *iconThemeCard(const QString &name) const
    {
        return settingsItem([&name](QQuickItem *item) {
            return item->objectName() == "iconThemeCard" && item->property("name").toString() == name;
        });
    }

    void clickInSettings(QQuickItem *item)
    {
        QTest::mouseClick(m_settings, Qt::LeftButton, Qt::NoModifier, UiHarness::centerOf(item));
        ui.waitOutDoubleClick();
    }

    // The Icon item that draws the folder row's icon in the main window.
    QQuickItem *folderIcon() const
    {
        return UiHarness::findVisual(ui.window->contentItem(), [](QQuickItem *item) {
            return item->property("name").toString() == "folder" && item->property("theme").isValid();
        });
    }

    QImage icon(const QString &kind, const QString &key, const QString &name) const
    {
        auto *provider = static_cast<QQuickImageProvider *>(ui.engine.imageProvider("icon"));
        QSize size;
        return provider->requestImage(kind + "/" + key + "/" + name, &size, QSize(32, 32));
    }

private slots:
    void initTestCase()
    {
        startCase();
        // A synthetic icon theme: a red folder (SVG), a green text icon
        // (PNG), a symbolic trash; everything else comes from Adwaita.
        const QString theme = ui.tempPath("icons/Synth");
        QImage green(32, 32, QImage::Format_ARGB32);
        green.fill(Qt::green);
        QVERIFY(writeFile(theme + "/index.theme",
                          "[Icon Theme]\nName=Synthetic Icons\nComment=For tests\nInherits=hicolor\n"
                          "Directories=scalable/places,32x32/mimetypes,symbolic/places\n"
                          "[scalable/places]\nSize=48\nMinSize=8\nMaxSize=512\nType=Scalable\n"
                          "[32x32/mimetypes]\nSize=32\nType=Fixed\n"
                          "[symbolic/places]\nSize=16\nMinSize=8\nMaxSize=512\nType=Scalable\n"));
        QVERIFY(writeFile(theme + "/scalable/places/folder.svg", squareSvg("#ff0000")));
        QVERIFY(writeFile(theme + "/symbolic/places/user-trash-symbolic.svg", squareSvg("#0000ff")));
        QVERIFY(QDir().mkpath(theme + "/32x32/mimetypes"));
        QVERIFY(green.save(theme + "/32x32/mimetypes/text-x-generic.png"));
        ui.icons.reload();
    }
    void init() { initCase(); }
    void cleanup()
    {
        ui.icons.select(QString());
        ui.themes.select(QString());
        ui.themeImport.dismiss();
        ui.importChoice.clear();
        UiHarness::removeAllBut(ui.tempPath("themes"), {});
        ui.themes.reload();
        cleanupCase();
    }

    void iconThemePickerSwitchesTheIconsInSight()
    {
        openSettings();
        QCOMPARE(ui.icons.themes().size(), 1);
        QQuickItem *automatic = iconThemeCard("Automatic");
        QQuickItem *adwaita = iconThemeCard("Adwaita");
        QQuickItem *synthetic = iconThemeCard("Synthetic Icons");
        QVERIFY(automatic && adwaita && synthetic);
        QVERIFY(automatic->property("selected").toBool());
        QCOMPARE(synthetic->property("caption").toString(), QString("For tests"));

        // Looked up each time: the view may rebuild its rows meanwhile.
        const auto folderTheme = [this] {
            QQuickItem *folder = folderIcon();
            return folder ? folder->property("theme").toString() : QString();
        };
        const QString adwaitaKey = ui.icons.currentKey();
        QTRY_COMPARE(folderTheme(), adwaitaKey);

        clickInSettings(synthetic);
        QCOMPARE(ui.icons.selection(), QString("Synth"));
        QCOMPARE(ui.icons.currentName(), QString("Synthetic Icons"));
        QVERIFY(synthetic->property("selected").toBool() && !automatic->property("selected").toBool());
        const QString key = ui.icons.currentKey();
        QVERIFY(key != adwaitaKey);
        QTRY_COMPARE(folderTheme(), key); // the view asks for its icon again

        // The provider draws the theme's files, and Adwaita's for what the theme lacks.
        QCOMPARE(dominant(icon("c", key, "folder").pixelColor(16, 16)), QChar('r'));
        QCOMPARE(dominant(icon("c", key, "text-x-generic").pixelColor(16, 16)), QChar('g'));
        QCOMPARE(dominant(icon("s", key, "user-trash-symbolic").pixelColor(16, 16)), QChar('b'));
        QVERIFY(!icon("c", key, "x-office-document").isNull());
        QVERIFY(dominant(icon("c", adwaitaKey, "folder").pixelColor(16, 16)) != QChar('r'));

        clickInSettings(adwaita);
        QCOMPARE(ui.icons.selection(), QString("Adwaita"));
        QCOMPARE(ui.icons.currentName(), QString("Adwaita"));
    }

    // Automatic takes the icon theme the color theme names; a pick in the
    // picker wins over it.
    void colorThemeNamesTheIconThemeForAutomatic()
    {
        QVERIFY(writeFile(ui.tempPath("themes/with-icons.json"),
                          "{\"formatVersion\":2,\"name\":\"With Icons\",\"appearance\":\"light\","
                          "\"iconTheme\":\"Synthetic Icons\"}"));
        QVERIFY(writeFile(ui.tempPath("themes/missing-icons.json"),
                          "{\"formatVersion\":2,\"name\":\"Missing Icons\",\"appearance\":\"dark\","
                          "\"iconTheme\":\"Not Installed\"}"));
        ui.themes.reload();
        QVERIFY2(ui.themes.problems().isEmpty(), qPrintable(ui.themes.problems().join('\n')));

        ui.themes.select("With Icons");
        QCOMPARE(ui.icons.currentName(), QString("Synthetic Icons"));
        QCOMPARE(ui.icons.automaticName(), QString("Synthetic Icons"));
        ui.icons.select("Adwaita");
        QCOMPARE(ui.icons.currentName(), QString("Adwaita"));
        ui.icons.select(QString());
        QCOMPARE(ui.icons.currentName(), QString("Synthetic Icons"));

        ui.themes.select("Missing Icons");
        QCOMPARE(ui.icons.currentName(), QString("Adwaita"));
        QCOMPARE(ui.icons.problems().size(), 1);
        QVERIFY(ui.icons.problems().constFirst().contains("Not Installed"));
        ui.themes.select(QString());
        QVERIFY(ui.icons.problems().isEmpty());
    }

    void importGnomeThemeWritesSelectsAndReports()
    {
        QVERIFY(writeFile(ui.tempPath("gnome/Ocean/gtk-4.0/gtk.css"),
                          "@define-color window_bg_color #e0f0ff;\n@define-color accent_bg_color #0077aa;\n"
                          "@define-color warning_color #ffaa00;\nbutton { color: red; }\n"));
        QVERIFY(writeFile(ui.tempPath("gnome/notes.txt"), "nothing"));
        openSettings();
        QQuickItem *button = settingsItem([](QQuickItem *item) { return item->objectName() == "importGnomeTheme"; });
        QQuickItem *result = settingsItem([](QQuickItem *item) { return item->objectName() == "importResult"; });
        QVERIFY(button && result);
        QVERIFY(!result->isVisible());

        // Cancelled: nothing happens.
        clickInSettings(button);
        QVERIFY(!result->isVisible());
        QVERIFY(QDir(ui.tempPath("themes")).isEmpty() || !QFileInfo::exists(ui.tempPath("themes")));

        ui.importChoice = ui.tempPath("gnome/Ocean");
        clickInSettings(button);
        QTRY_VERIFY(result->isVisible());
        QVERIFY(QFileInfo::exists(ui.tempPath("themes/ocean.json")));
        QCOMPARE(ui.themes.currentName(), QString("Ocean"));
        QCOMPARE(ui.themes.colors().value("accent_bg").value<QColor>(), QColor(0, 0x77, 0xaa));
        const QVariantMap report = ui.themeImport.result();
        QVERIFY(report.value("ok").toBool());
        QCOMPARE(report.value("title").toString(), QString("Imported Ocean"));
        QVERIFY(report.value("imported").toStringList().join('\n').contains("accent_bg ← accent_bg_color"));
        const QString dropped = report.value("dropped").toStringList().join('\n');
        QVERIFY(dropped.contains("warning_color") && dropped.contains("Widget style rules, as only colors are imported: 1"));
        QQuickItem *title = settingsItem([](QQuickItem *item) { return item->objectName() == "importTitle"; });
        QVERIFY(title);
        QCOMPARE(title->property("text").toString(), QString("Imported Ocean"));

        // A file that is no theme: the message says so, nothing is written.
        ui.importChoice = ui.tempPath("gnome/notes.txt");
        clickInSettings(button);
        QTRY_VERIFY(!ui.themeImport.result().value("ok").toBool());
        QVERIFY(title->property("text").toString().contains("notes.txt"));
        QCOMPARE(QDir(ui.tempPath("themes")).entryList(QDir::Files).size(), 1);

        QQuickItem *close = settingsItem([](QQuickItem *item) {
            return item->property("text").toString() == "Close" && item->objectName().isEmpty()
                   && item->metaObject()->indexOfSignal("clicked()") >= 0;
        });
        QVERIFY(close);
        clickInSettings(close);
        QTRY_VERIFY(!result->isVisible());
    }

    // The dark file cannot be written: the light one is reported as a partial
    // import and selected, though the system is dark.
    void partialGnomeImportSelectsWhatLoaded()
    {
        QVERIFY(writeFile(ui.tempPath("gnome/Sea/gtk-4.0/gtk.css"),
                          "@define-color window_bg_color #e0f0ff;\n"
                          "@media (prefers-color-scheme: dark) {\n  @define-color window_bg_color #001020;\n}\n"));
        QVERIFY(QDir().mkpath(ui.tempPath("themes")));
        QVERIFY(QFile::link(ui.tempPath("nowhere"), ui.tempPath("themes/sea-dark.json")));
        const bool systemDark = ui.themes.systemDark();
        const auto restore = qScopeGuard([this, systemDark] { ui.themes.setSystemDark(systemDark); });
        ui.themes.setSystemDark(true);

        ui.themeImport.importFrom(ui.tempPath("gnome/Sea"));
        const QVariantMap report = ui.themeImport.result();
        QVERIFY(!report.value("ok").toBool());
        QVERIFY2(report.value("title").toString().startsWith("Imported Sea only."), qPrintable(report.value("title").toString()));
        QVERIFY(report.value("title").toString().contains("sea-dark.json"));
        QCOMPARE(report.value("themes").toStringList(), QStringList({"Sea"}));
        QVERIFY(!report.value("imported").toStringList().isEmpty());
        QCOMPARE(ui.themes.currentName(), QString("Sea"));
        QVERIFY(ui.themes.names().contains("Sea") && !ui.themes.names().contains("Sea Dark"));
    }
};

UI_TEST_MAIN(UiSettingsTest)

#include "tst_ui_settings.moc"
