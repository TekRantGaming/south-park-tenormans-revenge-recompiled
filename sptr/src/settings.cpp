#include "settings.h"

#include <string>
#include <utility>

#include <rex/logging/logger.h>
#include <rex/utility.h>

namespace sptr {

SptrSettings& Settings() {
  static SptrSettings settings;
  return settings;
}

void RegisterAliases(rex::SettingsRegistry& registry) {
  // The port's own keys, as the launcher writes them (setting_prefix "sptr_").
  for (const auto* s : Settings().GetOwnedSettings()) {
    std::string name = s->GetName();  // "sptr.deadzone"
    const auto dot = name.find('.');
    const std::string member = dot == std::string::npos ? name : name.substr(dot + 1);
    registry.AddAlias("sptr_" + member, "sptr." + member);
  }
  // SDK settings the launcher writes under their pre v0.11 names that v0.12 no
  // longer knows (the rest, such as fullscreen and keybind_a, it still does).
  static const std::pair<const char*, const char*> kOld[] = {
      {"resolution_scale", "sptr.resolution_scale"},
      {"swap_post_effect", "gpu.xenos.swap_post_effect"},
      {"anisotropic_override", "gpu.anisotropic_override"},
      {"present_letterbox", "gpu.xenos.present_letterbox"},
      {"d3d12_allow_variable_refresh_rate_and_tearing", "gpu.d3d12.allow_tearing"},
      {"vulkan_allow_present_mode_immediate", "gpu.vulkan.allow_present_mode_immediate"},
      {"vulkan_allow_present_mode_mailbox", "gpu.vulkan.allow_present_mode_mailbox"},
      {"vulkan_allow_present_mode_fifo_relaxed", "gpu.vulkan.allow_present_mode_fifo_relaxed"},
      {"native_2x_msaa", "gpu.xenos.native_2x_msaa"},
      {"license_mask", "kernel.license_mask"},
      {"user_language", "kernel.user_language"},
      // v0.1.0's own settings that v2 has no use for (the launcher is a separate program now).
      {"vsync", ""},           // locked on below: the game paces itself by the console's vblank
      {"present_effect", ""},  // removed in v0.12 (bilinear is the only scaler)
      {"sptr_launcher", ""},
      {"sptr_updates", ""},
      {"sptr_skip_launcher", ""},
      {"sptr_render_quality", ""},
      {"sptr_achievement_toasts", ""},  // the SDK draws the pop up; only its sound is the port's
      {"sptr_achievement_sound_file", ""},
  };
  for (const auto& [old_name, new_name] : kOld) registry.AddAlias(old_name, new_name);
}

rex::Result<void> ApplyPortDefaults(rex::SettingsRegistry& registry) {
  using rex::SettingLayer;
  static const std::pair<const char*, const char*> kDefaults[] = {
      // XBLA games shipped as trials unlocked by buying them: the full game.
      {"kernel.license_mask", "1"},
      // The window's title: the game, Recompiled, the version.
      {"ui.title", "South Park: Tenorman's Revenge Recompiled " SPTR_VERSION},
      // Windowed, so a first start or a test run never covers the screen.
      {"ui.fullscreen", "false"},
      // Prepared shaders are kept beside the game (portable), under cache/.
      {"app.cache_root", "{app.root}/cache"},
      // Wait for a shader the first time it is seen rather than skipping the
      // draw: nothing goes missing, and the cache makes it a one time pause.
      {"gpu.xenos.async_shader_compilation", "false"},
      // The game draws 720p: report that whatever the window size, so letterboxing
      // keeps its shape.
      {"ui.video_mode_width", "1280"},
      {"ui.video_mode_height", "720"},
  };
  for (const auto& [name, value] : kDefaults) {
    if (auto r = registry.SetText(SettingLayer::kTitle, name, value); !r) {
      REXLOG_WARN("SPTR: could not set the default {} = {}", name, value);
    }
  }
  // The game runs one simulation step per frame and paces itself to the
  // console's 60 Hz vblank, which the SDK only runs with vsync on: off, the
  // game would run as fast as the PC can draw. Locked, so no file or switch
  // turns it off (the launcher's Vertical sync row is the presenter's tearing).
  if (auto r = registry.SetText(SettingLayer::kLock, "gpu.vsync", "true"); !r)
    REXLOG_WARN("SPTR: could not lock gpu.vsync");
  return {};
}

void ApplyDerived(rex::SettingsRegistry& registry) {
  // One draw scale for both axes, as the launcher's Render resolution row writes it.
  static rex::ScopeGuard watch = Settings().resolution_scale.Bind([&registry](const i32& scale) {
    if (scale <= 0) return;
    const std::string text = std::to_string(scale);
    (void)registry.SetText(rex::SettingLayer::kFile, "gpu.resolution_scale_x", text);
    (void)registry.SetText(rex::SettingLayer::kFile, "gpu.resolution_scale_y", text);
  });
}

}  // namespace sptr
