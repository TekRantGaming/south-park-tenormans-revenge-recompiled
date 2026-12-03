#!/usr/bin/env bash
# Tests the Linux release in WSL as RecompLauncher runs it: the tarball unpacked, APPIMAGE unset, APPDIR set,
# RECOMPLAUNCHER=1 and RECOMPLAUNCHER_DATA in the folder. Everything stays in <work>/linux-test.
#   bash test_wsl.sh <version> <work folder> <game files folder>
set -uo pipefail
VERSION="$1"; WORK="$2"; FILES="$3"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
T="$WORK/linux-test"
rm -rf "$T"; mkdir -p "$T"
tar -C "$T" -xJf "$ROOT/dist/linux/SouthParkTR-v$VERSION-linux-x86_64.tar.xz"
I="$T/SouthParkTR"
export RECOMPLAUNCHER=1 RECOMPLAUNCHER_DATA="$I/recompdata" APPDIR="$I"
# Their own XDG folders, which must stay empty (portable): nothing goes in ~/.local, ~/.config or ~/.cache.
export XDG_DATA_HOME="$T/xdg/data" XDG_CACHE_HOME="$T/xdg/cache" XDG_CONFIG_HOME="$T/xdg/config"
mkdir -p "$XDG_DATA_HOME" "$XDG_CACHE_HOME" "$XDG_CONFIG_HOME"
unset APPIMAGE
mkdir -p "$RECOMPLAUNCHER_DATA"
cd "$T"
echo "== prepare"
"$I/AppRun" --prepare   "--game=$FILES/Base game/South Park - Tenorman's Revenge (World) (XBLA)/58410B80/000D0000/0E8CE545B20DE3C993C193EE655147DE14200BB758"
echo "prepare exit $?"
echo "== play (20 s, muted)"
timeout -s INT 20 "$I/AppRun" --play --apu.mute=true; echo "play exit $?"
L=$(ls -t "$RECOMPLAUNCHER_DATA/games/south_park_tr/logs/"*.log 2>/dev/null | head -1)
[ -n "$L" ] && grep -E "SPTR:|vulkan|Vulkan|error|Created" "$L" | head -20
echo "== XDG folders (should be empty)"
find "$T/xdg" -mindepth 2 | head -20
echo "== files written outside the folder?"
find "$T" -newer "$T/SouthParkTR/AppRun" -maxdepth 3 -type d | sed "s|$T||" | head -20
