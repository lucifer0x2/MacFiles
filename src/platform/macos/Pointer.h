#pragma once

namespace platform {

// True while the primary mouse button is held, also during a system drag,
// when Qt itself receives no mouse events.
bool isPrimaryButtonDown();

} // namespace platform
