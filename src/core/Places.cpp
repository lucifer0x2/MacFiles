#include "Places.h"

#include <QDir>
#include <QStandardPaths>

namespace core {

QVariantList standardPlaces()
{
    struct Place {
        const char *name;
        const char *icon;
        QStandardPaths::StandardLocation location;
    };
    static const Place places[] = {
        {"Home", "user-home-symbolic", QStandardPaths::HomeLocation},
        {"Desktop", "user-desktop-symbolic", QStandardPaths::DesktopLocation},
        {"Documents", "folder-documents-symbolic", QStandardPaths::DocumentsLocation},
        {"Downloads", "folder-download-symbolic", QStandardPaths::DownloadLocation},
        {"Pictures", "folder-pictures-symbolic", QStandardPaths::PicturesLocation},
    };

    QVariantList list;
    for (const Place &place : places) {
        const QString path = QStandardPaths::writableLocation(place.location);
        if (path.isEmpty() || !QDir(path).exists())
            continue;
        list.append(QVariantMap{{QStringLiteral("name"), QString::fromLatin1(place.name)},
                                {QStringLiteral("icon"), QString::fromLatin1(place.icon)},
                                {QStringLiteral("path"), path}});
    }
    return list;
}

} // namespace core
