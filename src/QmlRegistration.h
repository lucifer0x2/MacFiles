#pragma once

class AppController;
class FileClipboard;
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
};

void registerQmlBackend(const QmlBackend &backend);
