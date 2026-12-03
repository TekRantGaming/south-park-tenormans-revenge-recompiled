// South Park: Tenorman's Revenge for PC: the Xbox Live Arcade game
// (default.xex 0.0.0.1), recompiled with the ReXGlue SDK v0.12.0.
//
// TRG Launcher 3.0 (../launcher) installs the player's game and DLC, prepares
// the shaders and starts this program with
//   --sptr_from_launcher=true --app.root=<games/south_park_tr> --game_data_root=<.../game>
// It also runs on its own: the settings file, saves, logs and shader cache stay
// in one folder either way (paths.cpp).

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <rex/app/title_app.h>
#include <rex/kernel/title_runtime.h>
#include <rex/logging/logger.h>
#include <rex/platform/process.h>
#include <rex/settings_registry.h>
#include <rex/ui/ui_system.h>

#include "achievement_chime.h"
#include "achievements_export.h"
#include "addons.h"
#include "generated/default/south_park_tr_init.h"
#include "hotkeys.h"
#include "paths.h"
#include "recomp_achievements.h"
#include "settings.h"
#include "shader_prepare.h"

namespace {

// Exit codes the launchers explain to the player (recomplauncher.json exit_codes).
constexpr rex::i32 kExitNoGameFiles = 4;
constexpr rex::i32 kExitWrongVersion = 6;

std::filesystem::path SettingPath(rex::SettingsRegistry& registry, std::string_view name) {
  auto s = registry.Find(name);
  return s && *s ? std::filesystem::path((*s)->GetText()) : std::filesystem::path();
}

// The port (its hooks and the addresses in missing_funcs.toml) is made for one exact default.xex: the Xbox Live
// Arcade release, version 0.0.0.1.
constexpr uint64_t kXexSize = 3870720;
constexpr uint32_t kXexCrc32 = 0x1F353EBD;

uint32_t Crc32(const std::filesystem::path& file) {
  static const auto table = [] {
    std::vector<uint32_t> t(256);
    for (uint32_t i = 0; i < 256; ++i) {
      uint32_t c = i;
      for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
      t[i] = c;
    }
    return t;
  }();
  std::ifstream f(file, std::ios::binary);
  uint32_t crc = 0xFFFFFFFFu;
  char buf[1 << 16];
  while (f.read(buf, sizeof buf) || f.gcount() > 0) {
    for (std::streamsize i = 0; i < f.gcount(); ++i) crc = table[(crc ^ uint8_t(buf[i])) & 0xFF] ^ (crc >> 8);
  }
  return crc ^ 0xFFFFFFFFu;
}

}  // namespace

class SouthParkTrApp : public rex::app::TitleApp {
 public:
  SouthParkTrApp() : TitleApp("south_park_tr", kPPCImageConfig) {}

 protected:
  rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
    sptr::HideWindowsFromStart();
    if (auto r = settings.Register(sptr::Settings()); !r) return r;
    sptr::RegisterAliases(settings);
    sptr::ApplyPortableRoot(settings);
    if (auto r = sptr::ApplyPortDefaults(settings); !r) return r;
    sptr::ApplyDerived(settings);
    registry_ = &settings;
    return TitleApp::OnConfigure(settings);
  }

  rex::Result<void> OnInit() override {
    if (auto r = TitleApp::OnInit(); !r) return r;
    REXLOG_INFO("SPTR: South Park: Tenorman's Revenge {} (ReXGlue {})", SPTR_VERSION, "0.12.0");
    const std::filesystem::path game = SettingPath(*registry_, "title.game_root");
    std::error_code ec;
    if (game.empty() || !std::filesystem::exists(game / "default.xex", ec)) {
      Refuse(kExitNoGameFiles, "Game files needed",
             "South Park: Tenorman's Revenge needs your own copy of the game. Start it from its launcher "
             "and install your Xbox Live Arcade package there.");
      return {};
    }
    const std::filesystem::path xex = game / "default.xex";
    if (std::filesystem::file_size(xex, ec) != kXexSize || Crc32(xex) != kXexCrc32) {
      Refuse(kExitWrongVersion, "A different version of the game",
             "This port is made for the Xbox Live Arcade release of South Park: Tenorman's Revenge, version "
             "0.0.0.1. The installed game is another version.");
      return {};
    }
    if (!GetUI().IsHeadless()) {
      sptr::StyleAchievementPopUp(GetUI());
      sptr::AddHotkeys(GetUI(), *registry_);
    }
    sptr::PrepareShaderCache();
    sptr::MountInstalledDlc(game);
    if (sptr::PreparingShaders()) {
      (void)registry_->SetText("apu.mute", "true");  // the shader screen is silent
      sptr::BeginShaderPreparation();
    }
    return {};
  }

  rex::Result<void> OnTitleLaunch(rex::kernel::TitleRuntime& title) override {
    // Test aid: SPTR_DUMP_IMAGE=<file> writes the loaded image (0x82000000
    // onwards) for analysis (tools/ppc_dis.py). Test builds only.
#if SPTR_DEV_AIDS
    if (const char* dump = std::getenv("SPTR_DUMP_IMAGE"); dump && *dump) {
      const rex::u8* image = title.GetMembase().GetBase() + kPPCImageConfig.image_base;
      std::ofstream(dump, std::ios::binary).write(reinterpret_cast<const char*>(image), kPPCImageConfig.image_size);
      REXLOG_INFO("SPTR: image written to {}", dump);
    }
#endif
    sptr::ConnectRecompAchievements(title.GetAchievementManager());
    // Never released: the achievement manager goes with the title (TitleApp's final OnStop, before any hook of
    // ours) and drops its callbacks then, so unregistering afterwards would reach a manager that is gone.
    if (!achievements_)
      achievements_ = new rex::ScopeGuard(sptr::ListenForAchievements(title.GetAchievementManager()));
    sptr::ExportAchievements(title, SettingPath(*registry_, "title.game_root"));  // for the launcher's list
    return TitleApp::OnTitleLaunch(title);
  }

  void OnShutdown() override {
    sptr::DisconnectRecompAchievements();
    TitleApp::OnShutdown();
  }

  // After the renderer has closed its shader store: the manifest the launcher checks (shader_prepare.cpp).
  void OnRelease() override {
    TitleApp::OnRelease();
    sptr::FinishShaderCache();
  }

  // The game's own way out (the dashboard item in its menus) ends the title:
  // close, so the launcher comes back, instead of asking to restart.
  void OnTitleExit(rex::kernel::TitleExitReason reason) override {
    REXLOG_INFO("SPTR: the game ended ({})", static_cast<int>(reason));
    rex::app::RequestShutdown(0);
  }

 private:
  void Refuse(rex::i32 code, std::string_view heading, std::string_view body) {
    REXLOG_WARN("SPTR: {}: {}", heading, body);
    if (!sptr::Settings().from_launcher.Get() && !sptr::PreparingShaders())
      GetUI().ShowMessage(rex::MessageType::kError, heading, body);
    rex::app::RequestShutdown(code);
  }

  rex::SettingsRegistry* registry_ = nullptr;
  rex::ScopeGuard* achievements_ = nullptr;
};

REX_TITLE_APP(SouthParkTrApp)
