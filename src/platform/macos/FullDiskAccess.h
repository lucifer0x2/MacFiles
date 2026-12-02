#pragma once

namespace platform {

// True when macOS lets this app read what Full Disk Access protects. No API
// tells; the check reads a protected path and looks at how it is refused (see
// the .mm). When nothing on the Mac can tell, the answer is true, so the app
// does not keep asking for something it cannot confirm.
bool hasFullDiskAccess();

// Opens System Settings at Privacy & Security ▸ Full Disk Access, where the
// user turns it on. Apps cannot request it themselves.
void openFullDiskAccessSettings();

} // namespace platform
