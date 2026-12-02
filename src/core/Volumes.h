#pragma once

#include <QList>
#include <QString>

namespace core {

struct Volume {
    QString name;
    QString path; // where it is mounted
};

// Disks and images mounted next to the start-up disk, in mount order. The
// start-up disk itself, "/", is not in the list.
QList<Volume> mountedVolumes();

} // namespace core
