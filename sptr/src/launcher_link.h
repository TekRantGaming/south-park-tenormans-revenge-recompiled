#pragma once

#include <cstdint>

namespace sptr {

// `user` is the controller slot polled; `buttons` its physical buttons (before
// remapping), valid when `connected`.
void ReturnToLauncherTick(uint32_t user, bool connected, uint16_t buttons);

}  // namespace sptr
