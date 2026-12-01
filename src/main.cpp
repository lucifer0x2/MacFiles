#include "AppController.h"
#include "FileClipboard.h"
#include "core/FileOperations.h"
#include "core/FolderModel.h"
#include "theme/ThemeManager.h"

#include <QDir>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QSettings>
#include <QStyleHints>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("nautilus-macos"));
    QGuiApplication::setApplicationName(QStringLiteral("Nautilus"));

    QSettings settings;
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
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "ThemeManager", &themes);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "Folder", &folder);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "App", &controller);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "FileOps", &operations);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "Clipboard", &clipboard);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Nautilus", "Main");
    return QGuiApplication::exec();
}
