#!/usr/bin/env bash
# Linux counterpart of build.cmd: runs the host tests under wine, then builds native/halo_hud.dll.
#   native/build.sh            tests and DLL
#   native/build.sh --tests    tests only
# Needs zig (0.15.2 or 0.17.0; set ZIG if it is not on PATH) and wine. The tests get a wine prefix of their own.
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")"
ZIG=${ZIG:-zig}
command -v "$ZIG" >/dev/null || { echo "build: zig not found; put it on PATH or set ZIG" >&2; exit 1; }
command -v wine >/dev/null || { echo "build: wine not found; the tests are Windows programs" >&2; exit 1; }
export WINEPREFIX=${HALO_WINEPREFIX:-${XDG_CACHE_HOME:-$HOME/.cache}/f1-25-addon-tests/wine} WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml='
mkdir -p build "$WINEPREFIX"
FLAGS=(c++ -target x86_64-windows-gnu -std=c++20 -DWIN32_LEAN_AND_MEAN -DNOMINMAX -I include)
run_test() {  # name, program arguments, then the sources
    local name=$1 args=$2; shift 2
    "$ZIG" "${FLAGS[@]}" -O1 -Wall -Wextra -o "build/$name.exe" "tests/$name.cpp" "$@"
    # shellcheck disable=SC2086
    wine "build/$name.exe" $args
}
run_test test_game_state build/leaves.txt src/game_state_f1_25.cpp src/hud_model.cpp src/halo_track.cpp src/gmeter.cpp
run_test test_tower build src/tower_reader.cpp src/tower_model.cpp src/tower_leaves.cpp src/tower_state.cpp \
    src/diag_log.cpp src/tower_anim.cpp
run_test test_tower_state '' src/tower_state.cpp
run_test test_gmeter '' src/gmeter.cpp src/hud_model.cpp src/halo_track.cpp
run_test test_halo_anim ''
run_test test_cards build src/tower_reader.cpp src/tower_state.cpp
run_test test_elements ''
run_test test_look_back ''
[ "${1:-}" = --tests ] && exit 0
"$ZIG" "${FLAGS[@]}" -O2 -shared -s -o halo_hud.dll src/halo_hud.cpp src/game_state_f1_25.cpp src/hud_model.cpp \
    src/diag_log.cpp src/halo_track.cpp src/gmeter.cpp src/tower_reader.cpp src/tower_model.cpp src/tower_leaves.cpp \
    src/tower_anim.cpp src/tower_state.cpp
echo "built $PWD/halo_hud.dll"
