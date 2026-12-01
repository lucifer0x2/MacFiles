#pragma once

#include <QObject>
#include <QStringList>
#include <QUrl>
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
    Q_INVOKABLE void revealInFinder(const QStringList &paths);
    Q_INVOKABLE void copyText(const QString &text); // to the system clipboard

    // Conversions for drag and drop, which speaks URLs.
    Q_INVOKABLE QStringList localPaths(const QList<QUrl> &urls) const;
    Q_INVOKABLE QStringList fileUrls(const QStringList &paths) const;
};
