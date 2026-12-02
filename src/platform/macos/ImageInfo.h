#pragma once

#include <QSize>
#include <QString>

namespace platform {

// The pixel size of the image at `path` as it is shown, that is after its
// EXIF orientation, read from the file's header with ImageIO (no decoding).
// Returns an invalid size when the file is not an image ImageIO can read.
QSize imagePixelSize(const QString &path);

} // namespace platform
