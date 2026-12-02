#include "AppController.h"
#include "Bookmarks.h"
#include "Devices.h"
#include "FileClipboard.h"
#include "QmlRegistration.h"
#include "TrashBin.h"
#include "ViewSettings.h"
#include "core/FileOperations.h"
#include "core/FolderModel.h"
#include "theme/ThemeManager.h"

#include <QDir>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QSettings>
#include <QStyleHints>

#include <memory>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("nautilus-macos"));
    QGuiApplication::setApplicationName(QStringLiteral("Nautilus"));

    // macOS keeps preferences per user, not under HOME. A test instance names
    // a file of its own so it does not change the user's settings.
    const QString settingsFile = qEnvironmentVariable("NAUTILUS_SETTINGS");
    const std::unique_ptr<QSettings> ownSettings(settingsFile.isEmpty() ? new QSettings
                                                                         : new QSettings(settingsFile, QSettings::IniFormat));
    QSettings &settings = *ownSettings;
    theme::ThemeManager themes(QDir::homePath() + QStringLiteral("/.nautilus/themes"), &settings);
    const QStyleHints *hints = QGuiApplication::styleHints();
    themes.setSystemDark(hints->colorScheme() == Qt::ColorScheme::Dark);
    QObject::connect(hints, &QStyleHints::colorSchemeChanged, &themes, [&themes](Qt::ColorScheme scheme) {
        themes.setSystemDark(scheme == Qt::ColorScheme::Dark);
    });

    core::FolderModel folder;
    core::FileOperations operations;
    FileClipboard clipboard;
    AppController controller;
    ViewSettings view(&settings);
    Devices devices;
    Bookmarks bookmarks(&settings);
    TrashBin trash(&operations, QDir::homePath(), &settings);
    registerQmlBackend({&themes, &folder, &operations, &clipboard, &controller, &view, &devices, &bookmarks, &trash});

    QQmlApplicationEngine engine;
    installImageProviders(&engine);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Nautilus", "Main");
    return QGuiApplication::exec();
}
