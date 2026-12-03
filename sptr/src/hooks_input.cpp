// Controller options from the launcher (TRG Launcher 3.0), applied to what the
// game reads from the pad.
//
// In default.xex 0.0.0.1:
//   sub_82341868  XInputGetState(user r3, XINPUT_STATE* r4): the XDK's, linked into the title; it tail-calls
//                 XamInputGetState(user, 1, state). The game's only pad read, menus and play alike (it never
//                 asks for keystrokes)
//   sub_82341878  XInputSetState(user r3, XINPUT_VIBRATION* r4), calls XamInputSetState
//
// After the game's own read, the state is changed here:
//   sptr.remap_<button>     the button (or trigger) a physical button acts as
//   sptr.deadzone           percent of each stick's travel that is ignored
//   sptr.invert_x / _y      the right stick turned round
//   sptr.stick_sensitivity  right stick speed in percent
//   sptr.vibration          rumble strength in percent (the game's own values are put back after the call)
// With every option at its default the state is left exactly as the game read it.
//
// XINPUT_STATE (big endian): +0 packet number, +4 buttons, +6 left trigger,
// +7 right trigger, +8/+10 left stick x/y, +12/+14 right stick x/y.
//
// Every Xam input call goes through one lock: the runtime's input system is not
// safe to call from two threads at once.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include <rex/logging/logger.h>
#include <rex/ppc/hook.h>
#include <rex/ppc/recompiled_code.h>

#include "launcher_link.h"
#include "settings.h"
#include "shader_prepare.h"

namespace sptr {
namespace {

// Recursive: a hooked input function may call another hooked one on the same thread.
std::recursive_mutex g_xam_input;

uint16_t Load16(const uint8_t* base, uint32_t a) { return uint16_t(base[a] << 8 | base[a + 1]); }
void Store16(uint8_t* base, uint32_t a, uint16_t v) {
  base[a] = uint8_t(v >> 8);
  base[a + 1] = uint8_t(v);
}
void Store32(uint8_t* base, uint32_t a, uint32_t v) {
  for (int i = 0; i < 4; ++i) base[a + i] = uint8_t(v >> (24 - 8 * i));
}

struct Button {
  const char* name;
  uint16_t mask;  // 0 for the triggers
  int trigger;    // -1, or 0 left / 1 right
};
const Button kButtons[] = {
    {"a", 0x1000, -1},     {"b", 0x2000, -1},    {"x", 0x4000, -1},  {"y", 0x8000, -1},
    {"lb", 0x0100, -1},    {"rb", 0x0200, -1},   {"lt", 0, 0},       {"rt", 0, 1},
    {"start", 0x0010, -1}, {"back", 0x0020, -1}, {"ls", 0x0040, -1}, {"rs", 0x0080, -1},
};

std::string Remap(int i) {
  auto& s = Settings();
  switch (i) {
    case 0: return s.remap_a.Get();
    case 1: return s.remap_b.Get();
    case 2: return s.remap_x.Get();
    case 3: return s.remap_y.Get();
    case 4: return s.remap_lb.Get();
    case 5: return s.remap_rb.Get();
    case 6: return s.remap_lt.Get();
    case 7: return s.remap_rt.Get();
    case 8: return s.remap_start.Get();
    case 9: return s.remap_back.Get();
    case 10: return s.remap_ls.Get();
    default: return s.remap_rs.Get();
  }
}

void ApplyRemap(uint8_t* base, uint32_t state) {
  std::string to[12];
  bool identity = true;
  for (int i = 0; i < 12; ++i) {
    to[i] = Remap(i);
    identity = identity && to[i] == kButtons[i].name;
  }
  if (identity) return;
  const uint16_t in_buttons = Load16(base, state + 4);
  const uint8_t in_trig[2] = {base[state + 6], base[state + 7]};
  uint16_t out_buttons = in_buttons & 0x000F;  // the D pad is not remapped
  uint8_t out_trig[2] = {0, 0};
  for (int i = 0; i < 12; ++i) {
    const Button& src = kButtons[i];
    const uint8_t amount = src.trigger >= 0 ? in_trig[src.trigger] : ((in_buttons & src.mask) ? 255 : 0);
    if (!amount) continue;
    for (const Button& dst : kButtons) {
      if (to[i] != dst.name) continue;
      if (dst.trigger >= 0) {
        out_trig[dst.trigger] = std::max(out_trig[dst.trigger], amount);
      } else if (amount > 30) {  // XINPUT_GAMEPAD_TRIGGER_THRESHOLD
        out_buttons |= dst.mask;
      }
    }
  }
  Store16(base, state + 4, out_buttons);
  base[state + 6] = out_trig[0];
  base[state + 7] = out_trig[1];
}

void ApplyDeadzone(uint8_t* base, uint32_t x_addr, int percent) {
  if (percent <= 0) return;
  const float x = int16_t(Load16(base, x_addr)), y = int16_t(Load16(base, x_addr + 2));
  const float mag = std::sqrt(x * x + y * y) / 32767.0f, dz = std::min(percent, 90) / 100.0f;
  float scale = 0.0f;
  if (mag > dz) scale = std::min(1.0f, (mag - dz) / (1.0f - dz)) / mag;
  Store16(base, x_addr, uint16_t(int16_t(std::clamp(x * scale, -32768.0f, 32767.0f))));
  Store16(base, x_addr + 2, uint16_t(int16_t(std::clamp(y * scale, -32768.0f, 32767.0f))));
}

void ApplyCameraStick(uint8_t* base, uint32_t state) {
  const int sens = Settings().stick_sensitivity.Get();
  const bool ix = Settings().invert_x.Get(), iy = Settings().invert_y.Get();
  if (sens == 100 && !ix && !iy) return;
  for (int axis = 0; axis < 2; ++axis) {
    const uint32_t a = state + 12 + axis * 2;
    float v = int16_t(Load16(base, a)) * (sens / 100.0f);
    if ((axis == 0 && ix) || (axis == 1 && iy)) v = -v;
    Store16(base, a, uint16_t(int16_t(std::clamp(v, -32767.0f, 32767.0f))));
  }
}

// Test aid: SPTR_DEV_INPUT="10:start;13:a;18:dpad_right:4" holds each button for
// 150 ms (or the seconds after a second colon) at that many seconds after the game first reads the pad, as a
// connected pad, so a test run reaches menus without the player's keyboard or
// controller. Ignored unless the variable is set.
struct DevPress {
  double at;
  uint16_t mask;
  double hold;
};
const std::vector<DevPress>& DevScript() {
  static const std::vector<DevPress> script = [] {
    static const struct {
      const char* name;
      uint16_t mask;
    } kNames[] = {{"dpad_up", 0x0001}, {"dpad_down", 0x0002}, {"dpad_left", 0x0004}, {"dpad_right", 0x0008},
                  {"start", 0x0010},   {"back", 0x0020},      {"ls", 0x0040},        {"rs", 0x0080},
                  {"lb", 0x0100},      {"rb", 0x0200},        {"a", 0x1000},         {"b", 0x2000},
                  {"x", 0x4000},       {"y", 0x8000}};
    std::vector<DevPress> out;
    const char* env = nullptr;
#if SPTR_DEV_AIDS  // test builds only (RelWithDebInfo)
    env = std::getenv("SPTR_DEV_INPUT");
#endif
    if (!env) env = WarmupScript();  // building shaders: the warm-up's presses (shader_prepare.cpp)
    if (!env) return out;
    const std::string s(env);
    for (size_t pos = 0; pos < s.size();) {
      size_t end = s.find(';', pos);
      if (end == std::string::npos) end = s.size();
      const std::string item = s.substr(pos, end - pos);
      pos = end + 1;
      const size_t colon = item.find(':');
      if (colon == std::string::npos) continue;
      const size_t colon2 = item.find(':', colon + 1);
      const std::string button = item.substr(colon + 1, colon2 == std::string::npos ? std::string::npos : colon2 - colon - 1);
      const double hold = colon2 == std::string::npos ? 0.15 : std::atof(item.substr(colon2 + 1).c_str());
      for (const auto& n : kNames)
        if (button == n.name) out.push_back({std::atof(item.substr(0, colon).c_str()), n.mask, hold});
    }
    return out;
  }();
  return script;
}

uint16_t DevButtons() {
  const auto& script = DevScript();
  if (script.empty()) return 0;
  using Clock = std::chrono::steady_clock;
  static const Clock::time_point start = Clock::now();
  const double t = std::chrono::duration<double>(Clock::now() - start).count();
  uint16_t mask = 0;
  for (const auto& p : script)
    if (t >= p.at && t < p.at + p.hold) mask |= p.mask;
  static uint16_t last = 0;
  if (mask != last) REXLOG_INFO("SPTR: scripted input {:04X} at {:.2f}s", mask, t);
  last = mask;
  return mask;
}

}  // namespace
}  // namespace sptr

