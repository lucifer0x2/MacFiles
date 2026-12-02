#include "ItemProperties.h"

#include "FileIcons.h"
#include "FileSystem.h"
#include "Packages.h"

#include <QCoreApplication>
#include <QDirIterator>
#include <QFileInfo>
#include <QLocale>
#include <QMimeDatabase>
#include <QPointer>
#include <QtConcurrentRun>

namespace core {

namespace {

QString date(const QDateTime &time)
{
    // The day in full, the time without seconds and zone.
    const QLocale locale;
    return time.isValid() ? locale.toString(time.date(), QLocale::LongFormat) + QLatin1Char(' ')
                                + locale.toString(time.time(), QLocale::ShortFormat)
                          : QString();
}

QString accessOf(const QFileInfo &info)
{
    if (info.isReadable())
        return info.isWritable() ? QStringLiteral("Read and write") : QStringLiteral("Read-only");
    return info.isWritable() ? QStringLiteral("Write-only") : QStringLiteral("None");
}

ItemProperties::ImageSizeFunction &imageSizeFunction()
{
    static ItemProperties::ImageSizeFunction function;
    return function;
}

QString pixels(int count)
{
    return count == 1 ? QStringLiteral("1 pixel") : QStringLiteral("%1 pixels").arg(QLocale().toString(count));
}

} // namespace

void ItemProperties::setImageSizeFunction(ImageSizeFunction function)
{
    imageSizeFunction() = std::move(function);
}

ItemProperties::ItemProperties(QObject *parent) : QObject(parent) {}

ItemProperties::~ItemProperties()
{
    cancel();
}

void ItemProperties::cancel()
{
    if (m_cancel)
        *m_cancel = true;
    m_cancel.reset();
}

void ItemProperties::setPaths(const QStringList &paths)
{
    cancel();
    m_paths = paths;
    m_title = m_iconName = m_thumbnail = m_kind = m_location = m_modified = m_created = m_accessed = m_access = QString();
    m_bytes = m_inside = 0;
    m_imageSize = QSize();
    m_busy = m_hasFolders = m_package = false;

    static const QMimeDatabase types;
    QStringList folders;
    QStringList packages; // walked for their size, but each is one item, as in Finder
    for (const QString &path : paths) {
        const QFileInfo info(path);
        if (info.isDir() && !info.isSymLink())
            (packageKindOf(info).package ? packages : folders).append(path);
        else
            m_bytes += fs::ownSize(info); // a link counts as itself, not its target
    }
    m_hasFolders = !folders.isEmpty();

    if (paths.size() == 1) {
        const QFileInfo info(paths.first());
        const bool folder = info.isDir();
        const QMimeType type = folder ? QMimeType() : types.mimeTypeForFile(info);
        m_title = info.fileName().isEmpty() ? info.absoluteFilePath() : info.fileName();
        m_iconName = iconNameFor(info, type);
        if (!folder && type.name().startsWith(QLatin1String("image/"))) {
            m_thumbnail = QString::number(info.lastModified().toMSecsSinceEpoch()) + QLatin1Char('/') + info.absoluteFilePath();
            if (imageSizeFunction())
                m_imageSize = imageSizeFunction()(info.absoluteFilePath());
        }
        m_kind = folder ? QStringLiteral("Folder") : type.comment();
        if (const PackageKind package = packageKindOf(info); package.package) {
            // Shown as one item, with the picture the platform gives it.
            m_package = true;
            m_kind = package.description;
            m_iconName = packageIconName(info);
            m_thumbnail = QString::number(info.lastModified().toMSecsSinceEpoch()) + QLatin1Char('/') + info.absoluteFilePath();
        }
        m_modified = date(info.lastModified());
        m_created = date(info.birthTime());
        m_accessed = date(info.lastRead());
        m_access = accessOf(info);
    } else if (!paths.isEmpty()) {
        m_title = QStringLiteral("%1 items").arg(paths.size());
    }
    if (!paths.isEmpty())
        m_location = QFileInfo(paths.first()).absolutePath();

    if (!folders.isEmpty() || !packages.isEmpty())
        count(folders, packages);
    emit changed();
}

// Adds up what the folders and packages hold, off the main thread; only the
// folders' items are counted. Symbolic links are counted as items, not followed.
void ItemProperties::count(const QStringList &folders, const QStringList &packages)
{
    m_busy = true;
    m_cancel = std::make_shared<std::atomic<bool>>(false);
    (void)QtConcurrent::run([self = QPointer<ItemProperties>(this), folders, packages, cancel = m_cancel] {
        qint64 bytes = 0, items = 0;
        const auto walk = [&](const QString &root, bool countItems) {
            QDirIterator entries(root, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                                 QDirIterator::Subdirectories);
            while (entries.hasNext() && !*cancel) {
                const QFileInfo info = entries.nextFileInfo();
                if (countItems)
                    ++items;
                if (!info.isDir() || info.isSymLink())
                    bytes += fs::ownSize(info);
            }
        };
        for (const QString &folder : folders)
            walk(folder, true);
        for (const QString &package : packages)
            walk(package, false);
        QMetaObject::invokeMethod(qApp, [self, cancel, bytes, items] {
            if (!self || *cancel)
                return;
            self->m_bytes += bytes;
            self->m_inside = items;
            self->m_busy = false;
            emit self->changed();
        }, Qt::QueuedConnection);
    });
}

QString ItemProperties::size() const
{
    if (m_paths.isEmpty())
        return {};
    return m_busy ? QStringLiteral("Calculating…") : QLocale().formattedDataSize(m_bytes);
}

QString ItemProperties::imageWidth() const
{
    return m_imageSize.isValid() ? pixels(m_imageSize.width()) : QString();
}

QString ItemProperties::imageHeight() const
{
    return m_imageSize.isValid() ? pixels(m_imageSize.height()) : QString();
}

QString ItemProperties::contents() const
{
    if (!m_hasFolders || m_busy || m_package) // a package is one item, as in Finder
        return {};
    return m_inside == 1 ? QStringLiteral("1 item") : QStringLiteral("%1 items").arg(m_inside);
}

} // namespace core
