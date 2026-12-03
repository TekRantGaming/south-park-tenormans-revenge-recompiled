## Downloads

- **Windows:** SouthParkTR-v2.0.0-windows-x64.zip
- **Linux and Steam Deck:** SouthParkTR-v2.0.0-linux-x86_64.AppImage (or the `.tar.xz` of the same files)
- Already playing v0.1.0? Update from inside the launcher. Your game files, settings and saves are kept.

No game files are included: you need your own South Park: Tenorman's Revenge Xbox Live Arcade package (title ID `58410B80`). Getting started is in the [README](https://github.com/TekRantGaming/south-park-tenormans-revenge-recompiled#readme).

A rebuild on the ReXGlue SDK v0.12.0 with the new TekRantGaming launcher.

### New
- **TRG Launcher v3**: a new home screen made for a controller as much as a mouse, with guided **Set up**, **Settings**, **Saves and install**, **Add to Steam** and one-click updates.
- **No shader stutter**: the game's shaders are built on your PC, for your graphics card, straight after setup (a little over two minutes, out of sight: the game window doesn't appear). They are checked before every start and built again if anything has damaged them.
- **Fully portable**: everything (game files, settings, saves, logs, caches) stays in the folder you unzip, or beside the AppImage on Linux. Nothing goes in AppData, Documents or your home folder.
- **RecompLauncher** support (`recomplauncher.json` is in the release).
- **Linux**: a `.tar.xz` of the same files alongside the AppImage. Needs glibc 2.38 or newer (Ubuntu 24.04, Fedora 39, SteamOS 3.6, Bazzite).
- **Achievement pop-up** shaped like the Xbox 360's, with the TRG chime (sound and volume in the launcher's settings).
- **Back to the launcher** from the game: hold **Back and Start** (or **Esc** on Windows). After the shaders are built, a note explains this and offers **Play**, **Game settings** and **Play, and don't show this again**.
- The window is titled **South Park: Tenorman's Revenge Recompiled 2.0.0**, and the launcher and game have their icon and version information.
- The licences of everything the port is built from are in the `licenses` folders.

### Kept from v0.1.0
- **Language**: English, Deutsch, Español, Français, Italiano or Japanese.
- **Edition**: the full game, or the Xbox Live Arcade trial.
- **Render resolution** up to 6x (8K), **FXAA**, real **2x MSAA** and **texture filtering** up to 16x.
- The **F2 frame counter**, now also a switch under **Display**, and **F11** or **Alt+Enter** for fullscreen.
- **Button remapping**, right stick invert and sensitivity, deadzone and vibration strength, and keyboard play with every key rebindable.

### Fixed
- Closing the game's window could leave the game running in the background. It now closes properly.

### Removed
These v0.1.0 options are not in the new launcher:
- **Inverting the left stick** (the right stick can still be inverted).
- **Remapping the D-pad** (every other button can still be remapped).
- Picking **your own achievement sound** (`.wav`): the pop-up plays the TRG chime, with its volume in the settings.
- The bonus **Ginger Alert** pop-up the first time you played.

### Coming from v0.1.0
Update from the v0.1.0 launcher as usual: it installs v2.0 into the same folder and restarts into the new launcher, which moves your v0.1.0 game files and settings in and copies your saves from `Documents\south_park_tr` (on Linux from `~/.local/share/south_park_tr`; the old copy is left as it was).

You can also download v2.0 fresh: unzip it to a new folder and run **Set up**.

### Known issues
- **Xbox LIVE** features (online play, leaderboards and the like) do not work. Local play does.

### Antivirus false positives
Some antivirus programs that are not up to date may flag south_park_tr.exe as malware. This is a false positive: older machine learning detections can mistake parts of the game, such as its own renderer and its program icon, for something harmful. The fix is to update your antivirus to its latest version.

Kaspersky is the one most often reported. If you cannot update it, Kaspersky's free online check (OpenTIP) shows the file is safe.

Clean scans for this release:
- south_park_tr.exe: [VirusTotal](https://www.virustotal.com/gui/file/477d48a9de54742286fbedc8a091b9541983a9723b0162f35d22fa631c071bdb?nocache=1), [Kaspersky OpenTIP](https://opentip.kaspersky.com/477D48A9DE54742286FBEDC8A091B9541983A9723B0162F35D22FA631C071BDB/?tab=upload)
- SouthParkTR-v2.0.0-windows-x64.zip: [VirusTotal](https://www.virustotal.com/gui/file/26271dd043676279d23defe334942799e8778f5753c922c1d95687955acb2676?nocache=1)

### SHA-256
- `SouthParkTR-v2.0.0-windows-x64.zip`: `26271dd043676279d23defe334942799e8778f5753c922c1d95687955acb2676`
- `SouthParkTR-v2.0.0-linux-x86_64.AppImage`: `89334dbd16a8726d924d99c2b7031fc04c2bd827608dffd189d92d3d0767e05e`
- `SouthParkTR-v2.0.0-linux-x86_64.tar.xz`: `1dec3eaf3dd157417572482d35f58e492c238f9bf028add78484303e5acb1ce6`

The same hashes are in `SHA256SUMS.txt` in the release.

Bug reports and news: [TekRantGaming Discord](https://discord.gg/8eakYSvBZS)
