#!/bin/bash
# game/crash/test/run_crash.sh — build + run the crash10 ROM-vs-C oracle over
# the real-state and designed case files test/cases_crash_*.txt.
#   CRASH_MUTATION=1  also run the mutation check (test/mutate_crash.py)
#   ONLY=name[,name]  restrict to targets
# States: dumps/crash10/states (cut from the wreck captures by tools/gate/crash_states.py,
# MANIFEST.sha256 checked) and, for the stunt-mode cases, dumps/physai. Missing states:
# SKIP (exit 0, says so). Exit 0 only if every differential agrees (and, with mutation,
# >= 80 % kill).
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -e
BUILD_ONLY=${BUILD_ONLY:-0}   # BUILD_ONLY=1: compile and link every program, run none
D=$(cd "$(dirname "$0")" && pwd)
P=$(cd "$D/.." && pwd)
G=$(cd "$P/.." && pwd)
R=$(cd "$G/.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}/crash
mkdir -p "$GCB"
DUMPS=${DUMPS:-$R/dumps}
export DUMPS
if [ "$BUILD_ONLY" != 1 ] && [ ! -f "$DUMPS/crash10/states/MANIFEST.sha256" ]; then
  echo "SKIP crash: no states in $DUMPS/crash10/states (tools/gate/crash_states.py)"; exit 0
fi
if [ "$BUILD_ONLY" != 1 ] && ! (cd "$DUMPS/crash10/states" && shasum -a 256 -c --quiet MANIFEST.sha256); then
  echo "FAIL crash: archived states differ from MANIFEST.sha256"; exit 1
fi
CC=${CC:-cc}
# the production libraries (native state, platform kernel, the boot layer the ports name)
LB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
make -s -C "$G/runtime" lib GC_BUILD_DIR="$LB" >/dev/null
make -s -C "$G" lib BUILD="$LB/lib" >/dev/null
$CC -O2 -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -Wall -Wno-unused-parameter \
    -I"$G" -I"$G/core" -I"$G/runtime" -o "$GCB/oracle_crash" \
    "$D/oracle_crash.c" "$P"/crash_detect.c "$P"/crash_effect.c "$P"/crash_wreck.c "$G/runtime/pp_registry.c" "$G/runtime/test/pp_fallback_rom.c" \
    "$G/runtime/test/mipsi.c" "$G/core/core.c" "$G/core/test/rdram_mirror.c" "$LB/ported/libgamecore_ported.a" "$LB/lib/libgamecore.a" "$G/core/pi_map.c" \
    "$G/physics/pa_flag_reset.c" "$G/physics/pa_input_smooth.c" "$G/physics/pa_pre_sub.c" -lz -lm -lpthread
[ "$BUILD_ONLY" = 1 ] && { echo "PASS crash (build only)"; exit 0; }
cat "$D"/cases_crash_*.txt >"$GCB/cases_crash.txt"
set +e
"$GCB/oracle_crash" "$GCB/cases_crash.txt" -m "$G/tests/oracle/test/capture_maps.txt" ${ONLY:+-f $ONLY} -c "$GCB/branches_unexecuted.txt"; rc=$?
rc2=0
if [ "${CRASH_MUTATION:-0}" = 1 ]; then
  GC_BUILD_DIR="$GCB" python3 "$D/mutate_crash.py" "$GCB/cases_crash.txt" ${ONLY:+--only $ONLY}; rc2=$?
fi
[ $rc -eq 0 ] && [ $rc2 -eq 0 ]
