#pragma once

#include <rex/settings_registry.h>

namespace rex::ui {
class IUISystem;
}

namespace sptr {

// F2 (frame counter), F11 and Alt+Enter (fullscreen) while playing, and the frame counter itself (hotkeys.cpp).
// OnInit, with a window.
void AddHotkeys(rex::ui::IUISystem& ui, rex::SettingsRegistry& registry);

}  // namespace sptr
