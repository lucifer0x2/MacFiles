#include "AppController.h"

#include "DragImage.h"

#include "core/Places.h"
#include "platform/macos/Pointer.h"
#include "platform/macos/WindowChrome.h"
#include "platform/macos/Workspace.h"

#include <QClipboard>
#include <QDrag>
#include <QMimeData>
#include <QQuickItem>
#include <QQuickItemGrabResult>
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

QString AppController::internalDragFormat() const
{
    return QStringLiteral("application/x-nautilus-macos-drag");
}

void AppController::startFileDrag(QQuickItem *item, const QStringList &paths, const QPointF &grabPoint)
{
    if (!item || paths.isEmpty() || m_dragRunning || m_dragGrab)
        return;
    m_dragGrab = item->grabToImage();
    if (!m_dragGrab)
        return;

    connect(m_dragGrab.data(), &QQuickItemGrabResult::ready, this, [this, item = QPointer<QQuickItem>(item), paths, grabPoint] {
        const QSharedPointer<QQuickItemGrabResult> grab = std::move(m_dragGrab);
        if (!item || !grab || grab->image().isNull())
            return;

        const QPixmap pixmap = makeDragPixmap(grab->image(), QSizeF(item->width(), item->height()));

        QList<QUrl> urls;
        for (const QString &path : paths)
            urls.append(QUrl::fromLocalFile(path));
        auto *data = new QMimeData;
        data->setUrls(urls);
        data->setData(internalDragFormat(), QByteArrayLiteral("1"));

        auto *drag = new QDrag(item);
        drag->setMimeData(data);
        drag->setPixmap(pixmap);
        drag->setHotSpot(grabPoint.toPoint());

        m_dragRunning = true;
        setDragging(true);
        drag->exec(Qt::CopyAction | Qt::MoveAction, Qt::MoveAction);
        m_dragRunning = false;
        setDragging(false);
    });
}
