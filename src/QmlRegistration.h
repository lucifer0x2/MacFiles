#pragma once

class AppController;
class Bookmarks;
class Devices;
class TrashBin;
class FileClipboard;
class QQmlEngine;
class ViewSettings;
namespace core {
class FileOperations;
class FolderModel;
}
namespace theme {
class ThemeManager;
}

// The C++ objects the QML module `Nautilus` expects as singletons of
// `Nautilus.Native`. The app and the UI tests both go through this.
struct QmlBackend {
    theme::ThemeManager *themes;
    core::FolderModel *folder;
    core::FileOperations *operations;
    FileClipboard *clipboard;
    AppController *controller;
    ViewSettings *view;
    Devices *devices;
    Bookmarks *bookmarks;
    TrashBin *trash;
};

void registerQmlBackend(const QmlBackend &backend);

// Adds the image providers the QML module uses (`image://icon/...`, `image://thumbnail/...`).
void installImageProviders(QQmlEngine *engine);
