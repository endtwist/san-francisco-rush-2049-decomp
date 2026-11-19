#!/bin/sh
# game/physics/test.sh — tests of the decompiled car physics / AI.
#  1. test_physics: legacy fixture replays of the host-struct ports
#     (fixtures/*.gcfx, de-swapped RDRAM slices cut by tools/make_fixtures.c).
#  2. test/oracle.c: legacy ROM-vs-C oracle of the host-struct ports
#     (car_pre_phase, car_integrate, engine, trig, ai_throttle_control).
#  3. test/run_physai.sh: the physai ROM-vs-C oracle of the mirror hand ports
#     (references/car-physics.md: phases A-G and their callees, the AI driver and path search)
#     over real emulator states (dumps/) + designed perturbations;
#     PHYSAI_MUTATION=1 adds the mutation check.
#  4. test/scan_literals.py: no ROM-derived literal tables / constants in
#     game/physics and game/ai.
# Exit 0 only if every check passes.
GC_TREE=$(cd "$(dirname "$0")/.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
G=$(cd "$HERE/.." && pwd)
CC=${CC:-cc}
BUILD=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}/physics
mkdir -p "$BUILD"
. "$GC_TREE/native_branch.sh"
if native_mixed; then
  native_defer "test_physics, test_oracle and the physai oracle link pa_*.c, of which pa_flag_reset, pa_input_smooth and pa_pre_sub are converted and read the native state"
else
# -ffp-contract=off: MIPS R4300 has no fused multiply-add; contraction would
# change single-precision rounding and break the bit-exact replays.
CFLAGS="-std=gnu11 -O1 -Wall -Wextra -Wno-unused-but-set-variable -Wno-unused-parameter -ffp-contract=off -fno-strict-aliasing -I$G -I$G/core -I$G/runtime"
SRC="car_engine.c car_integrate.c car_prephase.c helpers.c ai_driver.c physics_host.c"
set --
for f in $SRC; do set -- "$@" "$HERE/$f"; done
for f in "$HERE"/pa_*.c "$G"/ai/ai_*.c; do set -- "$@" "$f"; done
# the host-struct callees reach the mirror hand ports, which call through
# pp_call: production runtime (registry + loud-stub fallback) for test_physics
$CC $CFLAGS -o "$BUILD/test_physics" "$HERE/test_physics.c" "$HERE/test/pp_empty_registry.c" "$@" \
    "$G/runtime/pp_registry.c" "$G/runtime/pp_fallback_stub.c" \
    "$G/core/core.c" "$G/core/os_shim.c" -lz -lm
# legacy ROM differential oracle: the validation runtime (ROM callees in mipsi)
$CC $CFLAGS -o "$BUILD/test_oracle" "$HERE/test/oracle.c" "$HERE/test/mipsi.c" "$HERE/test/pp_empty_registry.c" "$@" \
    "$G/runtime/pp_registry.c" "$G/runtime/pp_fallback_stub.c" \
    "$G/core/core.c" "$G/core/os_shim.c" -lz -lm
"$BUILD/test_physics" "$HERE/fixtures"
"$BUILD/test_oracle" "$HERE/fixtures"
GC_BUILD_DIR=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build} sh "$HERE/test/run_physai.sh"
fi
python3 "$HERE/test/scan_literals.py"
