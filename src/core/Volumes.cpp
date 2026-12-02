#include "Volumes.h"

#include <QStorageInfo>

namespace core {

QList<Volume> mountedVolumes()
{
    QList<Volume> volumes;
    const QList<QStorageInfo> mounted = QStorageInfo::mountedVolumes();
    for (const QStorageInfo &storage : mounted) {
        // macOS mounts what the user sees as a disk under /Volumes; the rest
        // are parts of the system.
        if (!storage.isValid() || !storage.isReady() || !storage.rootPath().startsWith(QLatin1String("/Volumes/")))
            continue;
        volumes.append({storage.displayName(), storage.rootPath()});
    }
    return volumes;
}

} // namespace core
