#!/bin/sh
# game/frontend validation: builds the ports + the MIPS reference
# interpreter and runs every differential scenario against the ROM's own code
# on real emulator RDRAM dumps (fixtures/*.bin.gz). Exit 0 only if all pass.
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -e
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}; export BUILD_ONLY   # compile and link every program, run none
HERE="$(cd "$(dirname "$0")" && pwd)"
CC="${CC:-cc}"
WORK="${TMPDIR:-/tmp}/game_frontend_test.$$"
mkdir -p "$WORK"
trap 'rm -rf "$WORK"' EXIT

# fixtures (gzipped 8 MB RDRAM dumps)
missing=0
for f in title mainmenu players mode track car; do
    if [ -f "$HERE/fixtures/$f.bin.gz" ]; then
        gzip -dc "$HERE/fixtures/$f.bin.gz" > "$WORK/$f.bin"
    else
        missing=1
    fi
done
if [ "$missing" = 1 ]; then
    echo "SKIP: some fixtures missing in $HERE/fixtures (scenarios using them will SKIP)"
fi

CFLAGS="-std=c11 -O1 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wno-tautological-compare -ffp-contract=off -fno-strict-aliasing"
SRCS="$(ls "$HERE"/test/mirror/fe_*.c)"   # the RDRAM-mirror front end (test-only copy: the register-level translations and the mirror ports, not in libgamecore or lib.mk; the game runs the native implementations)
$CC $CFLAGS -o "$WORK/fe_diff" $SRCS "$HERE/test/mipsi.c" "$HERE/test/fe_diff.c" -lm

if [ "$BUILD_ONLY" = 1 ]; then
    $CC $CFLAGS -o "$WORK/fe_nav" $SRCS "$HERE/test/fe_nav_demo.c" -lm
    fe10_rc=0; sh "$HERE/test_fe10.sh" > "$WORK/fe10.log" 2>&1 || fe10_rc=$?
    [ "$fe10_rc" = 0 ] || { tail -20 "$WORK/fe10.log"; echo "FAIL: fe10 build"; exit 1; }
    echo "PASS frontend (build only)"; exit 0
fi
# 1) differential validation vs the ROM's own code (all scenarios)
"$WORK/fe_diff" -d "$WORK" "$@"
[ $# -gt 0 ] && exit 0

# 2) navigation through the app-facing API (no oracle): the states on rendered
#    frames must equal the distinct states of the emulator trace
#    (fixtures/nav_trace.log, read at run time) from SELECT MODE to race load
$CC $CFLAGS -o "$WORK/fe_nav" $SRCS "$HERE/test/fe_nav_demo.c" -lm
"$WORK/fe_nav" "$WORK" "$HERE/fixtures/nav_trace.log" 2>/dev/null

# 3) pixel check of draw_text positions vs emulator screenshots
PIX="$HERE/../../tools/frontend/text_pixel_check.py"
if command -v python3 >/dev/null 2>&1 && [ -f "$PIX" ]; then
    echo "pixel check: SELECT MODE (T1 0x803A6B50)"
    "$WORK/fe_diff" -d "$WORK" -v mode_draw_real_metrics 2>&1 | python3 -B "$PIX" "$HERE/fixtures/shot_mode.raw.gz"
    echo "pixel check: MAIN MENU (T1 0x803ADDA8)"
    "$WORK/fe_diff" -d "$WORK" -v main_draw_real_metrics 2>&1 | python3 -B "$PIX" "$HERE/fixtures/shot_mainmenu.raw.gz"
    echo "pixel check: MAIN MENU screen (T3 0x803AE1C0)"
    "$WORK/fe_diff" -d "$WORK" -v t3_draw_main_screen 2>&1 | python3 -B "$PIX" "$HERE/fixtures/shot_mainmenu.raw.gz"
    echo "pixel check (informational, detector unreliable on bordered pills): players/track/car"
    "$WORK/fe_diff" -d "$WORK" -v t3_draw_players_screen 2>&1 | python3 -B "$PIX" "$HERE/fixtures/shot_players.raw.gz" | tail -1 || true
    "$WORK/fe_diff" -d "$WORK" -v t3_draw_track_screen 2>&1 | python3 -B "$PIX" "$HERE/fixtures/shot_track.raw.gz" | tail -1 || true
    "$WORK/fe_diff" -d "$WORK" -v t3_draw_car_screen_b 2>&1 | python3 -B "$PIX" "$HERE/fixtures/shot_car.raw.gz" | tail -1 || true
else
    echo "SKIP: pixel check (python3 or tools/frontend/text_pixel_check.py missing)"
fi
# lane fe10: the SELECT TRACK / car-select hand ports, ROM-vs-C oracle over every fe10_*.c
# target (FE10_MUTATION=1 adds the mutation check). Fails the suite on any FAIL.
echo "fe10 oracle (game/frontend/test_fe10.sh)"
fe10_rc=0; sh "$HERE/test_fe10.sh" > "$WORK/fe10.log" 2>&1 || fe10_rc=$?
grep -E '^(VALIDATED|FAIL|UNTESTED|VACUOUS|COVER|PASS fe10)' "$WORK/fe10.log" || true
[ "$fe10_rc" = 0 ] || { tail -20 "$WORK/fe10.log"; echo "FAIL: fe10 oracle"; exit 1; }
echo "game/frontend: ALL VALIDATIONS PASSED"
