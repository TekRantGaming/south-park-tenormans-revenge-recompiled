// Once per game frame: the guest frame rate (log and frame counter), the shader warm-up's clock and Recomp
// Achievements. Also the GPU wait that must end at shutdown.
//
// sub_82355C20 is the game's D3D swap (it calls VdSwap), so it runs once per frame the game shows. The game paces
// itself by the console's 60 Hz vblank (gpu.vsync is locked on in settings.cpp; menus and play measure 60.0), so
// there is no frame rate setting.

#include "hooks_frame.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>

#include <rex/app/app.h>
#include <rex/logging/logger.h>
#include <rex/ppc/hook.h>
#include <rex/ppc/recompiled_code.h>

#include "recomp_achievements.h"
#include "shader_prepare.h"

namespace sptr {
namespace {

using Clock = std::chrono::steady_clock;

std::atomic<float> g_fps{0.0f};

void CountGuestFrame() {
  static std::mutex mutex;
  static Clock::time_point second_start = Clock::now(), log_start = Clock::now();
  static uint64_t frames = 0, log_frames = 0;
  std::lock_guard lock(mutex);
  ++frames;
  ++log_frames;
  const auto now = Clock::now();
  const double second = std::chrono::duration<double>(now - second_start).count();
  if (second >= 1.0) {
    g_fps.store(static_cast<float>(frames / second));
    second_start = now;
    frames = 0;
  }
  const double logged = std::chrono::duration<double>(now - log_start).count();
  if (logged >= 5.0) {
    REXLOG_INFO("SPTR: guest {:.1f} FPS", log_frames / logged);
    log_start = now;
    log_frames = 0;
  }
}

}  // namespace

float GuestFps() { return g_fps.load(); }

}  // namespace sptr

REX_EXTERN(__imp__sub_82355C20);
REX_HOOK_RAW(sub_82355C20) {
  sptr::CountGuestFrame();
  sptr::OnGuestFrame();             // shader_prepare.cpp
  sptr::RecompAchievementsFrame();  // recomp_achievements.cpp
  __imp__sub_82355C20(ctx, base);
}

// Closing the window could leave the game running for ever (as in the Tower Defense port, the same Direct3D code).
// The D3D ring buffer's waits loop while the GPU's read pointer has not moved far enough, asking sub_823690E8 each
// time whether to keep waiting: 1 while the pointer moved in the last few seconds, otherwise it calls the GPU hang
// handler (sub_82371098) and starts again. At shutdown the runtime stops the GPU before the game's main thread, so
// the pointer never moves and the thread spins there with no kernel call where it could be stopped ("Guest thread
// 'Main XThread' still running after 2000 ms" for ever). Found from a minidump of the hung process. Once shutdown
// is requested, the answer is 0 (stop waiting): the frame goes on and the thread ends at its next kernel call.
REX_EXTERN(__imp__sub_823690E8);
REX_HOOK_RAW(sub_823690E8) {
  if (rex::app::IsShutdownRequested()) {
    ctx.r3.u64 = 0;
    return;
  }
  __imp__sub_823690E8(ctx, base);
}
