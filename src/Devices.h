#pragma once

#include "core/Volumes.h"

#include <QFileSystemWatcher>
#include <QObject>
#include <QVariantList>

#include <functional>

// The sidebar's disks: the file system, then every mounted volume. The list
// follows mounts and unmounts. Volumes that can be removed can be ejected.
class Devices : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList list READ list NOTIFY listChanged) // {name, icon, path, ejectable}

public:
    using VolumeSource = std::function<QList<core::Volume>()>;
    using EjectableFunction = std::function<bool(const QString &path)>;
    using EjectFunction = std::function<bool(const QString &path, QString *error)>;

    explicit Devices(QObject *parent = nullptr);

    QVariantList list() const { return m_list; }

    // Unmounts the volume at `path` in the background; `ejected` or
    // `ejectFailed` follows, unless this object is destroyed first.
    Q_INVOKABLE void eject(const QString &path);
    Q_INVOKABLE void refresh();

    // Tests replace the system's volumes and the unmounting.
    void setSources(VolumeSource volumes, EjectableFunction ejectable, EjectFunction eject);

signals:
    void listChanged();
    void ejected(const QString &name);
    void ejectFailed(const QString &name, const QString &message);

private:
    QString nameOf(const QString &path) const;

    VolumeSource m_volumes;
    EjectableFunction m_ejectable;
    EjectFunction m_eject;
    QVariantList m_list;
    QFileSystemWatcher m_watcher; // of the folder volumes are mounted in
};