REX_EXTERN(__imp__sub_82341868);
REX_HOOK_RAW(sub_82341868) {
  const uint32_t state = ctx.r4.u32;
  const uint32_t user = ctx.r3.u32;
  {
    std::lock_guard lock(sptr::g_xam_input);
    __imp__sub_82341868(ctx, base);
  }
  if (!sptr::DevScript().empty() && state && user == 0) {
    // Act as a connected pad even without one, with the scripted presses.
    if (ctx.r3.u32 != 0) {
      std::memset(base + state, 0, 16);
      ctx.r3.u64 = 0;
    }
    std::lock_guard lock(sptr::g_xam_input);  // the script's clock
    static uint32_t packet = 0;
    sptr::Store32(base, state, ++packet);
    sptr::Store16(base, state + 4, sptr::Load16(base, state + 4) | sptr::DevButtons());
    return;
  }
  const bool connected = ctx.r3.u32 == 0 && state;
  sptr::ReturnToLauncherTick(user, connected, connected ? sptr::Load16(base, state + 4) : 0);
  if (!connected) return;
  sptr::ApplyRemap(base, state);
  sptr::ApplyDeadzone(base, state + 8, sptr::Settings().deadzone.Get());
  sptr::ApplyDeadzone(base, state + 12, sptr::Settings().deadzone.Get());
  sptr::ApplyCameraStick(base, state);
}

REX_EXTERN(__imp__sub_82341878);
REX_HOOK_RAW(sub_82341878) {
  const uint32_t vib = ctx.r4.u32;
  const int percent = std::clamp(sptr::Settings().vibration.Get(), 0, 100);
  std::lock_guard lock(sptr::g_xam_input);
  if (!vib || percent == 100) {
    __imp__sub_82341878(ctx, base);
    return;
  }
  const uint16_t left = sptr::Load16(base, vib), right = sptr::Load16(base, vib + 2);
  sptr::Store16(base, vib, uint16_t(left * percent / 100));
  sptr::Store16(base, vib + 2, uint16_t(right * percent / 100));
  __imp__sub_82341878(ctx, base);
  sptr::Store16(base, vib, left);  // the game's own values back
  sptr::Store16(base, vib + 2, right);
}
