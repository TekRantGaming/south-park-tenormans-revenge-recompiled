#pragma once

#include <rex/utility.h>

namespace rex::ui {
class IUISystem;
}
namespace rex::xam {
class IAchievementManager;
}

namespace sptr {

// The SDK's achievement pop up in the Xbox 360's shape (OnInit, with a window).
void StyleAchievementPopUp(rex::ui::IUISystem& ui);

// Plays the TRG chime with each unlock the SDK shows (sptr_achievement_sound, sptr_achievement_volume). Keep the guard
// while the title runs.
rex::ScopeGuard ListenForAchievements(rex::xam::IAchievementManager& achievements);

}  // namespace sptr
