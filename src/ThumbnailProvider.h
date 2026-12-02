#pragma once

#include <QQuickImageProvider>

// Serves `image://thumbnail/<stamp>/<path>`: the image file at `path`, read
// on a worker thread and scaled down to the requested size while decoding.
// A folder at `path` is a package (an application or alike); its picture is
// the icon the platform gives it.
// `stamp` is the file's modification time; it is not read here, it only makes
// the URL change when the file does, so a stale picture is never reused.
class ThumbnailProvider : public QQuickImageProvider
{
public:
    ThumbnailProvider();

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

    static QString pathFromId(const QString &id);
};
