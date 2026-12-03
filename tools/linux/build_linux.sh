#!/usr/bin/env bash
# Builds the game and the launcher for Linux (in WSL Ubuntu 24.04, or any Linux with clang-20, cmake and ninja).
# Everything stays inside the repository: sptr/out/build/sptr-linux-release and launcher/build-linux.
#
#   wsl -d Ubuntu-24.04 -- bash "/mnt/d/.../repo/tools/linux/build_linux.sh"
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
JOBS="${JOBS:-$(nproc)}"

echo "== game"
cd "$ROOT/sptr"
cmake --preset sptr-linux-release > "$ROOT/sptr/out/linux-configure.log" 2>&1 || { tail -30 "$ROOT/sptr/out/linux-configure.log"; exit 1; }
cmake --build out/build/sptr-linux-release -j "$JOBS" 2>&1 | tail -5

echo "== launcher"
configure_launcher() {
  cmake -S "$ROOT/launcher" -B "$ROOT/launcher/build-linux" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER=clang-20 -DCMAKE_CXX_COMPILER=clang++-20 > "$ROOT/launcher/linux-configure.log" 2>&1 ||
    { tail -30 "$ROOT/launcher/linux-configure.log"; exit 1; }
}
configure_launcher
# An apostrophe in the path ("Let's") breaks SDL2's custom commands under Ninja: quote them and configure again.
SDL2_SRC="$ROOT/launcher/build-linux/_deps/trg_sdl2_src-src"
if [[ "$ROOT" == *"'"* && -f "$SDL2_SRC/CMakeLists.txt" ]]; then
  python3 "$ROOT/tools/linux/sdl2_verbatim.py" "$SDL2_SRC"
  configure_launcher
fi
cmake --build "$ROOT/launcher/build-linux" -j "$JOBS" 2>&1 | tail -5

ls -la "$ROOT/sptr/out/build/sptr-linux-release/south_park_tr_game" "$ROOT/launcher/build-linux/south_park_tr"
