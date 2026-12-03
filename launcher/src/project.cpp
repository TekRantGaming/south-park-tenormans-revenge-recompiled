// South Park: Tenorman's Revenge Recompiled's launcher: TRG Launcher 3.0 (one game). Everything specific
// to the port is here.
//
// Portable: the launcher, the game and everything they write stay in the launcher's folder (Windows) or in a
// SouthParkTR folder beside the AppImage (Linux). Under RecompLauncher everything goes in its data folder
// instead, and its --prepare and --play modes are used (recomplauncher.json).

#include <trg/launcher3.h>

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#endif


namespace {

using trg::launcher3::DlcInfo;
using trg::launcher3::ExtraChoice;
using trg::launcher3::ExtraSection;
using trg::launcher3::ExtraToggle;
using trg::launcher3::GameInfo;
using trg::launcher3::InstallSource;
using trg::launcher3::OtherProject;

constexpr const char* kRaw = "https://raw.githubusercontent.com/TekRantGaming/";

// Other TekRantGaming projects. Battlefield 1943 Reborn and King Kong first, always; the rest are shuffled each time
// the launcher starts (ProjectConfig::other_projects_pinned).
std::vector<OtherProject> OtherProjects() {
  static const std::string base = kRaw;
  // Art from each repo's own docs/steam folder (kept alive by these strings for the whole run).
  static const std::string whopping_wide = base + "whopping-recompilation-collection/main/docs/steam/wide.png",
                           whopping_hero = base + "whopping-recompilation-collection/main/docs/steam/hero.png",
                           cnr_wide = base + "cartoon-network-racing-recompiled/main/docs/steam/wide.png",
                           cnr_hero = base + "cartoon-network-racing-recompiled/main/docs/steam/hero.png",
                           muppet_wide = base + "muppet-racemania-recompiled/main/docs/steam/wide.png",
                           muppet_hero = base + "muppet-racemania-recompiled/main/docs/steam/hero.png",
                           trials_wide = base + "Trials-ReVolution-Collection/main/docs/steam/wide.png",
                           trials_hero = base + "Trials-ReVolution-Collection/main/docs/steam/hero.png",
                           birds_wide = base + "angry-birds-re-hatched-collection/main/docs/steam/wide.png",
                           birds_hero = base + "angry-birds-re-hatched-collection/main/docs/steam/hero.png",
                           avp_header = base + "avp-evolution-pc-edition/main/docs/images/header.jpg",
                           sptd_wide = base + "south-park-tower-defense-recompiled/master/docs/steam/wide.png",
                           sptd_hero = base + "south-park-tower-defense-recompiled/master/docs/steam/hero.png";
  const std::vector<OtherProject>& trg = trg::hub::TrgProjects();
  auto from_trg = [&](const char* repo) {
    for (const OtherProject& p : trg)
      if (std::string(p.repo) == repo) return p;
    return OtherProject{repo, "TekRantGaming", repo, "", ""};
  };
  return {
      // Pinned, in this order.
      // Its SteamGridDB art (Battlefield 1943, game 5248468): the wide Reborn grid and the game's hero.
      {"Battlefield 1943 Reborn", "TekRantGaming", "Battlefield-1943-Reborn",
       "https://cdn2.steamgriddb.com/grid/ebd0afd3781bb3e963025fae35e53ffd.png",
       "https://cdn2.steamgriddb.com/hero/aa826555e21b7c95a06600456effd501.png"},
      from_trg("king-kong-recompiled"),
      // Shuffled.
      {"AVP Evolution PC Edition", "TekRantGaming", "avp-evolution-pc-edition", avp_header.c_str(),
       avp_header.c_str()},
      {"The Whopping Recompilation Collection", "TekRantGaming", "whopping-recompilation-collection",
       whopping_wide.c_str(), whopping_hero.c_str()},
      {"Cartoon Network Racing Recompiled", "TekRantGaming", "cartoon-network-racing-recompiled", cnr_wide.c_str(),
       cnr_hero.c_str()},
      {"Muppet RaceMania Recompiled", "TekRantGaming", "muppet-racemania-recompiled", muppet_wide.c_str(),
       muppet_hero.c_str()},
      {"Trials ReVolution Collection", "TekRantGaming", "Trials-ReVolution-Collection", trials_wide.c_str(),
       trials_hero.c_str()},
      {"Angry Birds Re-Hatched Collection", "TekRantGaming", "angry-birds-re-hatched-collection",
       birds_wide.c_str(), birds_hero.c_str()},
      from_trg("outpost-kaloki-x-recompiled"),
      from_trg("earthworm-jim-hd-recompiled"),
      from_trg("point-blank-recompiled"),
      from_trg("simpsons-wrestling-recompiled"),
      {"South Park: Let's Go Tower Defense Play! Recompiled", "TekRantGaming", "south-park-tower-defense-recompiled",
       sptd_wide.c_str(), sptd_hero.c_str()},
  };
}

// Players coming from v0.1.0 (one program that was launcher and game, its saves in Documents). v0.1.0's updater
// copies this release's top level files over the v0.1.0 folder (it finds south_park_tr.exe in the zip: this launcher)
// and restarts it, and some players unzip v2 where v0.1.0 was. Once, before the launcher starts (never under
// RecompLauncher, whose data folder is its own):
//  - v0.1.0's installed game (game\ beside the program) moves to games\south_park_tr\game;
//  - v0.1.0's settings file moves beside the game, its own controller keys renamed to v2's (the SDK's keys the game
//    reads under their old names, sptr/src/settings.cpp);
//  - v0.1.0's saves are COPIED in from its user folder (Documents\south_park_tr on Windows,
//    ~/.local/share/south_park_tr on Linux), which is only read, when this copy has none of its own;
//  - v0.1.0's leftover program files (its old files kept as .old, rexruntime.dll, rexgpu-xenos.dll, README.txt) go.
// What happened is written to v1-import.txt beside the game.
namespace fs = std::filesystem;

constexpr const char* kTitle = "58410B80";

fs::path V1UserFolder() {
  // Test aid: a stand-in for the v0.1.0 user folder, so the migration can be tested without the real one.
  if (const char* test = std::getenv("SPTR_TEST_V1_USER_FOLDER"); test && *test) return fs::u8path(test);
#if defined(_WIN32)
  PWSTR docs = nullptr;
  fs::path out;
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docs)) && docs) out = fs::path(docs) / "south_park_tr";
  CoTaskMemFree(docs);
  return out;
