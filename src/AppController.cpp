#include "AppController.h"

#include "DragImage.h"

#include "core/Places.h"
#include "platform/macos/FileDrag.h"
#include "platform/macos/Pointer.h"
#include "platform/macos/WindowChrome.h"
#include "platform/macos/Workspace.h"

#include <QClipboard>
#include <QMouseEvent>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QQuickWindow>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QPointer>
#include <QUrl>

AppController::AppController(QObject *parent) : QObject(parent)
{
    m_releasePoll.setInterval(30);
    connect(&m_releasePoll, &QTimer::timeout, this, [this] {
        if (!platform::isPrimaryButtonDown())
            setDragging(false);
    });
}

void AppController::setDragging(bool dragging)
{
    if (dragging)
        m_releasePoll.start();
    else
        m_releasePoll.stop();
    if (dragging == m_dragging)
        return;
    m_dragging = dragging;
    emit draggingChanged();
}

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

void AppController::revealInFinder(const QStringList &paths)
{
    platform::revealInFinder(paths);
}

void AppController::copyText(const QString &text)
{
    QGuiApplication::clipboard()->setText(text);
}

QStringList AppController::localPaths(const QList<QUrl> &urls) const
{
    QStringList paths;
    for (const QUrl &url : urls) {
        if (url.isLocalFile())
            paths.append(url.toLocalFile());
    }
    return paths;
}

bool AppController::isOwnDrag(const QStringList &paths) const
{
    return m_sessions > 0 && paths == m_dragPaths;
}

bool AppController::optionKeyHeld() const
{
    return QGuiApplication::queryKeyboardModifiers().testFlag(Qt::AltModifier);
}

void AppController::startFileDrag(QQuickItem *item, const QStringList &paths)
{
    if (!item || !item->window() || paths.isEmpty() || m_dragGrab)
        return;
    m_dragGrab = item->grabToImage();
    if (!m_dragGrab)
        return;

    connect(m_dragGrab.data(), &QQuickItemGrabResult::ready, this, [this, item = QPointer<QQuickItem>(item), paths] {
        const QSharedPointer<QQuickItemGrabResult> grab = std::move(m_dragGrab);
        if (!item || !item->window() || !grab || grab->image().isNull())
            return;

        QQuickWindow *window = item->window();
        const QRectF itemRect = item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
        const bool started = platform::beginFileDrag(window, itemRect, makeDragImage(grab->image()), paths,
                                                     [this] { m_sessions = qMax(0, m_sessions - 1); });
        if (!started)
            return;
        ++m_sessions;
        m_dragPaths = paths;
        setDragging(true);

        // AppKit now owns the mouse and Qt will never see the button go up.
        // Tell the window it was released, away from any item, so the Qt Quick
        // pointer handlers let go without treating it as a click.
        const QPointF nowhere(-10000, -10000);
        QMouseEvent release(QEvent::MouseButtonRelease, nowhere, window->mapToGlobal(nowhere), Qt::LeftButton,
                            Qt::NoButton, QGuiApplication::queryKeyboardModifiers());
        QCoreApplication::sendEvent(window, &release);
    });
}
