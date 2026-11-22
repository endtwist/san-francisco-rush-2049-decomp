#!/bin/sh
# game/physics/test.sh — tests of the decompiled car physics / AI.
#  1. test/run_physai.sh: the physai ROM-vs-C oracle of the mirror hand ports
#     (references/car-physics.md: phases A-G and their callees, the AI driver and path search)
#     over real emulator states (dumps/) + designed perturbations;
#     PHYSAI_MUTATION=1 adds the mutation check.
#  2. test/scan_literals.py: no ROM-derived literal tables / constants in
#     game/physics and game/ai.
# Exit 0 only if every check passes.
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
G=$(cd "$HERE/.." && pwd)
CC=${CC:-cc}
BUILD=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}/physics
mkdir -p "$BUILD"
# -ffp-contract=off: MIPS R4300 has no fused multiply-add; contraction would
# change single-precision rounding and break the bit-exact replays.
CFLAGS="-std=gnu11 -O1 -Wall -Wextra -Wno-unused-but-set-variable -Wno-unused-parameter -ffp-contract=off -fno-strict-aliasing -I$G -I$G/core -I$G/runtime"
GC_BUILD_DIR=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build} sh "$HERE/test/run_physai.sh"
python3 "$HERE/test/scan_literals.py"
