#include "AppController.h"

#include "core/Places.h"
#include "platform/macos/WindowChrome.h"

#include <QDesktopServices>
#include <QUrl>

QVariantList AppController::places() const
{
    return core::standardPlaces();
}

double AppController::setupMainWindow(QWindow *window)
{
    return platform::installUnifiedTitleBar(window);
}

void AppController::zoom(QWindow *window)
{
    platform::zoomWindow(window);
}

void AppController::openExternally(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}
