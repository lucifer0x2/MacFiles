#include "Places.h"

#include <QDir>

namespace core {

QString trashPath(const QString &home)
{
    return QDir::cleanPath(home + QStringLiteral("/.Trash"));
}

QVariantList standardPlaces(const QString &home)
{
    struct Place {
        const char *name;
        const char *icon;
        const char *folder; // inside the home folder; empty for the home folder itself
    };
    static const Place places[] = {
        {"Home", "user-home-symbolic", ""},
        {"Desktop", "user-desktop-symbolic", "Desktop"},
        {"Documents", "folder-documents-symbolic", "Documents"},
        {"Downloads", "folder-download-symbolic", "Downloads"},
        {"Pictures", "folder-pictures-symbolic", "Pictures"},
    };

    QVariantList list;
    for (const Place &place : places) {
        // From `home`, not QStandardPaths: on macOS that always answers for the logged-in
        // user, so a test instance with a home folder of its own would list the real ones.
        // The folders keep these English names on disk; Finder only shows them translated.
        const QString path = *place.folder ? QDir(home).filePath(QString::fromLatin1(place.folder)) : QDir::cleanPath(home);
        if (path.isEmpty() || !QDir(path).exists())
            continue;
        list.append(QVariantMap{{QStringLiteral("name"), QString::fromLatin1(place.name)},
                                {QStringLiteral("icon"), QString::fromLatin1(place.icon)},
                                {QStringLiteral("path"), path}});
    }
    if (QDir(trashPath(home)).exists()) {
        list.append(QVariantMap{{QStringLiteral("name"), QStringLiteral("Trash")},
                                {QStringLiteral("icon"), QStringLiteral("user-trash-symbolic")},
                                {QStringLiteral("path"), trashPath(home)}});
    }
    return list;
}

} // namespace core
