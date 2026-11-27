#!/bin/sh
# game/unlocks/test.sh — unlock system + cheats.
#  1. ROM differential oracle (test/oracle.c): decompiled C vs the original
#     MIPS code (main + ovl1, from fixtures/base_carselect.gcfx.gz) run in the
#     mipsi interpreter, whole-RDRAM byte compare + callee-sequence compare
#     + ROM branch coverage.
#  2. Emulator replay (test/replay.c): the per-frame button words recorded
#     from a real mupen64plus session (fixtures/emu_cheats.trace.gz) are fed to the C
#     and the resulting cheat state must equal the emulator's RDRAM dumps
#     (fixtures/emu_s0*.gcfx.gz).
#  3. Static ROM checks (test/replay.c): gamecode/ovl1/strings inflated from
#     the .z64; cheat-code table, labels, part names, gear table == references/unlocks-and-cheats.md.
# Exit 0 only if everything passes. Needs zlib. Runs from any cwd.
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -eu
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}   # --build-only / BUILD_ONLY=1: compile and link every program, run none
HERE=$(cd "$(dirname "$0")" && pwd)
CC=${CC:-cc}
BUILD=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}/unlocks
mkdir -p "$BUILD"
CFLAGS="-std=c11 -O1 -Wall -Wextra -Wno-missing-field-initializers -ffp-contract=off -fno-strict-aliasing"
SRC="$HERE/test/unlocks.c $HERE/test/cheats.c $HERE/../core/core.c $HERE/../core/test/rdram_mirror.c $HERE/../core/os_shim.c $HERE/../core/pi_map.c"
$CC $CFLAGS -o "$BUILD/oracle" "$HERE/test/oracle.c" "$HERE/test/mipsi.c" $SRC -lz -lm
$CC $CFLAGS -o "$BUILD/replay" "$HERE/test/replay.c" $SRC -lz -lm
[ "$BUILD_ONLY" = 1 ] && { echo "PASS unlocks (build only)"; exit 0; }
rc=0
"$BUILD/oracle" "$HERE/fixtures" || rc=1
"$BUILD/replay" "$HERE/fixtures" || rc=1
exit $rc
