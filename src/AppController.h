#pragma once

#include <QObject>
#include <QPointF>
#include <QSharedPointer>
#include <QTimer>
#include <QStringList>
#include <QUrl>
#include <QVariantList>

class QQuickItem;
class QQuickItemGrabResult;
class QWindow;

// The few app-level actions QML needs that are neither a model nor a theme.
class AppController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList places READ places CONSTANT)
    Q_PROPERTY(bool dragging READ isDragging NOTIFY draggingChanged)

public:
    explicit AppController(QObject *parent = nullptr);

    QVariantList places() const;

    // Returns the header bar height that centers the native window buttons.
    Q_INVOKABLE double setupMainWindow(QWindow *window);
    Q_INVOKABLE void zoom(QWindow *window);
    Q_INVOKABLE void openExternally(const QString &path); // with the default app
    Q_INVOKABLE void revealInFinder(const QStringList &paths);
    Q_INVOKABLE void copyText(const QString &text); // to the system clipboard

    // Starts a system drag of `paths`. The drag image is a picture of `item`,
    // held at `grabPoint` (item coordinates): it stays under the pointer where
    // the user grabbed it, and slides back onto the item if the drop is refused.
    // `dragging` is true from the start of the drag until the button is released.
    Q_INVOKABLE void startFileDrag(QQuickItem *item, const QStringList &paths, const QPointF &grabPoint);
    bool isDragging() const { return m_dragging; }

    // Mime type that marks a drag started by this app.
    Q_INVOKABLE QString internalDragFormat() const;
    Q_INVOKABLE QStringList localPaths(const QList<QUrl> &urls) const;

signals:
    void draggingChanged();

private:
    void setDragging(bool dragging);

    bool m_dragging = false;   // the button is still held: drives the visual feedback
    bool m_dragRunning = false; // the system drag session has not returned yet
    // The session returns only after the slide-back animation, well after the
    // release; this timer notices the release itself.
    QTimer m_releasePoll;
    QSharedPointer<QQuickItemGrabResult> m_dragGrab; // alive only until the drag starts
};
