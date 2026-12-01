#pragma once

#include <QObject>
#include <QVariantList>

class QWindow;

// The few app-level actions QML needs that are neither a model nor a theme.
class AppController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList places READ places CONSTANT)

public:
    using QObject::QObject;

    QVariantList places() const;

    // Returns the header bar height that centers the native window buttons.
    Q_INVOKABLE double setupMainWindow(QWindow *window);
    Q_INVOKABLE void zoom(QWindow *window);
    Q_INVOKABLE void openExternally(const QString &path); // with the default app
};
