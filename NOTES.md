# Technical notes

South Park: Tenorman's Revenge (XBLA, title `58410B80`, `default.xex` 0.0.0.1, 3,870,720 bytes, CRC32
`1F353EBD`) on the prebuilt ReXGlue SDK v0.12.0 (v0.10.0 up to v0.1.0), with no SDK patches. It reuses the
structure, launcher integration and tools of the [South Park: Let's Go Tower Defense Play! port](https://github.com/TekRantGaming/south-park-tower-defense-recompiled).
Analysis data that comes from the game (images, dumps, generated code) stays local and is git-ignored.

## v2.0 (2026-12): ReXGlue SDK v0.12.0, TRG Launcher v3, RecompLauncher

The sections after this one are the v0.1.0 notes; where they disagree, this one is current.

- **SDK v0.12.0** (`TitleApp`, `SettingsRegistry`, `sptr/src/main.cpp`; manifest `hook_sources = ["src"]`). Codegen
  of `sptr/south_park_tr_manifest.toml` with the same `missing_funcs.toml` reports 0 unresolved branches. The old
  flat keys (`vsync`, `resolution_scale`, `license_mask`, `user_language`, `native_2x_msaa`...) are aliased to the
  v0.12 names in `sptr/src/settings.cpp`, so v0.1.0 settings files keep working. Port defaults (full licence,
  windowed, cache in `{app.root}/cache`, `gpu.vsync` locked on: the game paces itself by the 60 Hz vblank) are
  set in the title layer. The game checks its `default.xex` (size and CRC32) at start and exits with code 6 when
  it is another version. Every SDK module (`rex*.dll` / `librex*.so`) ships beside the program.
- **Launcher**: `launcher/` builds TRG Launcher v3 (`third_party/trg-launcher`, branch `portable-and-recomplauncher`)
  with this game's facts in `launcher/src/project.cpp`: the XBLA package (0.0.0.1, media ID `70DB4608`, the tested
  package's SHA-1/MD5/CRC32), shader preparing and checking, portable mode, the RecompLauncher entry points, the
  game's six languages, and three rows of its own (`extra_sections`): **Frame counter** (Display, `sptr_show_fps`),
  **Multisampling** (Graphics, `native_2x_msaa`) and **Edition** (`license_mask`, full game 1 / trial 0). The
  projects row lists Tower Defense instead of this port. Art: `docs/steam` (`tools/make_art.py`).
- **No add-on step.** There is no title update, and every add-on of this title on Xbox Live (13 found, content
  type `0x9000`) is an avatar item: clothes and props for the console's avatars, which the game never reads.
- **Hotkeys** (`sptr/src/hotkeys.cpp`, the SDK's overlay keys): F2 shows and hides the frame counter and saves the
  choice, F11 and Alt+Enter switch fullscreen.
- **Input** (`sptr/src/hooks_input.cpp`): `sub_82341868` (`XInputGetState`, state in `r4`) remaps buttons and
  applies the deadzone, stick sensitivity and invert; `sub_82341878` (`XInputSetState`) scales vibration. This
  game imports no `XInputGetKeystroke`, so menus and play both read the pad state and remapping reaches both.
  The D-pad is not remapped and the left stick is not inverted (v0.1.0 options that v2 dropped).
- **Closing the window could hang the process** (as in the Tower Defense port: the same Direct3D code). The ring
  buffer's waits ask `sub_823690E8` whether to keep waiting; it answers 1 while the GPU's read pointer moved in
  the last few seconds, otherwise it calls the GPU hang handler (`sub_82371098`) and waits again. At shutdown the
  runtime stops the GPU before the game's main thread, which then spins there for ever ("Guest thread 'Main
  XThread' still running after 2000 ms"). `sptr/src/hooks_frame.cpp` answers 0 once
  `rex::app::IsShutdownRequested()`. Found from a minidump of the hung process;
  closing in gameplay three times in a row now exits 0.
- **Shaders** (nothing ships): after setup the launcher runs the game with `--sptr_prepare_shaders` in a hidden
  window with a throwaway save folder. The game plays a built-in script (`sptr/src/shader_prepare.cpp`,
  `kWarmup`): logos, title (Start at 36 s), New Game, Local Game, the intro storybook (skipped with A), the level
  select, then the first level (South Park 2546), running, jumping, attacking and switching characters, 135 s in
  all. Collection runs: the title alone gives 7 shaders and 4 pipelines; to 140 s, 12 shaders and 10 pipelines;
  240 s found none more. The manifest (`cache/shaders/shader-manifest.txt`, each store file's length and FNV-1a
  64) is written at exit; the launcher (`verifies_shaders`) prepares again before Play when a store no longer
  matches. The window never shows (`HideWindowsFromStart`): 0 of 10,139 samples taken during a prepare were
  visible.
- **Language**: `user_language` (aliased to `kernel.user_language`): 1 English, 3 German, 5 Spanish, 4 French,
  6 Italian, 2 Japanese. German checked at the title ("START DRÜCKEN") with a settings file migrated from v0.1.0.
- **Achievements**: `sptr/src/achievements_export.cpp` writes the game's 20 (names, descriptions, gamerscore and
  icons, from the player's `default.xex`) to `achievements/` beside the game for the launcher. The SDK draws the
  pop up; `sptr/src/achievement_chime.cpp` restyles it as the 360 pill and plays the TRG chime.
  `sptr/src/recomp_achievements.cpp` passes unlocks to RecompLauncher when `third_party/rl-achievements` is
  checked out; without it, stubs.
- **Saves** go to `user/58410B80/profile/User/63E83FFD..FFF` under the game's folder, written when a new game is
  started; on the next start the main menu offers (and selects) Resume Game.
- **v0.1.0 to v2**: the launcher is `south_park_tr(.exe)` (v0.1.0's exe name) and the game `south_park_tr_game`,
  so v0.1.0's updater (newest release, first `*-windows-x64.zip`, finds `south_park_tr.exe`) installs the whole
  v2 folder and restarts into the v2 launcher. `MigrateFromV1` (`launcher/src/project.cpp`) moves `game/` and the
  settings into `games/south_park_tr`. `RenameV1Keys`: `camera_sensitivity` to `stick_sensitivity`,
  `invert_rs_*` to `invert_*`, `map_*` to `remap_*`; v0.1.0 kept rumble as `sptr_vibration` (on/off) and
  `sptr_vibration_strength` (percent), each written only when changed, and both become one `sptr_vibration`
  (percent, off is 0). It copies saves from `Documents\south_park_tr\58410B80` (Linux:
  `${XDG_DATA_HOME:-~/.local/share}/south_park_tr`) when v2 has none, removes v0.1.0's leftovers
  (`rexruntime.dll`, `rexgpu-xenos.dll`, `README.txt`, `*.old`) and writes `v1-import.txt`. Tested with a harness
  built from v0.1.0's `updater.cpp` against a local fake GitHub, then the migrated game started with the v0.1.0
  settings in effect. **Publish order**: `packages-vX` first, `vX` last.
- **RecompLauncher**: `recomplauncher.json`; `--prepare --game=` installs, builds the shaders and writes
  `{data}/south_park_tr_recompiled.prepared`; `--play` returns the game's exit code (4 not installed, 5 could not
  start, 6 another version of the game).
- **Builds**: test aids (`SPTR_DEV_INPUT`, `SPTR_DUMP_IMAGE`) only in RelWithDebInfo (`SPTR_DEV_AIDS`);
  `tools\make_release.ps1` refuses a build that has them. Both exes have version information and the icon (bitmap
  entries only). The launcher is linked with `/guard:cf /CETCOMPAT /RELEASE` and a CodeView record and built with
  `/O1`; the game with `/CETCOMPAT /RELEASE` and a CodeView record, without `/guard:cf` (it would check every
  indirect call of the recompiled code). Linux: the apostrophe in this repository's name breaks SDL2's custom
  commands under Ninja; `tools/linux/build_linux.sh` adds `VERBATIM` to them (`tools/linux/sdl2_verbatim.py`).
- **Tested** (Windows): the players' zip unzipped fresh, the package dropped on the setup screen, installed and the
  shaders built (135 of 135, manifest written), then Home showing "Ready to play" and "Shaders ready"; the
  RecompLauncher route (hidden prepare, Play loads 10 pipelines from storage); a damaged store caught at Home
  ("Shaders not prepared") and rebuilt by Play to the same hashes; v0.1.0's updater to v2 with the migration and the
  game's Download from a local fake GitHub; saves written at New Game and Resume Game offered on the next start;
  every launcher screen once under AddressSanitizer (no reports); closing from the title, menus and level 1.
- **Tested** (Linux): WSL Ubuntu 24.04 (llvmpipe) as RecompLauncher runs the tarball: prepare, then Play loading 10
  pipelines from storage; its own XDG data and cache folders stayed empty (PulseAudio writes its cookie under XDG
  config). ROG Ally (Bazzite, RADV): prepare (136 s, 60 FPS), Play loads 10 pipelines from storage at 60 FPS, the
  AppImage opens the launcher with its portable folder beside it and nothing in the XDG folders.
- "indirect buffer failed to execute a packet" (gpu) is logged once at every shutdown, after the game's terminate
  notifications, on every platform: the GPU is stopped under a packet. Harmless.

## v0.1.0 notes

## Code generation

- `generate_exception_handlers = true`: the game uses Win32 SEH (its scope tables are in `.rdata`, e.g. at
  `0x8212BD64`). `src/seh_prelude.h` is force-included into the recompiled code because the generated PCH of
  v0.10.0 includes neither `rex/platform/exceptions.h` nor `<excpt.h>`.
- `0x822E4D58`: only reached by a tail branch from `0x822ECC24`; the analyzer stopped with "target not in any
  function" until it was listed.
- `0x82528A70` / `0x82528AA0`: the first ends in a call to the game's thread-exit helper (`sub_82543078`,
  which calls `ExTerminateThread` and never returns), and the analyzer folded the next function, a callback
  whose address is stored at `0x8252A680`, into it. Calling the callback stopped the game with "call to
  invalid or unregistered function". Both get explicit sizes.
- 112 functions reached only through pointers (vtable entries, mostly `addi r3,r3,-N; b` this-adjusting
  thunks, and callbacks) are listed in `sptr/missing_funcs.toml`. `tools/find_indirect_funcs.py` finds them
  in an image dump: code addresses stored in data or built with `lis`/`addi`, starting right after a
  terminator, that are not already functions or labels. It skips SEH scope tables, inline jump tables
  (`lwzx; mtctr; bctr` followed by data) and the import thunks.
- Codegen reports no unresolved branches.

## Runtime

- Frame counter and pacing: `sub_82355C20` is the game's swap (it calls `VdSwap`) and is hooked for the guest
  frame rate. Menus and gameplay measured 60.0 FPS with guest vsync on, which the port keeps on. Higher rates
  have not been checked for correct game speed, so there is no frame-rate setting yet.
- Controller remapping hooks `sub_82341868` (`XInputGetState(user, state)`, which calls
  `XamInputGetState(user, 1, state)`) and `sub_82341878` (`XInputSetState`).
- The game looks for its sound banks in `Media\audio\GeneratedSoundBanks\XBox360\English(US)\` first, logs
  "file not found" for the banks that are not localized (those are in the folder above). Sound has not been
  checked by ear yet.
- The profile-settings fix of the Tower Defense port is not used here: this game boots and plays with a
  controller connected without it.

## Launcher (v0.1.0)

TRG Launcher 1.1.0, as in the Tower Defense port: install from the player's own package (title ID and
`default.xex` CRC checks), display/graphics/gameplay/controls pages, the game's 20 achievements with their
icons, updater, F11 / Alt+Enter fullscreen. Header art: the package's `MarketplaceBanner.png`, then the title
screen once played (captured from the first non-dark frame); icon: `TitleIcon.png`.

## Developer aids

- `SPTR_DUMP_IMAGE=<file>` writes the decrypted guest image; `tools/ppc_dis.py` disassembles it.
- `tools/testrun.ps1` starts the test build muted and windowed, without taking the focus, with a private data
  folder, optional scripted input (`-DevInput`) and pictures of its window (`-Snaps`, `tools/snap_window.ps1`).

## Tested in v0.1.0

Boot, the title screen, menus, and several gameplay areas with loading between them, with a controller, on
Windows. Not yet checked: a full play-through, saving and loading, achievements unlocking, the Linux build in
gameplay, and Xbox LIVE features (not supported).
