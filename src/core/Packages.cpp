#include "Packages.h"

#include <QHash>
#include <QMutex>

namespace core {

namespace {

// Past this many remembered extensions the cache starts over: odd folder
// names ("2024.01.05 notes") give odd extensions.
constexpr qsizetype kMaxExtensions = 1024;

struct PackageCache {
    QMutex lock;
    PackageKindFunction function;
    QHash<QString, PackageKind> byExtension; // lower case
};

PackageCache &cache()
{
    static PackageCache instance;
    return instance;
}

PackageKind fallbackKind(const QString &extension)
{
    if (!knownPackageExtensions().contains(extension))
        return {};
    return {true, extension == QLatin1String("app") ? QStringLiteral("Application") : QStringLiteral("Package")};
}

} // namespace

const QStringList &knownPackageExtensions()
{
    static const QStringList extensions{
        QStringLiteral("app"),     QStringLiteral("appex"), QStringLiteral("bundle"),        QStringLiteral("plugin"),
        QStringLiteral("kext"),    QStringLiteral("xpc"),   QStringLiteral("photoslibrary"), QStringLiteral("musiclibrary"),
        QStringLiteral("rtfd"),    QStringLiteral("pkg"),   QStringLiteral("mpkg"),
    };
    return extensions;
}

void setPackageKindFunction(PackageKindFunction function)
{
    PackageCache &packages = cache();
    const QMutexLocker locker(&packages.lock);
    packages.function = std::move(function);
    packages.byExtension.clear();
}

PackageKind packageKindOf(const QFileInfo &info)
{
    if (!info.isDir())
        return {};
    const QString extension = info.suffix().toLower();
    if (extension.isEmpty())
        return {};
    PackageCache &packages = cache();
    PackageKindFunction function;
    {
        const QMutexLocker locker(&packages.lock);
        const auto found = packages.byExtension.constFind(extension);
        if (found != packages.byExtension.cend())
            return *found;
        function = packages.function;
    }
    // Asked outside the lock: the platform's answer can take a moment.
    const PackageKind kind = function ? function(extension) : fallbackKind(extension);
    const QMutexLocker locker(&packages.lock);
    if (packages.byExtension.size() >= kMaxExtensions)
        packages.byExtension.clear();
    packages.byExtension.insert(extension, kind);
    return kind;
}

QString packageIconName(const QFileInfo &info)
{
    return info.suffix().compare(QLatin1String("app"), Qt::CaseInsensitive) == 0
        ? QStringLiteral("application-x-executable")
        : QStringLiteral("package-x-generic");
}

} // namespace core
