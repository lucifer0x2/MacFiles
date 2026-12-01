#pragma once

#include <QStringList>

namespace platform {

// Opens Finder windows with the given files or folders selected.
void revealInFinder(const QStringList &paths);

} // namespace platform
