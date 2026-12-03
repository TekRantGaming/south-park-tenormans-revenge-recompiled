# Makes one Windows version of South Park: Tenorman's Revenge Recompiled, laid out as its two GitHub releases serve it.
#
#   powershell -ExecutionPolicy Bypass -File tools\make_release.ps1 -Version 2.0.0
#   powershell -ExecutionPolicy Bypass -File tools\make_release.ps1 -Version 2.0.1 -Earlier 2.0.0
#
# Build first: sptr\build.bat sptr-release and launcher\build.bat. Writes dist\v<Version>\:
#   SouthParkTR-v<Version>-windows-x64.zip     the players' release (tag v<Version>): the portable launcher with
#                                                  the game in games\south_park_tr and recomplauncher.json on top.
#                                                  Unzip anywhere; everything it writes stays in that folder.
#   packages\                                      the packages release (tag packages-v<Version>, never latest):
#     SouthParkTR-v<Version>-windows-x64.zip       the launcher's own update
#     SouthParkTRGame-v<Version>-windows-x64.zip   the game's update
#     SHA256SUMS.txt
# Each zip holds update-files.txt (third_party\trg-launcher\tools\make_update_files.py), so an update replaces exactly
# the release's files and never the player's (their game files, add-ons, settings, saves, logs, caches).
# The Linux AppImage and tarball come from tools\linux\build_appimage.sh and go in both releases too.
param(
  [Parameter(Mandatory)][string]$Version,
  [string]$Earlier = '',
  [string]$Out = ''
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (-not $Out) { $Out = Join-Path $root 'dist' }
$tool = Join-Path $root 'third_party\trg-launcher\tools\make_update_files.py'
$crt = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Redist\MSVC\14.44.35112\x64\Microsoft.VC143.CRT'
$crtFiles = 'msvcp140.dll', 'msvcp140_atomic_wait.dll', 'vcruntime140.dll', 'vcruntime140_1.dll'
$gameBuild = Join-Path $root 'sptr\out\build\sptr-release'
$launcherBuild = Join-Path $root 'launcher\build'

# The versions must agree: the game's CMake project, the launcher's, and this release.
foreach ($f in 'sptr\CMakeLists.txt', 'launcher\CMakeLists.txt') {
  $text = Get-Content (Join-Path $root $f) -Raw
  if ($text -notmatch "VERSION $([regex]::Escape($Version))\b") { throw "$f is not at version $Version" }
}
$parts = @(
  @{ Folder = 'SouthParkTR'; Files = @((Join-Path $launcherBuild 'south_park_tr.exe'), (Join-Path $root 'recomplauncher.json'));
     Protect = @('games', 'cache', 'save-backups', 'south_park_tr_recompiled.txt', 'south_park_tr_recompiled.prepared') },
  @{ Folder = 'SouthParkTRGame'; Id = 'south_park_tr';
     Files = @(Get-ChildItem $gameBuild -File | Where-Object { ($_.Name -eq 'south_park_tr_game.exe' -or $_.Extension -eq '.dll') -and $_.Name -notmatch '^TracyClient' } | ForEach-Object FullName);
     Protect = @('game', 'addons', 'addons.toml', 'user', 'cache', 'logs', 'south_park_tr.toml', 'shader-progress.txt') }
)
foreach ($p in $parts) { foreach ($f in $p.Files) { if (-not (Test-Path $f)) { throw "$f is missing: build it first" } } }

# No test aids in a release (the RelWithDebInfo build has them; sptr-release must not).
$exeText = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes((Join-Path $gameBuild 'south_park_tr_game.exe')))
if ($exeText -match 'SPTR_DEV_INPUT|SPTR_DEV_REMAP|SPTR_DUMP_IMAGE') { throw 'south_park_tr_game.exe still has the test aids: build sptr-release' }

$Out = [IO.Path]::GetFullPath($Out)
$top = Join-Path $Out "v$Version"
if (Test-Path $top) { throw "$top already exists" }
$tag = Join-Path $top 'packages'
New-Item -ItemType Directory -Force $tag | Out-Null
$stageRoot = Join-Path $Out "stage\v$Version"

