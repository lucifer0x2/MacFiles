#include "QmlRegistration.h"

#include "AppController.h"
#include "Bookmarks.h"
#include "Devices.h"
#include "FileClipboard.h"
#include "IconProvider.h"
#include "IconThemes.h"
#include "QmlTypes.h"
#include "ThumbnailProvider.h"
#include "TrashBin.h"
#include "ViewSettings.h"
#include "core/FileOperations.h"
#include "core/FolderModel.h"
#include "core/ItemProperties.h"
#include "core/Packages.h"
#include "platform/macos/ImageInfo.h"
#include "platform/macos/Packages.h"
#include "theme/ThemeManager.h"

#include <QQmlEngine>

// Generated for the `MacFiles` QML module. Calling it keeps the module's type
// registration in the binary although the module is a static library.
extern void qml_register_types_MacFiles();

void registerQmlBackend(const QmlBackend &backend)
{
    qml_register_types_MacFiles();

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

    core::ItemProperties::setImageSizeFunction(platform::imagePixelSize);
    core::setPackageKindFunction([](const QString &extension) {
        core::PackageKind kind;
        kind.package = platform::isPackageExtension(extension, &kind.description);
        return kind;
    });
    folder->refreshNow(); // listed before the platform could tell packages from folders
    // The types themselves are declared in QmlTypes.h; their singletons hand out these objects.
    qmltypes::setBackend(backend);
    // The Trash view shows the result of emptying at once.
    QObject::connect(backend.trash, &TrashBin::emptied, folder, &core::FolderModel::refreshNow);

    // Automatic icons follow the icon theme the color theme names.
    theme::ThemeManager *themes = backend.themes;
    IconThemes *icons = backend.icons;
    const auto applyIconTheme = [themes, icons] { icons->setRequested(themes->currentName(), themes->iconTheme()); };
    QObject::connect(themes, &theme::ThemeManager::currentChanged, icons, applyIconTheme);
    applyIconTheme();
}

void installImageProviders(QQmlEngine *engine, const IconThemes *icons)
{
    // The engine owns both.
    engine->addImageProvider(QStringLiteral("icon"), new IconProvider(icons ? icons->library() : nullptr));
    engine->addImageProvider(QStringLiteral("thumbnail"), new ThumbnailProvider);
}
