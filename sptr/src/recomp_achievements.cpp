// Recomp Achievements (https://github.com/elripalda/RecompAchievements): the game's own Xbox 360 achievements,
// passed on to RecompLauncher as they unlock, for its profiles, Beaten and Mastered games and leaderboards. This
// follows the SDK's ReXGlue bridge (sdk/bridges/rexglue.cpp) from the game's side: the achievement list ReXGlue
// read from the XEX, the unlocks the player already had, then each new unlock.
//
// Built in when third_party/rl-achievements is there (sptr/CMakeLists.txt sets SPTR_RECOMP_ACHIEVEMENTS). Started
// without RecompLauncher the library does nothing. ReXGlue's own pop up stays: v0.12 has no way for the game to
// hide it when RecompLauncher shows its own (rl_ach_quiet_toasts).

#include "recomp_achievements.h"

#if SPTR_RECOMP_ACHIEVEMENTS
#include <rl_achievements.h>

#include <rex/logging/logger.h>
#include <rex/xam/achievement_manager.h>
#endif

namespace sptr {

#if SPTR_RECOMP_ACHIEVEMENTS

void ConnectRecompAchievements(rex::xam::IAchievementManager& achievements) {
  const auto list = achievements.ListAchievements();
  // The names, descriptions and gamerscore: the launcher cannot read them from the XEX.
  for (const auto& a : list) rl_ach_native_define(a.id, a.label.c_str(), a.description.c_str(), a.gamerscore);
  if (!rl_ach_init("x360", nullptr, nullptr)) return;  // not started by RecompLauncher
  // Unlocks from before: sent once, kept as earlier (Casual) by the launcher.
  int earlier = 0;
  for (const auto& a : list)
    if (achievements.IsUnlocked(a.id)) {
      rl_ach_native_earlier(a.id);
      ++earlier;
    }
  REXLOG_INFO("SPTR: Recomp Achievements connected ({} achievements, {} unlocked before)", list.size(), earlier);
}

void RecompAchievementUnlocked(uint32_t id) { rl_ach_native(id); }
void RecompAchievementsFrame() { rl_ach_frame(); }
void DisconnectRecompAchievements() { rl_ach_shutdown(); }

#else

void ConnectRecompAchievements(rex::xam::IAchievementManager&) {}
void RecompAchievementUnlocked(uint32_t) {}
void RecompAchievementsFrame() {}
void DisconnectRecompAchievements() {}

#endif

}  // namespace sptr
