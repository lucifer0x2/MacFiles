#pragma once

#include <QFileInfo>
#include <QMimeType>
#include <QString>

namespace core {

// The Adwaita icon for a file or folder, by name. The answer is always one of
// the full-color icons shipped in assets/icons.
QString iconNameFor(const QFileInfo &info, const QMimeType &mime);

} // namespace core
