#include "AppController.h"
#include "Bookmarks.h"
#include "Devices.h"
#include "DiskAccess.h"
#include "FileClipboard.h"
#include "IconThemes.h"
#include "QmlRegistration.h"
#include "ThemeImport.h"
#include "TrashBin.h"
#include "ViewSettings.h"
#include "core/FileOperations.h"
#include "core/FolderModel.h"
#include "theme/ThemeManager.h"
#include "theme/UiFont.h"

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QSettings>
#include <QStyleHints>

#include <memory>

namespace {

// The app was called Nautilus until 2026-12. Its settings and user themes are
// copied once, the first time MacFiles starts with none of its own; the old
// ones are left as they are.
void carryOverFromOldName(QSettings &settings, const QString &themesDir)
{
    if (settings.allKeys().isEmpty()) {
        const QSettings old(QStringLiteral("nautilus-macos"), QStringLiteral("Nautilus"));
        for (const QString &key : old.allKeys())
            settings.setValue(key, old.value(key));
    }
    const QDir oldThemes(QDir::homePath() + QStringLiteral("/.nautilus/themes"));
    if (QDir(themesDir).exists() || !oldThemes.exists())
        return;
    QDir().mkpath(themesDir);
    for (const QString &name : oldThemes.entryList({QStringLiteral("*.json")}, QDir::Files))
        QFile::copy(oldThemes.filePath(name), QDir(themesDir).filePath(name));
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("MacFiles"));
    QGuiApplication::setApplicationName(QStringLiteral("MacFiles"));
    theme::installUiFont();

    // macOS keeps preferences per user, not under HOME. A test instance names
    // a file of its own so it does not change the user's settings.
    const QString settingsFile = qEnvironmentVariable("MACFILES_SETTINGS");
    const std::unique_ptr<QSettings> ownSettings(settingsFile.isEmpty() ? new QSettings
                                                                         : new QSettings(settingsFile, QSettings::IniFormat));
    QSettings &settings = *ownSettings;
    const QString themesDir = QDir::homePath() + QStringLiteral("/.macfiles/themes");
    if (settingsFile.isEmpty())
        carryOverFromOldName(settings, themesDir);
    theme::ThemeManager themes(themesDir, &settings);
    const QStyleHints *hints = QGuiApplication::styleHints();
    themes.setSystemDark(hints->colorScheme() == Qt::ColorScheme::Dark);
    QObject::connect(hints, &QStyleHints::colorSchemeChanged, &themes, [&themes](Qt::ColorScheme scheme) {
        themes.setSystemDark(scheme == Qt::ColorScheme::Dark);
    });

    core::FolderModel folder;
    // fd ships next to the app binary (Contents/MacOS).
    folder.setSearchProgram(QCoreApplication::applicationDirPath() + QStringLiteral("/fd"));
    core::FileOperations operations;
    FileClipboard clipboard;
    AppController controller;
    ViewSettings view(&settings);
    Devices devices;
    Bookmarks bookmarks(&settings);
    TrashBin trash(&operations, QDir::homePath(), &settings);
    DiskAccess access(&settings);
    access.check();
    IconThemes icons(QDir::homePath() + QStringLiteral("/.macfiles/icons"), &settings);
    ThemeImport themeImport(&themes);
    registerQmlBackend({&themes, &folder, &operations, &clipboard, &controller, &view, &devices, &bookmarks, &trash,
                        &access, &icons, &themeImport});

    QQmlApplicationEngine engine;
    installImageProviders(&engine, &icons);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("MacFiles", "Main");
    return QGuiApplication::exec();
}
