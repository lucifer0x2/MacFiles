#include "AppController.h"

#include "core/Places.h"
#include "platform/macos/WindowChrome.h"
#include "platform/macos/Workspace.h"

#include <QClipboard>
#include <QDrag>
#include <QMimeData>
#include <QPainter>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QPointer>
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
    if (!item || paths.isEmpty() || m_dragging || m_dragGrab)
        return;
    m_dragGrab = item->grabToImage();
    if (!m_dragGrab)
        return;

    connect(m_dragGrab.data(), &QQuickItemGrabResult::ready, this, [this, item = QPointer<QQuickItem>(item), paths, grabPoint] {
        const QSharedPointer<QQuickItemGrabResult> grab = std::move(m_dragGrab);
        if (!item || !grab || grab->image().isNull())
            return;

        // The grab is in device pixels. Telling the pixmap so keeps the drag
        // image the size of the item instead of twice as large on Retina.
        QImage image(grab->image().size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setOpacity(0.8);
        painter.drawImage(0, 0, grab->image());
        painter.end();
        QPixmap pixmap = QPixmap::fromImage(image);
        pixmap.setDevicePixelRatio(image.width() / qMax<qreal>(1.0, item->width()));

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

        m_dragging = true;
        emit draggingChanged();
        drag->exec(Qt::CopyAction | Qt::MoveAction, Qt::MoveAction);
        m_dragging = false;
        emit draggingChanged();
    });
}
