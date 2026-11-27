#!/bin/bash
# game/race/rftest/run_rf.sh — build + run the raceframe ROM-vs-C oracle over
# the real-state and designed case files rftest/cases_rf_*.txt. Targets anim / pos / orient run the
# registered port frontend/fe10_attract.c (batch 11; also validated by frontend/test_fe10.sh).
#   RF_MUTATION=1   also run the mutation check (rftest/mutate_rf.py)
#   ONLY=name[,name]  restrict to targets
# States: dumps/load10/emu (first race frames) and dumps/crash10/states (in-race polls).
# Missing states: SKIP (exit 0, says so). Exit 0 only if every differential agrees, every
# target is VALIDATED with >= 80 % ROM branch outcomes (and, with mutation, >= 80 % kill).
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -e
BUILD_ONLY=${BUILD_ONLY:-0}   # BUILD_ONLY=1: compile and link, run nothing
D=$(cd "$(dirname "$0")" && pwd)
P=$(cd "$D/.." && pwd)
G=$(cd "$P/.." && pwd)
R=$(cd "$G/.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}/raceframe
mkdir -p "$GCB"
DUMPS=${DUMPS:-$R/dumps}
export DUMPS
if [ "$BUILD_ONLY" != 1 ] && { [ ! -f "$DUMPS/load10/emu/v00_grid.bin.gz" ] || [ ! -f "$DUMPS/crash10/states/MANIFEST.sha256" ]; }; then
  echo "SKIP raceframe: no states in $DUMPS/load10/emu / $DUMPS/crash10/states (development data)"; exit 0
fi
CC=${CC:-cc}
# the production libraries (native state, platform kernel, registry, the boot layer the ports name)
LB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
make -s -C "$G/runtime" lib GC_BUILD_DIR="$LB" >/dev/null
make -s -C "$G" lib BUILD="$LB/lib" >/dev/null
$CC -O2 -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -Wall -Wno-unused-parameter \
    -I"$G" -I"$G/core" -I"$G/runtime" -o "$GCB/oracle_rf" \
    "$D/oracle_rf.c" "$G/frontend/fe10_attract.c" "$P/rf_sound.c" "$P/rf_quad.c" "$G/runtime/pp_registry.c" "$G/runtime/test/pp_fallback_rom.c" \
    "$G/runtime/test/mipsi.c" "$G/core/core.c" "$G/core/test/rdram_mirror.c" "$LB/ported/libgamecore_ported.a" "$LB/lib/libgamecore.a" "$G/core/pi_map.c" -lz -lm -lpthread
[ "$BUILD_ONLY" = 1 ] && { echo "PASS raceframe (build only)"; exit 0; }
cat "$D"/cases_rf_*.txt >"$GCB/cases_rf.txt"
set +e
"$GCB/oracle_rf" "$GCB/cases_rf.txt" -m "$D/ipa_maps_rf.txt" ${ONLY:+-f $ONLY} -c "$GCB/branches_unexecuted.txt" | tee "$GCB/oracle_rf.out" | grep -v '^INVALID'
rc=${PIPESTATUS[0]}
# every target VALIDATED and >= 80 % branch outcomes
if grep -qE '^(FAIL|UNTESTED|VACUOUS)' "$GCB/oracle_rf.out"; then rc=1; fi
awk '/^COVER/ { split($0, x, "= "); p = x[2] + 0; if (p < 80.0) bad = 1 } END { exit bad }' "$GCB/oracle_rf.out" || rc=1
rc2=0
if [ "${RF_MUTATION:-0}" = 1 ]; then
  GC_BUILD_DIR="$GCB" python3 "$D/mutate_rf.py" "$GCB/cases_rf.txt" ${ONLY:+--only $ONLY} --per ${RF_MUT_PER:-100000}; rc2=$?
fi
[ $rc -eq 0 ] && [ $rc2 -eq 0 ]