foreach ($p in $parts) {
  $stage = Join-Path $stageRoot $p.Folder
  New-Item -ItemType Directory -Force $stage | Out-Null
  foreach ($f in $p.Files) { Copy-Item $f $stage }
  foreach ($f in $crtFiles) { Copy-Item (Join-Path $crt $f) $stage }
  # The notices of what each program is built from.
  $lic = Join-Path $stage 'licenses'
  New-Item -ItemType Directory -Force $lic | Out-Null
  if ($p.Folder -eq 'SouthParkTR') {
    Copy-Item (Join-Path $root 'third_party\trg-launcher\LICENSE') (Join-Path $lic 'trg-launcher-LICENSE.txt')
    $deps = Join-Path $launcherBuild '_deps'
    Copy-Item (Join-Path $deps 'trg_imgui_src-src\LICENSE.txt') (Join-Path $lic 'imgui-LICENSE.txt')
    Copy-Item (Join-Path $deps 'trg_sdl2_src-src\LICENSE.txt') (Join-Path $lic 'SDL2-LICENSE.txt')
    Copy-Item (Join-Path $deps 'trg_stb-src\LICENSE') (Join-Path $lic 'stb-LICENSE.txt')
  } else {
    Copy-Item (Join-Path $root 'tools\rexglue\win-amd64\licenses\*') $lic -Recurse
  }
  $zip = Join-Path $tag "$($p.Folder)-v$Version-windows-x64.zip"
  $pyArgs = @($tool, 'package', $stage, '--version', $Version, '--zip', $zip, '--asset', "$($p.Folder)-*-windows-x64.zip")
  foreach ($x in $p.Protect) { $pyArgs += @('--protect', $x) }
  if ($Earlier) { $pyArgs += @('--earlier', (Join-Path $Out "v$Earlier\packages\$($p.Folder)-v$Earlier-windows-x64.zip")) }
  $log = & python.exe @pyArgs 2>&1
  if ($LASTEXITCODE -ne 0) { $log | Select-Object -Last 10; throw "packaging $($p.Folder) failed" }
  "{0,-52} {1,6:N1} MB" -f (Split-Path -Leaf $zip), ((Get-Item $zip).Length / 1MB)
}

# The players' zip: the launcher's zip with the game's unpacked into games\south_park_tr, as the launcher's own
# download would put it (its update list included, so updates work as usual).
$players = Join-Path $stageRoot 'players'
if (Test-Path $players) { Remove-Item -Recurse -Force $players }
Expand-Archive (Join-Path $tag "SouthParkTR-v$Version-windows-x64.zip") $players
$unpack = Join-Path $stageRoot 'unpack-game'
if (Test-Path $unpack) { Remove-Item -Recurse -Force $unpack }
Expand-Archive (Join-Path $tag "SouthParkTRGame-v$Version-windows-x64.zip") $unpack
$dest = Join-Path $players 'SouthParkTR\games\south_park_tr'
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item (Join-Path $unpack 'SouthParkTRGame\*') $dest -Recurse
$playersZip = Join-Path $top "SouthParkTR-v$Version-windows-x64.zip"
& python.exe (Join-Path $PSScriptRoot 'zip_folder.py') (Join-Path $players 'SouthParkTR') $playersZip
if ($LASTEXITCODE -ne 0) { throw 'zipping the players release failed' }
"{0,-52} {1,6:N1} MB  (players: the launcher and the game)" -f (Split-Path -Leaf $playersZip), ((Get-Item $playersZip).Length / 1MB)

# One SHA256SUMS.txt per release, two spaces between hash and name, Windows line ends.
foreach ($dir in $tag, $top) {
  $sums = Get-ChildItem $dir -File | Where-Object { $_.Extension -in '.zip', '.AppImage', '.xz' } | Sort-Object Name | ForEach-Object {
    "$((Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower())  $($_.Name)"
  }
  $sums | Set-Content (Join-Path $dir 'SHA256SUMS.txt') -Encoding ascii
}
"Next: tools\linux\build_appimage.sh $Version, then every file through VirusTotal before anything is published."
