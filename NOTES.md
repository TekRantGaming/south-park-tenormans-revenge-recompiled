# Technical notes

South Park: Tenorman's Revenge (XBLA, title `58410B80`, `default.xex` 0.0.0.1, 3,870,720 bytes, CRC32
`1F353EBD`) on the prebuilt ReXGlue SDK v0.10.0, with no SDK patches. It reuses the structure, launcher
integration and tools of the [South Park: Let's Go Tower Defense Play! port](https://github.com/TekRantGaming/south-park-tower-defense-recompiled).
Analysis data that comes from the game (images, dumps, generated code) stays local and is git-ignored.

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

## Launcher

TRG Launcher 1.1.0, as in the Tower Defense port: install from the player's own package (title ID and
`default.xex` CRC checks), display/graphics/gameplay/controls pages, the game's 20 achievements with their
icons, updater, F11 / Alt+Enter fullscreen. Header art: the package's `MarketplaceBanner.png`, then the title
screen once played (captured from the first non-dark frame); icon: `TitleIcon.png`.

## Developer aids

- `--sptr_null_trace=true` logs a symbolized host stack when the game touches the guest null page (Windows).
- `SPTR_DUMP_IMAGE=<file>` writes the decrypted guest image; `tools/ppc_dis.py` disassembles it.
- `tools/run_bg.ps1` starts the dev build windowed without taking focus; `tools/capture_window.ps1` captures
  its window with PrintWindow.

## Tested so far

Boot, the title screen, menus, and several gameplay areas with loading between them, with a controller, on
Windows. Not yet checked: a full play-through, saving and loading, achievements unlocking, the Linux build in
gameplay, and Xbox LIVE features (not supported).
