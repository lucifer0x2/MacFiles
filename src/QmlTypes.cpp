#include "QmlTypes.h"

#include "QmlRegistration.h"

#include <QHash>
#include <QJSEngine>

namespace qmltypes {
namespace {

QmlBackend s_current{};
// The set each live engine was given; an engine never sees objects of another set.
QHash<const QJSEngine *, QmlBackend> s_engines;

const QmlBackend &backendFor(QJSEngine *engine)
{
    auto it = s_engines.constFind(engine);
    if (it == s_engines.constEnd()) {
        it = s_engines.insert(engine, s_current);
        QObject::connect(engine, &QObject::destroyed, [engine] { s_engines.remove(engine); });
    }
    return *it;
}

// The engine must not take the object: it belongs to whoever called registerQmlBackend.
template <typename T>
T *handOut(T *object)
{
    Q_ASSERT_X(object, "qmltypes", "registerQmlBackend was not called before the engine loaded the UI");
    if (object)
        QJSEngine::setObjectOwnership(object, QJSEngine::CppOwnership);
    return object;
}

} // namespace

void setBackend(const QmlBackend &backend)
{
    s_current = backend;
}

theme::ThemeManager *ThemeManagerForeign::create(QQmlEngine *, QJSEngine *engine)
{
    return handOut(backendFor(engine).themes);
}

core::FolderModel *FolderForeign::create(QQmlEngine *, QJSEngine *engine)
{
    return handOut(backendFor(engine).folder);
}

core::FileOperations *FileOpsForeign::create(QQmlEngine *, QJSEngine *engine)
{
    return handOut(backendFor(engine).operations);
}

FileClipboard *ClipboardForeign::create(QQmlEngine *, QJSEngine *engine)
{
    return handOut(backendFor(engine).clipboard);
}

AppController *AppForeign::create(QQmlEngine *, QJSEngine *engine)
{
    return handOut(backendFor(engine).controller);
}

ViewSettings *ViewSettingsForeign::create(QQmlEngine *, QJSEngine *engine)
{
    return handOut(backendFor(engine).view);
}

Devices *DevicesForeign::create(QQmlEngine *, QJSEngine *engine)
{
    return handOut(backendFor(engine).devices);
}

Bookmarks *BookmarksForeign::create(QQmlEngine *, QJSEngine *engine)
{
    return handOut(backendFor(engine).bookmarks);
}

TrashBin *TrashForeign::create(QQmlEngine *, QJSEngine *engine)
{
    return handOut(backendFor(engine).trash);
}

DiskAccess *DiskAccessForeign::create(QQmlEngine *, QJSEngine *engine)
{
    return handOut(backendFor(engine).access);
}

IconThemes *IconThemesForeign::create(QQmlEngine *, QJSEngine *engine)
{
    return handOut(backendFor(engine).icons);
}

ThemeImport *ThemeImportForeign::create(QQmlEngine *, QJSEngine *engine)
{
    return handOut(backendFor(engine).themeImport);
}

} // namespace qmltypes
