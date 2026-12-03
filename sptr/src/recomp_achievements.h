#pragma once

#include <cstdint>

namespace rex::xam {
class IAchievementManager;
}

namespace sptr {

// Recomp Achievements (recomp_achievements.cpp): nothing unless built with third_party/rl-achievements and started
// by RecompLauncher.
void ConnectRecompAchievements(rex::xam::IAchievementManager& achievements);  // when the title launches
void RecompAchievementUnlocked(uint32_t id);                                    // each unlock
void RecompAchievementsFrame();                                                 // once per guest frame
void DisconnectRecompAchievements();                                            // at exit

}  // namespace sptr
