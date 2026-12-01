#include "AppController.h"

#include "core/Places.h"
#include "platform/macos/WindowChrome.h"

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
