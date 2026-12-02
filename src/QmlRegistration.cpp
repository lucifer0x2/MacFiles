#include "QmlRegistration.h"

#include "AppController.h"
#include "Bookmarks.h"
#include "Devices.h"
#include "FileClipboard.h"
#include "IconProvider.h"
#include "ThumbnailProvider.h"
#include "TrashBin.h"
#include "ViewSettings.h"
#include "core/FileOperations.h"
#include "core/FolderModel.h"
#include "core/ItemProperties.h"
#include "theme/ThemeManager.h"

#include <QtQml>

// Generated for the `Nautilus` QML module. Calling it keeps the module's type
// registration in the binary although the module is a static library.
extern void qml_register_types_Nautilus();

void registerQmlBackend(const QmlBackend &backend)
{
    qml_register_types_Nautilus();

    // Show the result of a file operation the moment it ends.
    core::FileOperations *operations = backend.operations;
    core::FolderModel *folder = backend.folder;
    QObject::connect(operations, &core::FileOperations::stateChanged, folder, [operations, folder] {
        if (!operations->isBusy())
            folder->refreshNow();
    });

    // The listing follows the view settings.
    ViewSettings *view = backend.view;
    const auto applySort = [view, folder] {
        folder->setSortKey(view->sortKey());
        folder->setSortDescending(view->sortDescending());
    };
    const auto applyHidden = [view, folder] { folder->setShowHidden(view->showHidden()); };
    QObject::connect(view, &ViewSettings::sortChanged, folder, applySort);
    QObject::connect(view, &ViewSettings::showHiddenChanged, folder, applyHidden);
    applySort();
    applyHidden();

    qmlRegisterType<core::ItemProperties>("Nautilus.Native", 1, 0, "ItemProperties");
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "ThemeManager", backend.themes);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "Folder", backend.folder);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "FileOps", backend.operations);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "Clipboard", backend.clipboard);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "App", backend.controller);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "ViewSettings", backend.view);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "Devices", backend.devices);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "Bookmarks", backend.bookmarks);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "Trash", backend.trash);
    // The Trash view shows the result of emptying at once.
    QObject::connect(backend.trash, &TrashBin::emptied, folder, &core::FolderModel::refreshNow);
}

void installImageProviders(QQmlEngine *engine)
{
    // The engine owns both.
    engine->addImageProvider(QStringLiteral("icon"), new IconProvider);
    engine->addImageProvider(QStringLiteral("thumbnail"), new ThumbnailProvider);
}
