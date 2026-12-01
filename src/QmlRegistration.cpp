#include "QmlRegistration.h"

#include "AppController.h"
#include "FileClipboard.h"
#include "core/FileOperations.h"
#include "core/FolderModel.h"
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

    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "ThemeManager", backend.themes);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "Folder", backend.folder);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "FileOps", backend.operations);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "Clipboard", backend.clipboard);
    qmlRegisterSingletonInstance("Nautilus.Native", 1, 0, "App", backend.controller);
}
