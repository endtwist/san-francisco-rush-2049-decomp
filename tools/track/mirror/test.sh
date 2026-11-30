#!/bin/sh
# game/track/test.sh — build + run every track validation harness.
# Exits 0 only if all validations pass. Runs from any cwd.
GC_TREE=$(cd "$(dirname "$0")/../../../game" && pwd); export GC_TREE   # the game tree, for the repo tools it runs
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${TMPDIR:-/tmp}/game-track-$$"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT
CC="${CC:-cc}"
CFLAGS="-std=c11 -O2 -Wall -Wextra -Werror -ffp-contract=off"

echo "== track: build"
$CC $CFLAGS -o "$OUT/test_collision" "$HERE/test_collision.c" "$HERE/track_collision.c" "$HERE/track_mem.c" -lm
$CC $CFLAGS -o "$OUT/test_render" "$HERE/test_render.c" "$HERE/track_render.c" "$HERE/track_mem.c" -lm

# The .pages fixtures are RDRAM pages cut from emulator race dumps (track_mem.c): not in the repository,
# like the dumps; the checks SKIP without them.
if [ -f "$HERE/fixtures/coll_b0b1.pages" ]; then
echo "== track: wheel ground query 0x800C6AA0 (fixtures cut from consecutive-frame race dumps)"
for fx in coll_b0b1 coll_c4c5; do
    "$OUT/test_collision" fixture "$HERE/fixtures/$fx.pages" "$HERE/fixtures/$fx.txt"
done

echo "== track: render-side functions (fixtures)"
"$OUT/test_render" fixture "$HERE/fixtures"
else
    echo "SKIP: fixtures/*.pages (emulator RDRAM captures) not present"
fi

# Optional full re-validation against the raw burst dumps (big, not in repo).
B=/tmp/m64-track/b1
if [ -f "$B/a_00.bin" ]; then
    echo "== track: full burst re-validation ($B)"
    for s in a b c d; do
        for i in 0 1 2 3 4; do
            j=$((i + 1))
            "$OUT/test_collision" pair "$B/${s}_0$i.bin" "$B/${s}_0$j.bin" 1
        done
    done
    for f in a_00 b_02 c_02 d_04; do "$OUT/test_render" dump "$B/$f.bin" 1; done
else
    echo "SKIP: burst dumps $B not present (fixtures above still ran)"
fi
M=/tmp/m64ctl
if [ -f "$M/rdram_T4.bin" ]; then
    echo "== track: render re-validation on legacy dumps ($M)"
    for f in rdram_race2_true rdram_T4 rdram_menu rdram_new_true; do "$OUT/test_render" dump "$M/$f.bin" 0; done
else
    echo "SKIP: legacy dumps $M not present"
fi
echo "== track: ALL PASS"
