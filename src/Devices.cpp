#include "Devices.h"

#include "platform/macos/Workspace.h"

#include <QtConcurrentRun>

#include <utility>

Devices::Devices(QObject *parent) : QObject(parent)
{
    m_volumes = core::mountedVolumes;
    m_ejectable = platform::isEjectable;
    m_eject = platform::ejectVolume;
    m_watcher.addPath(QStringLiteral("/Volumes"));
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &Devices::refresh);
    refresh();
}

void Devices::setSources(VolumeSource volumes, EjectableFunction ejectable, EjectFunction eject)
{
    m_volumes = std::move(volumes);
    m_ejectable = std::move(ejectable);
    m_eject = std::move(eject);
    refresh();
}

void Devices::refresh()
{
    const auto entry = [](const QString &name, const char *icon, const QString &path, bool ejectable) {
        return QVariantMap{{QStringLiteral("name"), name}, {QStringLiteral("icon"), QString::fromLatin1(icon)},
                           {QStringLiteral("path"), path}, {QStringLiteral("ejectable"), ejectable}};
    };
    QVariantList list{entry(QStringLiteral("File System"), "drive-harddisk-symbolic", QStringLiteral("/"), false)};
    const QList<core::Volume> volumes = m_volumes();
    for (const core::Volume &volume : volumes) {
        const bool ejectable = m_ejectable(volume.path);
        list.append(entry(volume.name, ejectable ? "drive-removable-media-symbolic" : "drive-harddisk-symbolic",
                          volume.path, ejectable));
    }
    if (list == m_list)
        return;
    m_list = list;
    emit listChanged();
}

QString Devices::nameOf(const QString &path) const
{
    for (const QVariant &device : m_list) {
        const QVariantMap map = device.toMap();
        if (map.value(QStringLiteral("path")).toString() == path)
            return map.value(QStringLiteral("name")).toString();
    }
    return path;
}

void Devices::eject(const QString &path)
{
    // Unmounting waits for the disk; keep the window responsive meanwhile. The
    // result comes back on this object's thread, and not at all once it is gone:
    // an eject can outlast the window when the app quits.
    (void)QtConcurrent::run([path, eject = m_eject] {
        QString error;
        const bool done = eject(path, &error);
        return std::pair{done, error};
    }).then(this, [this, name = nameOf(path)](const std::pair<bool, QString> &result) {
        refresh();
        if (result.first)
            emit ejected(name);
        else
            emit ejectFailed(name, result.second);
    });
}
