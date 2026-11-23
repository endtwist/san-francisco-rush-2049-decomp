#!/bin/sh
# game/tests/oracle_vehicle/test.sh — ROM-vs-C oracle for the wave-2 vehicle batch
# (tools/port2/batches/vehicle.txt; README.md). Runs from any cwd.
#
#  1. builds the production object library (no mipsi symbols allowed);
#  2. builds the validation oracle (same objects + game/runtime runtime,
#     ROM-in-mipsi fallback) and runs every case of test/cases.txt (real call
#     contexts found by tools/port2/vehicle/discover.py on the repo fixtures,
#     /tmp/m64ctl and /tmp/m64-w2-vehicle dumps; missing dumps are skipped);
#  3. exits nonzero on any FAIL not listed in known_failures.txt.
# Env: M64CTL (default /tmp/m64ctl), GC_BUILD_DIR, PP_ORACLE_ARGS (e.g. -v).
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -u
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}   # --build-only / BUILD_ONLY=1: compile and link every program, run none
D=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$D/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
B="$GCB/wave2-vehicle/final"
mkdir -p "$B"
JOBS=$( (sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4) | head -1); M=${GC_MAX_JOBS:-4}; [ "$JOBS" -gt "$M" ] && JOBS=$M   # min(ncpu, GC_MAX_JOBS=4), 

echo "== build (wave-2 vehicle production objects) =="
if ! make -s -C "$D" -j"$JOBS" BUILD="$B" lib >"$B/build.log" 2>&1; then
  tail -30 "$B/build.log"; echo "FAIL wave2/vehicle: library build failed ($B/build.log)"; exit 1
fi
tail -1 "$B/build.log"
if nm "$B/libgamecore_w2_vehicle.a" 2>/dev/null | grep -q 'mipsi_'; then
  echo "FAIL wave2/vehicle: production objects reference mipsi"; exit 1
fi
echo "== build (validation oracle) =="
if ! make -s -C "$D" -j"$JOBS" BUILD="$B" oracle >"$B/build_oracle.log" 2>&1; then
  tail -30 "$B/build_oracle.log"; echo "FAIL wave2/vehicle: oracle build failed"; exit 1
fi
[ "$BUILD_ONLY" = 1 ] && { echo "PASS wave2/vehicle (build only)"; exit 0; }
# archived copies first (: tests prefer dumps/), /tmp as a fallback
M64CTL=${M64CTL:-$( [ -d "$ROOT/dumps/m64ctl" ] && echo "$ROOT/dumps/m64ctl" || echo /tmp/m64ctl)}
W2CAP=${W2CAP:-$( [ -d "$ROOT/dumps/m64-w2-vehicle/cap" ] && echo "$ROOT/dumps/m64-w2-vehicle/cap" || echo /tmp/m64-w2-vehicle/cap)}
[ -d "$M64CTL" ] || echo "SKIP: $M64CTL missing — emulator-dump cases are skipped (fixtures only)"
echo "== oracle: every wave-2 vehicle port x every available real context =="
ROOT="$ROOT" M64CTL="$M64CTL" "$B/oracle" "$D/test/cases.txt" -s "$D/test/os_stubs.txt" -k "$D/known_failures.txt" \
  -a "$D/test/ipa_maps.txt" -r "$B/report.tsv" -q ${PP_ORACLE_ARGS:-} >"$B/oracle.log" 2>&1
rc=$?
grep -E '^(FAIL|KFAIL|XPASS) ' "$B/oracle.log" | grep -v ' oracle: '
sed -n '/^functions: /,$p' "$B/oracle.log" | sed 's/ported oracle/wave2\/vehicle oracle/; s/ ported | / vehicle ports | /'
echo "per-function report: $B/report.tsv   full log: $B/oracle.log"
#  evidence gate: the same ports + cases through the shared driver
# game/runtime/test/oracle.c (caller frame from the ROM disassembly, caller
# stack compared, VACUOUS = all-pass but the ROM wrote 0 compared bytes: not a pass)
echo "== evidence (shared oracle, ; VACUOUS is not counted as validated) =="
M64CTL="$M64CTL" W2CAP="$W2CAP" sh "$ROOT/tools/port/w2_evidence.sh" vehicle "$D" "$B" -- "$D/test/cases.txt" "$D/test/cases_designed.txt" "$D"/test/cases_designed_audio16*.txt -- -a "$D/test/ipa_maps.txt" -s "$D/test/os_stubs.txt" || rc=1
# : the hand ports that shadow this batch's ports in the merged production
# dispatch must agree with the ROM on this batch's cases (-x cross-check)
M64CTL="$M64CTL" W2CAP="$W2CAP" sh "$ROOT/tools/port/xcheck_w2.sh" vehicle "$D" "$B" -- "$B/evidence/cases_all.txt" -- -a "$D/test/ipa_maps.txt" -s "$D/test/os_stubs.txt" || rc=1
exit $rc
