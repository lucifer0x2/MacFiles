// Declarative registration of the C++ objects the QML module `MacFiles` uses, so
// qmllint, qmlls and qmlcachegen know them. The classes live in other layers
// (core, theme) or keep no QML macros of their own, so each one is registered
// through a foreign wrapper here.
//
// The singletons are not created by QML: `create()` hands an engine the
// objects given to `registerQmlBackend` (src/QmlRegistration.h). Each engine
// keeps the set that was registered when it asked for its first singleton, and
// none of them is ever owned or deleted by the JS engine.
#pragma once

#include "AppController.h"
#include "Bookmarks.h"
#include "Devices.h"
#include "DiskAccess.h"
#include "FileClipboard.h"
#include "IconThemes.h"
#include "ThemeImport.h"
#include "TrashBin.h"
#include "ViewSettings.h"
#include "core/FileOperations.h"
#include "core/FolderModel.h"
#include "core/ItemProperties.h"
#include "theme/ThemeManager.h"

#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;
struct QmlBackend;

namespace qmltypes {

// The objects the next engine to ask for a singleton receives.
void setBackend(const QmlBackend &backend);

struct ItemPropertiesForeign {
    Q_GADGET
    QML_FOREIGN(core::ItemProperties)
    QML_NAMED_ELEMENT(ItemProperties)
};

struct ThemeManagerForeign {
    Q_GADGET
    QML_FOREIGN(theme::ThemeManager)
    QML_NAMED_ELEMENT(ThemeManager)
    QML_SINGLETON
public:
    static theme::ThemeManager *create(QQmlEngine *, QJSEngine *engine);
};

struct FolderForeign {
    Q_GADGET
    QML_FOREIGN(core::FolderModel)
    QML_NAMED_ELEMENT(Folder)
    QML_SINGLETON
public:
    static core::FolderModel *create(QQmlEngine *, QJSEngine *engine);
};

struct FileOpsForeign {
    Q_GADGET
    QML_FOREIGN(core::FileOperations)
    QML_NAMED_ELEMENT(FileOps)
    QML_SINGLETON
public:
    static core::FileOperations *create(QQmlEngine *, QJSEngine *engine);
};

struct ClipboardForeign {
    Q_GADGET
    QML_FOREIGN(FileClipboard)
    QML_NAMED_ELEMENT(Clipboard)
    QML_SINGLETON
public:
    static FileClipboard *create(QQmlEngine *, QJSEngine *engine);
};

struct AppForeign {
    Q_GADGET
    QML_FOREIGN(AppController)
    QML_NAMED_ELEMENT(App)
    QML_SINGLETON
public:
    static AppController *create(QQmlEngine *, QJSEngine *engine);
};

struct ViewSettingsForeign {
    Q_GADGET
    QML_FOREIGN(ViewSettings)
    QML_NAMED_ELEMENT(ViewSettings)
    QML_SINGLETON
public:
    static ViewSettings *create(QQmlEngine *, QJSEngine *engine);
};

struct DevicesForeign {
    Q_GADGET
    QML_FOREIGN(Devices)
    QML_NAMED_ELEMENT(Devices)
    QML_SINGLETON
public:
    static Devices *create(QQmlEngine *, QJSEngine *engine);
};

struct BookmarksForeign {
    Q_GADGET
    QML_FOREIGN(Bookmarks)
    QML_NAMED_ELEMENT(Bookmarks)
    QML_SINGLETON
public:
    static Bookmarks *create(QQmlEngine *, QJSEngine *engine);
};

struct TrashForeign {
    Q_GADGET
    QML_FOREIGN(TrashBin)
    QML_NAMED_ELEMENT(Trash)
    QML_SINGLETON
public:
    static TrashBin *create(QQmlEngine *, QJSEngine *engine);
};

struct DiskAccessForeign {
    Q_GADGET
    QML_FOREIGN(DiskAccess)
    QML_NAMED_ELEMENT(DiskAccess)
    QML_SINGLETON
public:
    static DiskAccess *create(QQmlEngine *, QJSEngine *engine);
};

struct IconThemesForeign {
    Q_GADGET
    QML_FOREIGN(IconThemes)
    QML_NAMED_ELEMENT(IconThemes)
    QML_SINGLETON
public:
    static IconThemes *create(QQmlEngine *, QJSEngine *engine);
};

struct ThemeImportForeign {
    Q_GADGET
    QML_FOREIGN(ThemeImport)
    QML_NAMED_ELEMENT(ThemeImport)
    QML_SINGLETON
public:
    static ThemeImport *create(QQmlEngine *, QJSEngine *engine);
};

} // namespace qmltypes
