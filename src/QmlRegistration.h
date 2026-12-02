#pragma once

class AppController;
class Bookmarks;
class Devices;
class DiskAccess;
class TrashBin;
class FileClipboard;
class IconThemes;
class QQmlEngine;
class ThemeImport;
class ViewSettings;
namespace core {
class FileOperations;
class FolderModel;
}
namespace theme {
class ThemeManager;
}

// The C++ objects the QML module `MacFiles` hands out as its singletons
// (src/QmlTypes.h). The app and the UI tests both go through this, before the
// engine loads the UI; each engine keeps the objects registered at that time.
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
    DiskAccess *access;
    IconThemes *icons;
    ThemeImport *themeImport;
};

void registerQmlBackend(const QmlBackend &backend);

// Adds the image providers the QML module uses (`image://icon/...`, `image://thumbnail/...`);
// icons come from the themes of `icons`, or only the bundled ones when it is null.
void installImageProviders(QQmlEngine *engine, const IconThemes *icons);