#else
  // v0.1.0's SDK kept it in the XDG data folder (XDG_DATA_HOME, else ~/.local/share).
  if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg) return fs::path(xdg) / "south_park_tr";
  const char* home = std::getenv("HOME");
  return home && *home ? fs::path(home) / ".local" / "share" / "south_park_tr" : fs::path();
#endif
}

// v0.1.0's settings file with its controller keys under v2's names (sptr_camera_sensitivity was the right stick's
// speed, sptr_map_<button> a remap). v0.1.0 kept rumble as two keys, sptr_vibration (on or off) and
// sptr_vibration_strength (percent), and wrote each only when changed: v2 has one, sptr_vibration in percent, so
// both become that one line (off is 0). Keys v2 has no use for stay: the game ignores them (settings.cpp).
std::string RenameV1Keys(const std::string& text) {
  static const std::pair<const char*, const char*> kRenames[] = {
      {"sptr_camera_sensitivity", "sptr_stick_sensitivity"},
      {"sptr_invert_rs_x", "sptr_invert_x"},
      {"sptr_invert_rs_y", "sptr_invert_y"},
      {"sptr_map_", "sptr_remap_"}};
  const auto key_is = [](const std::string& line, size_t start, const char* key) {
    const size_t n = std::strlen(key);
    if (line.compare(start, n, key) != 0) return false;
    const size_t after = line.find_first_not_of(" \t", start + n);
    return after != std::string::npos && line[after] == '=';
  };
  const auto value_of = [](const std::string& line) {
    std::string v = line.substr(line.find('=') + 1);
    const size_t a = v.find_first_not_of(" \t\r\"");
    const size_t b = v.find_last_not_of(" \t\r\"");
    return a == std::string::npos ? std::string() : v.substr(a, b - a + 1);
  };
  bool vibration_seen = false, vibration_on = true;
  int strength = 100;
  std::string out;
  size_t pos = 0;
  while (pos < text.size()) {
    size_t end = text.find('\n', pos);
    if (end == std::string::npos) end = text.size();
    std::string line = text.substr(pos, end - pos);
    pos = end + 1;
    const size_t start = line.find_first_not_of(" \t");
    if (start != std::string::npos) {
      if (key_is(line, start, "sptr_vibration")) {
        vibration_seen = true;
        vibration_on = value_of(line) != "false";
        continue;
      }
      if (key_is(line, start, "sptr_vibration_strength")) {
        vibration_seen = true;
        strength = std::atoi(value_of(line).c_str());
        if (strength < 0) strength = 0;
        if (strength > 100) strength = 100;
        continue;
      }
      // Left stick invert is gone in v2.
      if (key_is(line, start, "sptr_invert_ls_x") || key_is(line, start, "sptr_invert_ls_y")) continue;
      for (const auto& [from, to] : kRenames) {
        if (line.compare(start, std::strlen(from), from) == 0) {
          line.replace(start, std::strlen(from), to);
          break;
        }
      }
    }
    out += line;
    out += '\n';
  }
  if (vibration_seen) out += "sptr_vibration = " + std::to_string(vibration_on ? strength : 0) + "\n";
  return out;
}

