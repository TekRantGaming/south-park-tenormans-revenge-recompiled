<div align="center">

<img src="docs/images/banner.jpg" alt="South Park: Tenorman's Revenge PC Port" width="100%">

### South Park: Tenorman's Revenge on PC, running natively, with a launcher and the options of a modern PC release.

[<img src="https://img.shields.io/badge/Download-Windows%20x64-f5a01a?style=for-the-badge&logo=windows&logoColor=white&labelColor=1a1210" alt="Download for Windows" height="44">](https://github.com/TekRantGaming/south-park-tenormans-revenge-recompiled/releases/latest)
&nbsp;
[<img src="https://img.shields.io/badge/Download-Linux%20AppImage-f5a01a?style=for-the-badge&logo=linux&logoColor=white&labelColor=1a1210" alt="Download for Linux" height="44">](https://github.com/TekRantGaming/south-park-tenormans-revenge-recompiled/releases/latest)

[![Latest release](https://img.shields.io/github/v/release/TekRantGaming/south-park-tenormans-revenge-recompiled?style=flat-square&label=release&color=f5a01a&labelColor=1a1210&include_prereleases)](https://github.com/TekRantGaming/south-park-tenormans-revenge-recompiled/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/TekRantGaming/south-park-tenormans-revenge-recompiled/total?style=flat-square&color=b8361e&labelColor=1a1210)](https://github.com/TekRantGaming/south-park-tenormans-revenge-recompiled/releases)
![Platforms](https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20Steam%20Deck-5b7a8c?style=flat-square&labelColor=1a1210)

<br>

<img src="docs/images/launcher-play.jpg" alt="The launcher's Play page" width="100%">

<img src="docs/images/game-ginger.jpg" alt="Cartman among the Ginger propaganda posters" width="49%">
<img src="docs/images/game-lab.jpg" alt="A lab full of Ginger robots" width="49%">
<img src="docs/images/game-tower.jpg" alt="Climbing the tower" width="49%">
<img src="docs/images/game-atheist.jpg" alt="Outside the United Atheist League" width="49%">

<sub>The original Xbox 360 game code, translated to native PC code with the <a href="https://github.com/rexglue/rexglue-sdk">ReXGlue SDK</a>. <b>No game files included</b>: bring your own South Park: Tenorman's Revenge Xbox Live Arcade package.</sub>

</div>

<br>

## At a glance

| | | |
| :--- | :--- | :--- |
| 🖥️ **Native Windows and Linux** builds, no emulator | 🎮 **Any controller**, or the keyboard with your own bindings | 🗂️ **Saves and settings** one click away in the launcher |
| ✨ **Up to 8K**, FXAA, MSAA and 16x texture filtering | ⏱️ **The console's 60 FPS**, paced exactly like the Xbox 360 | 🔁 **Remap any button**, deadzone, vibration strength |
| 🏆 **Achievements** with Xbox 360-style pop-ups | 📦 **Install from your own package** in a few clicks | 🔄 **Updates itself** from this page |
| 🐧 **Linux and Steam Deck** as a single AppImage | 🌍 **Six languages**: English, French, German, Spanish, Italian, Japanese | 🪟 **Windowed or fullscreen**, any monitor, F11 to switch |

<div align="center">

## The launcher

<img src="docs/images/launcher-display.jpg" alt="The Display page" width="49%">
<img src="docs/images/launcher-graphics.jpg" alt="The Graphics page" width="49%">
<sub><b>Display</b>: window, monitor, VSync, aspect ratio &nbsp;·&nbsp; <b>Graphics</b>: render resolution, anti-aliasing, filtering</sub>

<br><br>

<img src="docs/images/launcher-controls.jpg" alt="The Controls page" width="49%">
<img src="docs/images/launcher-achievements.jpg" alt="The Achievements page" width="49%">
<sub><b>Controls</b>: remapping, deadzone, vibration, keyboard &nbsp;·&nbsp; <b>Achievements</b>: the game's 20, with pop-ups and sound</sub>

</div>

<br>

> [!NOTE]
> **Early version.** The port boots and plays through its levels on Windows, but a full play-through hasn't been confirmed yet. Please [report anything that goes wrong](#reporting-a-problem). What changed in each version is on the [releases page](https://github.com/TekRantGaming/south-park-tenormans-revenge-recompiled/releases).

## Getting started

**You need:** Windows 10 or 11 (64-bit) and a DirectX 12 graphics card, **or** 64-bit Linux / a Steam Deck with Vulkan; about 1 GB of free space; and your own South Park: Tenorman's Revenge Xbox Live Arcade package (see [Which version you need](#which-version-you-need)).

### Windows

1. Download **SouthParkTR-...-windows-x64.zip** from the [latest release](https://github.com/TekRantGaming/south-park-tenormans-revenge-recompiled/releases/latest) and unzip it anywhere.
2. Run **south_park_tr.exe**. The launcher opens.
3. On the **Play** page click **Install from package...** and pick your package file (or drop it onto the window). Its files (about 700 MB) are copied into a `game` folder next to the exe.
4. Press **PLAY**.

### Linux and Steam Deck

1. Download **SouthParkTR-...-linux-x86_64.AppImage** from the [latest release](https://github.com/TekRantGaming/south-park-tenormans-revenge-recompiled/releases/latest).
2. Make it executable: right-click > **Properties** > **Permissions** > **Is executable** (on a Steam Deck, in Desktop Mode), or `chmod +x` it.
3. Run it and install from your package as on Windows. The game files go in a `game` folder next to the AppImage.
4. On a Steam Deck, add it to Steam with **Games > Add a Non-Steam Game** and play it from Game Mode. **Start** presses Play in the launcher.

The download contains only this port. **No game files are included**: they come from your own package. Saves go in `Documents\south_park_tr` on Windows (the launcher's **About** page opens the save folder on any system); settings are saved to `south_park_tr.toml` next to the program.

### Which version you need

The port is made for this release only. Other versions, and title updates, will not work.

| | |
| --- | --- |
| Game | South Park: Tenorman's Revenge (Xbox Live Arcade, 2012) |
| Title ID | `58410B80` |
| Content type | `000D0000` (Xbox Live Arcade) |
| Where it is on an Xbox 360 drive | `Content\0000000000000000\58410B80\000D0000\` |
| Package | a `LIVE` file with a long hexadecimal name, about 740 MB |
| Game version | `default.xex` version **0.0.0.1**, built 2012-03-08 |
| `default.xex` | 3,870,720 bytes, CRC32 `1F353EBD`, SHA-1 `A0E831E4B49A08E5EE8B24BB08EE3B0231FC6E04` |

The launcher checks the title ID when you pick the package, and checks `default.xex` after installing. The package file's own checksum differs from player to player (its header carries the owner's licence), so `default.xex` is what identifies the version.

## The launcher

Everything is set up before the game starts, with a controller, the keyboard or the mouse. It uses art from your own copy of the game: the package's banner and icon, and the title screen once you have played. Settings are saved to a plain text file, `south_park_tr.toml`, next to the game.

<table>
<tr>
<td width="55%"><img src="docs/images/launcher-play.jpg" alt="Play page"></td>
<td valign="middle">

### Play
- **Install from your XBLA package**, with the title ID and game version checked
- **Full game or Trial**: XBLA games shipped as trials unlocked by buying them; the full game is on by default
- Show the launcher at startup, or not (**hold Shift** at start to bring it back)

</td>
</tr>
<tr>
<td valign="middle">

### Display
- **Windowed** or **fullscreen**; <kbd>F11</kbd> or <kbd>Alt</kbd>+<kbd>Enter</kbd> switches while playing
- **Window size** that fits your screen, and **which monitor**
- **VSync** on or off
- **Letterbox 16:9** or **stretch** to fill

</td>
<td width="55%"><img src="docs/images/launcher-display.jpg" alt="Display page"></td>
</tr>
<tr>
<td><img src="docs/images/launcher-graphics.jpg" alt="Graphics page"></td>
<td valign="middle">

### Graphics
- **Render quality**: Native, Quality, Balanced, Performance and Ultra Performance, or **Supersample** for the cleanest edges
- **Custom resolution** from 1x (720p) to 6x (8K)
- **FXAA**, real **2x MSAA** and **texture filtering** up to 16x
- **Shader preparing**: wait for each new effect the first time (no missing objects), or prepare it in the background

</td>
</tr>
<tr>
<td valign="middle">

### Gameplay
- **Language**: English, French, German, Spanish, Italian or Japanese
- **Frame counter** in the corner, toggled with <kbd>F2</kbd>

The game runs at the console's 60 FPS. Higher frame rates haven't been checked for correct game speed yet, so there is no frame-rate setting for now.

</td>
<td><img src="docs/images/launcher-gameplay.jpg" alt="Gameplay page"></td>
</tr>
<tr>
<td><img src="docs/images/launcher-controls.jpg" alt="Controls page"></td>
<td valign="middle">

### Controls
- **Controller or keyboard**, with every keyboard binding changeable
- **Stick deadzone**, **vibration** on or off and its strength
- **Invert** the left stick's axes
- **Remap any button** on your controller

</td>
</tr>
<tr>
<td valign="middle">

### Achievements
- All **20 achievements** with their own pictures, names and gamerscore, read from your copy of the game
- See which ones you have **unlocked**
- Xbox 360-style **pop-ups** with a **sound** you can pick (or your own `.wav`) and its volume
- A bonus **Ginger Alert** achievement the first time you play

</td>
<td><img src="docs/images/launcher-achievements.jpg" alt="Achievements page"></td>
</tr>
<tr>
<td><img src="docs/images/launcher-about.jpg" alt="About page"></td>
<td valign="middle">

### About
- **Updates**: ask, automatic or off, and **Check now**
- Open your **save folder**, **game folder** or **settings file** in one click
- Capture the launcher's **title-screen art** again, or **reset** every setting

</td>
</tr>
</table>

## Xbox 360 vs PC port

| | Xbox 360 | PC port |
| --- | :---: | :---: |
| Resolution | 1280 x 720 | up to 7680 x 4320 |
| Frame rate | 60 fps | 60 fps, paced like the console |
| Anti-aliasing | console | FXAA, 2x MSAA, supersampling |
| Texture filtering | console | up to 16x |
| Display | TV | windowed or fullscreen, any monitor |
| Controls | Xbox 360 controller | any controller, remapping, keyboard |
| Achievement pop-ups | console | Xbox 360 style, with your choice of sound |

## Good to know

### Hotkeys

| Key | Action |
| --- | --- |
| <kbd>F2</kbd> | frame counter |
| <kbd>F3</kbd> | performance overlay |
| <kbd>F11</kbd> or <kbd>Alt</kbd>+<kbd>Enter</kbd> | fullscreen / windowed |
| <kbd>Shift</kbd> while starting | open the launcher |

### Known issues

- **Xbox LIVE** features (online leaderboards and the like) do not work.
- Sound hasn't been checked in every level yet, and saving and loading still need a full test.
- The first time you see a new effect it has to be prepared, which can cause a short pause. Effects are saved, so this only happens once.

### Updates

When the launcher opens it asks GitHub whether a newer version of the port is out, and offers to install it. **Update now** downloads it, replaces the port's own files and restarts the launcher; your installed game, saves and settings stay as they are. Change this on the **About** page (Ask, Automatic or Off).

### Reporting a problem

Everything useful is in the `logs` folder next to the program:

- `south_park_tr.log` describes your settings, and every 10 seconds notes the frame rate, the 1% low and any frames that took over 50 or 100 ms.
- If the game crashes on Windows, `crash-<date>.txt` and `crash-<date>.dmp` appear next to it.

Please attach them to an [issue](https://github.com/TekRantGaming/south-park-tenormans-revenge-recompiled/issues) together with your CPU, graphics card and operating system.

## About the port

*South Park: Tenorman's Revenge* came out on Xbox Live Arcade in 2012. Scott Tenorman steals the Xbox hard drive holding the boys' save game, and Stan, Kyle, Cartman and Kenny chase him and his Ginger army through time in a 2D platformer, each with their own powers. It was never released on PC.

This port translates the Xbox 360 game's own code to C++ ahead of time and runs it natively on Windows and Linux with the ReXGlue SDK. It's the second South Park port in the series, after [South Park: Let's Go Tower Defense Play!](https://github.com/TekRantGaming/south-park-tower-defense-recompiled), and shares its launcher and tools. [NOTES.md](NOTES.md) has the technical details.

<details>
<summary><b>Building from source (for developers)</b></summary>

You need Visual Studio 2022 Build Tools with Clang, CMake and Ninja, and your own package.

```powershell
git clone --recursive https://github.com/TekRantGaming/south-park-tenormans-revenge-recompiled
cd south-park-tenormans-revenge-recompiled
.\setup.ps1 -Package "<path to your 58410B80 package>"   # downloads the SDK, unpacks your package, translates the code
sptr\build.bat sptr-release                               # compiles
.\tools\package_windows.ps1 -Version v0.1.0               # optional: the release zip
```

The finished game is in `sptr\out\build\sptr-release`. Point it at your files with `--game_data_root`, or keep them in a `game` folder next to the exe. The Linux AppImage is built in WSL (Ubuntu 24.04) or on Linux after `setup.ps1`: `tools/build_appimage.sh v0.1.0`.

For testing, `--sptr_null_trace=true` logs a symbolized stack when the game touches the null page, `SPTR_DUMP_IMAGE=<file>` writes the decrypted game image for `tools/ppc_dis.py` and `tools/find_indirect_funcs.py`, and `SPTR_LAUNCHER_PAGE=<n>` opens the launcher on a given page.

</details>

## Credits

- **South Park: Tenorman's Revenge** by Other Ocean Interactive and South Park Digital Studios, 2012.
- [**ReXGlue SDK**](https://github.com/rexglue/rexglue-sdk), which does the code translation and runs the game, built on the work of [**Xenia**](https://github.com/xenia-project/xenia) and [**XenonRecomp**](https://github.com/hedge-dev/XenonRecomp).
- [**TRG Launcher**](https://github.com/TekRantGaming/trg-launcher), shared with the [South Park: Let's Go Tower Defense Play!](https://github.com/TekRantGaming/south-park-tower-defense-recompiled), [Earthworm Jim HD](https://github.com/TekRantGaming/earthworm-jim-hd-recompiled), [Outpost Kaloki X](https://github.com/TekRantGaming/outpost-kaloki-x-recompiled) and [King Kong](https://github.com/TekRantGaming/king-kong-recompiled) ports.

> [!NOTE]
> **AI disclosure:** this port was made almost entirely with Claude Code (Anthropic). The repository owner directed and tested the work; the AI did the analysis, code, tools and documentation.

> [!IMPORTANT]
> This project is not affiliated with or endorsed by South Park Digital Studios, Comedy Central, Paramount, Other Ocean Interactive or Microsoft. It contains no game code or assets. Do not open issues asking for game files.
