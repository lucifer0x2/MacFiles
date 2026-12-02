#pragma once

#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QSharedPointer>
#include <QTimer>
#include <QStringList>
#include <QUrl>
#include <QVariantList>

#include <functional>

class QQuickItem;
class QQuickItemGrabResult;
#include <QWindow>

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
    // Room the native window buttons take at the window's left edge.
    Q_INVOKABLE double windowButtonsWidth(QWindow *window);
    Q_INVOKABLE void zoom(QWindow *window);
    Q_INVOKABLE void openExternally(const QString &path); // with the default app
    // Replaces the system's opening, so tests launch nothing.
    void setOpenFunction(std::function<void(const QString &path)> function) { m_openFunction = std::move(function); }
    Q_INVOKABLE void revealInFinder(const QStringList &paths);
    Q_INVOKABLE void copyText(const QString &text); // to the system clipboard

    // Starts a system drag of `paths` with a picture of `item`. The picture
    // sits exactly over the item, so it stays under the pointer where the
    // user grabbed it and slides back onto the item if the drop is refused.
    // Returns at once; several drags may be in flight.
    Q_INVOKABLE void startFileDrag(QQuickItem *item, const QStringList &paths);
    // True from the start of a drag until the mouse button is released.
    bool isDragging() const { return m_dragging; }
    // True when `paths` is what this app is dragging right now.
    Q_INVOKABLE bool isOwnDrag(const QStringList &paths) const;
    Q_INVOKABLE bool optionKeyHeld() const;

    Q_INVOKABLE QStringList localPaths(const QList<QUrl> &urls) const;

signals:
    void draggingChanged();

private:
    void setDragging(bool dragging);

    bool m_dragging = false; // the button is still held: drives the visual feedback
    int m_sessions = 0;      // native drag sessions that have not ended yet
    QStringList m_dragPaths; // what the latest session carries
    QPointer<QWindow> m_dragWindow;
    // A session ends only after its slide-back animation, well after the
    // release; this timer notices the release itself.
    QTimer m_releasePoll;
    QSharedPointer<QQuickItemGrabResult> m_dragGrab; // alive only until the drag starts
    std::function<void(const QString &)> m_openFunction;
};