bool IsXuid(const std::string& name) {
  if (name.size() != 16) return false;
  for (char c : name)
    if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
  return true;
}

bool HasSaves(const fs::path& user) {
  std::error_code ec;
  if (fs::exists(user / kTitle / "profile", ec)) return true;
  for (const auto& e : fs::directory_iterator(user, ec))
    if (IsXuid(e.path().filename().string()) && fs::exists(e.path() / kTitle / "00000001", ec)) return true;
  return false;
}

void MigrateFromV1() {
  if (const char* rl = std::getenv("RECOMPLAUNCHER"); rl && *rl) return;
  fs::path v1, game;
#if defined(_WIN32)
  wchar_t exe[MAX_PATH];
  if (!GetModuleFileNameW(nullptr, exe, MAX_PATH)) return;
  v1 = fs::path(exe).parent_path();
  game = v1 / "games" / "south_park_tr";
#else
  const char* appimage = std::getenv("APPIMAGE");
  if (!appimage || !*appimage) return;  // only the AppImage had a v0.1.0
  v1 = fs::path(appimage).parent_path();
  game = v1 / "SouthParkTR" / "games" / "south_park_tr";
#endif
  std::error_code ec;
  const fs::path report = game / "v1-import.txt";
  if (fs::exists(report, ec)) return;
  std::string done;
  // The installed game and the settings.
  if (fs::exists(v1 / "game" / "default.xex", ec) && !fs::exists(game / "game", ec)) {
    fs::create_directories(game, ec);
    fs::rename(v1 / "game", game / "game", ec);
    if (!ec) done += "game files moved from " + (v1 / "game").u8string() + "\n";
  }
  if (fs::exists(v1 / "south_park_tr.toml", ec) && !fs::exists(game / "south_park_tr.toml", ec)) {
    fs::create_directories(game, ec);
    std::ifstream in(v1 / "south_park_tr.toml", std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    std::ofstream(game / "south_park_tr.toml", std::ios::binary) << RenameV1Keys(text);
    if (fs::remove(v1 / "south_park_tr.toml", ec))
      done += "settings moved from " + (v1 / "south_park_tr.toml").u8string() + "\n";
  }
  // Saves and options: copied, the v0.1.0 folder is left as it is.
  const fs::path from = V1UserFolder(), user = game / "user";
  if (!from.empty() && fs::exists(from / kTitle, ec) && !HasSaves(user)) {
    std::vector<std::pair<fs::path, fs::path>> parts = {{from / kTitle, user / kTitle}};
    for (const auto& e : fs::directory_iterator(from, ec)) {
      const std::string name = e.path().filename().string();
      if (IsXuid(name) && name != "0000000000000000" && fs::exists(e.path() / kTitle, ec))
        parts.push_back({e.path() / kTitle, user / name / kTitle});
    }
    for (const auto& [a, b] : parts) {
      if (!fs::exists(a, ec)) continue;
      fs::create_directories(b, ec);
      fs::copy(a, b, fs::copy_options::recursive | fs::copy_options::skip_existing, ec);
      done += (ec ? "could not copy " : "saves copied from ") + a.u8string() + "\n";
    }
  }
#if defined(_WIN32)
  // v0.1.0's program files, only where v0.1.0's runtime shows it was there. Its updater kept every file it
  // replaced as <name>.old; all of them go.
  if (fs::exists(v1 / "rexruntime.dll", ec) || fs::exists(v1 / "rexruntime.dll.old", ec)) {
    for (const char* f : {"rexruntime.dll", "rexgpu-xenos.dll", "README.txt", "fpe.log"})
      if (fs::remove(v1 / f, ec)) done += std::string("removed v0.1.0's ") + f + "\n";
    std::vector<fs::path> old;
    for (const auto& e : fs::directory_iterator(v1, ec))
      if (e.is_regular_file(ec) && e.path().extension() == ".old") old.push_back(e.path());
    for (const fs::path& f : old)
      if (fs::remove(f, ec)) done += "removed v0.1.0's " + f.filename().u8string() + "\n";
  }
#endif
  if (done.empty() && !fs::exists(game, ec)) return;  // nothing from v0.1.0, and nothing set up yet: look again later
  fs::create_directories(game, ec);
  std::ofstream(report) << "South Park: Tenorman's Revenge Recompiled " PROJECT_VERSION
                        << ": moving in from v0.1.0\n"
                        << (done.empty() ? std::string("nothing from v0.1.0 found\n") : done);
}

trg::launcher3::ProjectConfig SouthParkTr() {
  trg::launcher3::ProjectConfig p;
  p.name = "South Park: Tenorman's Revenge Recompiled";
  p.id = "south_park_tr_recompiled";
  p.version = PROJECT_VERSION;  // from CMake
  p.window_title = "South Park: Tenorman's Revenge Recompiled " PROJECT_VERSION;
  p.home_line = "Coon and Friends against the Gingers, through time";
  p.about =
      "South Park: Tenorman's Revenge for PC, a native recompilation of the Xbox Live Arcade game made with "
      "the ReXGlue SDK. It needs your own copy of the game.";
  p.made_by = "Other Ocean Interactive and South Park Digital Studios, 2012";
  p.region = "World";
  // No built in logo: the single game Home draws the game's logo art (game.art_logo), and pictures packed inside the
  // exe count against it with antivirus scores.

  // Art: this repo's own docs/steam pictures (made from the game's own screens). steamgriddb_id only names the cache.
  static const std::string art = std::string(kRaw) + "south-park-tenormans-revenge-recompiled/master/docs/steam/";
  static const std::string cover = art + "cover.png", hero = art + "hero.png", logo = art + "logo.png";
  GameInfo game = {
      "south_park_tr", "South Park: Tenorman's Revenge", "south_park_tr_game.exe", "SouthParkTRGame",
      0x58410B80, ImVec4(0.93f, 0.45f, 0.13f, 1.0f), "Scott Tenorman has stolen the boys' Xbox hard drive. Chase him through time.",
      InstallSource::kPackage, 0x58410B80, cover.c_str(), hero.c_str(), logo.c_str(),
      "0.0.0.1", "0E8CE545B20DE3C993C193EE655147DE14200BB758", "737,808,384 bytes",
      "70F30A48B6CDD6D95DCF4400379FB3F8B7AEE2EB", "C6BE1C7A70AD96BA7849DE4E1E4849C1", "E7590DD5", "70DB4608",
      "about 700 MB"};

  // No title update. The game's only add-ons are Xbox avatar items (T-shirts, costumes and props), which need the
  // console's avatar system: nothing in the game uses them, so there is no add-on step (NOTES.md).
  // The game opens windowed until the player picks fullscreen (sptr/src/settings.cpp).
  game.fullscreen_default = false;
  game.console_frame_rate = 60;  // the game paces itself by the console's 60 Hz vblank (NOTES.md, Runtime)
  // The package's six languages, as the Xbox 360 system language that picks them (v0.1.0's Gameplay page). The
  // launcher's font has no Japanese letters, so that one is named in English.
  game.languages = {{"1", "English"},  {"3", "Deutsch"},  {"5", "Español"},
                    {"4", "Franç" "ais"}, {"6", "Italiano"}, {"2", "Japanese"}};
  // The game's own rows that v0.1.0 had: the frame counter (sptr/src/hotkeys.cpp), the runtime's 2x MSAA and the
  // Xbox Live Arcade licence (full game or trial).
  game.extra_sections = {
      ExtraSection{"Display", nullptr,
                   {ExtraToggle{"Frame counter", "Shows the game's frame rate in the corner. F2 shows and hides it "
                                "while you play.", "show_fps", false}}},
      ExtraSection{"Graphics", nullptr,
                   {ExtraToggle{"Multisampling", "Real 2x MSAA wherever the game asks the Xbox 360 graphics chip for "
                                "it.", "native_2x_msaa", false, true}}},
      ExtraSection{"Edition", nullptr, {},
                   {ExtraChoice{"Edition",
                                "Xbox Live Arcade games shipped as trials that unlocked when bought, which is no "
                                "longer possible. The full game is in the package; Trial plays it as the demo.",
                                "license_mask", "1", {{"1", "Full game"}, {"0", "Trial"}}, true}}},
  };
  game.prepares_shaders = true;
  // Built on the player's PC (nothing of the game ships): the game plays a short walk through its menus into the
  // first level with a throwaway save folder in a small window, then writes a manifest the launcher checks before
  // every Play (sptr/src/shader_prepare.cpp).
  game.verifies_shaders = true;
  game.shader_args = {"--app.user_root={dir}/cache/shader-warmup", "--ui.fullscreen=false", "--ui.window_width=640",
                      "--ui.window_height=360"};
  p.games = {game};

  // Releases: vX holds the launcher, packages-vX the files it installs (launcher2/README.md).
  p.repo = "TekRantGaming/south-park-tenormans-revenge-recompiled";
  p.packages_tag_prefix = "packages-v";
  p.launcher_zip = "SouthParkTR";
  p.launcher_exe = "south_park_tr";  // the name v0.1.0 had (launcher/CMakeLists.txt)
  p.linux_data_folder = "SouthParkTR";

  // The game side (sptr/src): settings start with sptr_, --sptr_from_launcher=true turns on return to launcher.
  p.setting_prefix = "sptr_";
  p.from_launcher_flag = "--sptr_from_launcher=true";
  p.test_background_env = "SPTR_TEST_BACKGROUND";
  p.release_server_env = "SPTR_RELEASE_SERVER";
  p.features.frame_rate = false;          // the game paces itself to the console's 60 Hz (sptr/src/settings.cpp)
  p.features.render_quality = false;      // no upscaler modes in this port
  p.features.achievement_toasts = false;  // the SDK's own achievement pop up...
  p.features.achievement_chime = true;    // ...with the TRG chime (sptr/src/achievement_chime.cpp)
  p.features.output_resolution = false;   // Window size and Render resolution rows
  p.features.upscaler = false;            // SDK v0.12 has no FSR or NIS (present_effect is gone)

  p.discord_url = "https://discord.gg/8eakYSvBZS";
  p.steam_art_base = art;
  p.other_projects = OtherProjects();
  p.other_projects_pinned = 2;

  p.portable = true;
  p.recomplauncher = true;
  return p;
}

}  // namespace

int main(int argc, char** argv) {
  MigrateFromV1();
  return trg::launcher3::Run(SouthParkTr(), argc, argv);
}
