#include "FileClipboard.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QMimeData>
#include <QUrl>

FileClipboard::FileClipboard(QObject *parent) : QObject(parent)
{
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, [this] {
        // Someone else replaced the clipboard: the pending cut is over.
        if (!m_cutPaths.isEmpty() && paths() != m_cutPaths)
            m_cutPaths.clear();
        emit changed();
    });
}

QStringList FileClipboard::paths() const
{
    QStringList result;
    const QMimeData *data = QGuiApplication::clipboard()->mimeData();
    if (!data || !data->hasUrls())
        return result;
    for (const QUrl &url : data->urls()) {
        if (url.isLocalFile())
            result.append(url.toLocalFile());
    }
    return result;
}

void FileClipboard::copy(const QStringList &paths)
{
    m_cutPaths.clear();
    put(paths);
}

void FileClipboard::cut(const QStringList &paths)
{
    m_cutPaths = paths;
    put(paths);
}

void FileClipboard::clear()
{
    m_cutPaths.clear();
    QGuiApplication::clipboard()->clear();
    emit changed();
}

void FileClipboard::put(const QStringList &paths)
{
    QList<QUrl> urls;
    for (const QString &path : paths)
        urls.append(QUrl::fromLocalFile(path));
    auto *data = new QMimeData;
    data->setUrls(urls);
    QGuiApplication::clipboard()->setMimeData(data);
    emit changed();
}
