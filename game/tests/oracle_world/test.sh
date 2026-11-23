#!/bin/sh
# game/tests/oracle_world/test.sh — validation of the wave-2 `world` batch ports
# (behavioural identity with the ROM;  A.2/B.4, references/boot-and-threads.md).
#  1. builds the production library (ports + registry + loud-stub fallback) and
#     refuses it if it references mipsi;
#  2. builds the validation oracle (game/runtime/test/oracle.c + mipsi, read-only
#     reuse) and runs the ROM-vs-C differential over every case in test/cases.txt
#     (captured real calls found by tools/port2/world/survey.py, direct calls on
#     real dumps from test/cases_direct.txt, and `entry` lines: real function-entry
#     states captured by the emulator in tools/port2/world/emu, from the in-repo
#     subset test/fixtures/ (always) and $W2CAP). Lines whose dump is missing
#     (/tmp/m64ctl or /tmp/m64-w2-world/cap absent) are skipped and counted;
#  3. exits nonzero on any FAIL not in known_failures.txt.
# Env: GC_BUILD_DIR (default $TMPDIR/game-build), M64CTL (default /tmp/m64ctl),
#      W2CAP (default /tmp/m64-w2-world/cap),
#      W2_ORACLE_ARGS (e.g. "-v").
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -u
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}   # --build-only / BUILD_ONLY=1: compile and link every program, run none
D=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$D/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
B="$GCB/wave2-world/make"
mkdir -p "$B"
JOBS=$( (sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4) | head -1); M=${GC_MAX_JOBS:-4}; [ "$JOBS" -gt "$M" ] && JOBS=$M   # min(ncpu, GC_MAX_JOBS=4), 

echo "== build (production lib) =="
if ! make -s -C "$D" -j"$JOBS" BUILD="$B" lib >"$B/build.log" 2>&1; then
  tail -30 "$B/build.log"; echo "FAIL wave2/world: production library build failed ($B/build.log)"; exit 1
fi
tail -1 "$B/build.log"
if nm "$B/libgamecore_w2world.a" 2>/dev/null | grep -q 'mipsi_'; then
  echo "FAIL wave2/world: production library references mipsi"; exit 1
fi
echo "== build (validation oracle) =="
if ! make -s -C "$D" -j"$JOBS" BUILD="$B" oracle >"$B/build_oracle.log" 2>&1; then
  tail -30 "$B/build_oracle.log"; echo "FAIL wave2/world: oracle build failed ($B/build_oracle.log)"; exit 1
fi
[ "$BUILD_ONLY" = 1 ] && { echo "PASS wave2/world (build only)"; exit 0; }
# archived copies first (: tests prefer dumps/), /tmp as a fallback
M64CTL=${M64CTL:-$( [ -d "$ROOT/dumps/m64ctl" ] && echo "$ROOT/dumps/m64ctl" || echo /tmp/m64ctl)}
W2CAP=${W2CAP:-$( [ -d "$ROOT/dumps/m64-w2-world/cap" ] && echo "$ROOT/dumps/m64-w2-world/cap" || echo /tmp/m64-w2-world/cap)}
[ -d "$M64CTL" ] || echo "SKIP: $M64CTL missing — cases on emulator dumps are skipped (fixtures only)"
echo "== oracle: every port x every available real context =="
ROOT="$ROOT" M64CTL="$M64CTL" "$B/oracle" "$D/test/cases.txt" -k "$D/known_failures.txt" \
  -a "$D/test/ipa_maps.txt" -r "$B/report.tsv" -q ${W2_ORACLE_ARGS:-} >"$B/oracle.log" 2>&1
rc=$?
grep -E '^(FAIL|KFAIL|XPASS) ' "$B/oracle.log"
sed -n '/^functions: /,$p' "$B/oracle.log" | grep -v 'ported oracle'
echo "per-function report: $B/report.tsv   full log: $B/oracle.log"
#  evidence gate: the same ports + cases through the shared driver
# game/runtime/test/oracle.c (caller frame from the ROM disassembly, caller
# stack compared, VACUOUS = all-pass but the ROM wrote 0 compared bytes: not a pass)
echo "== evidence (shared oracle, ; VACUOUS is not counted as validated) =="
M64CTL="$M64CTL" W2CAP="$W2CAP" sh "$ROOT/tools/port/w2_evidence.sh" world "$D" "$B" -- "$D/test/cases.txt" "$D/test/cases_designed.txt" -- -a "$D/test/ipa_maps.txt" || rc=1
summary=$(grep '^functions: ' "$B/oracle.log")
if [ $rc -ne 0 ]; then echo "FAIL wave2/world: unexpected oracle FAIL ($summary)"; exit 1; fi
if grep -q '^SKIP: no oracle case' "$B/oracle.log"; then echo "SKIP wave2/world: no case could run"; exit 0; fi
echo "PASS wave2/world: $summary"
exit 0
