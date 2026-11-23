#!/bin/sh
# game/tests/oracle_ui/test.sh — validation of the wave-2 `ui` batch
# (behavioural identity with the ROM;  A.2/B.4, references/boot-and-threads.md).
#  1. builds the production library (gen/: oracle-PASS functions only, loud
#     stub fallback) and refuses it if it references mipsi;
#  2. builds the validation oracle (gen/ + unvalidated/ candidates, wave-1
#     ROM-in-mipsi fallback, game/runtime/test/oracle.c) and runs the ROM-vs-C
#     differential over every case in test/cases.txt (captured real calls with
#     IPA register maps, and zero-arg direct calls of input-free functions on
#     real dumps; lines whose dump is missing are skipped);
#  3. exits nonzero on any FAIL not listed in known_failures.txt, or if a gen/
#     (validated) function is not PASS.
# Env: M64CTL (default /tmp/m64ctl), GC_BUILD_DIR, W2UI_ORACLE_ARGS (e.g. -v).
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -u
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}   # --build-only / BUILD_ONLY=1: compile and link every program, run none
D=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$D/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
B="$GCB/wave2-ui/build"
mkdir -p "$B"
JOBS=$( (sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4) | head -1); M=${GC_MAX_JOBS:-4}; [ "$JOBS" -gt "$M" ] && JOBS=$M   # min(ncpu, GC_MAX_JOBS=4), 

echo "== build (production lib) =="
if ! make -s -C "$D" -j"$JOBS" BUILD="$B" lib >"$B/build.log" 2>&1; then
  tail -30 "$B/build.log"; echo "FAIL wave2/ui: production library build failed"; exit 1
fi
tail -1 "$B/build.log"
if nm "$B/libgamecore_w2ui.a" 2>/dev/null | grep -q 'mipsi_'; then
  echo "FAIL wave2/ui: production library references mipsi"; exit 1
fi
echo "== build (validation oracle) =="
if ! make -s -C "$D" -j"$JOBS" BUILD="$B" oracle >"$B/build_oracle.log" 2>&1; then
  tail -30 "$B/build_oracle.log"; echo "FAIL wave2/ui: oracle build failed"; exit 1
fi
tail -1 "$B/build_oracle.log"
[ "$BUILD_ONLY" = 1 ] && { echo "PASS wave2/ui (build only)"; exit 0; }
# archived copies first (: tests prefer dumps/), /tmp as a fallback
M64CTL=${M64CTL:-$( [ -d "$ROOT/dumps/m64ctl" ] && echo "$ROOT/dumps/m64ctl" || echo /tmp/m64ctl)}
W2CAP=${W2CAP:-$( [ -d "$ROOT/dumps/m64-w2-ui/cap" ] && echo "$ROOT/dumps/m64-w2-ui/cap" || echo /tmp/m64-w2-ui/cap)}
[ -d "$M64CTL" ] || echo "SKIP: $M64CTL missing — oracle runs on repo fixtures only"
echo "== oracle: every candidate x every available real context =="
 # ROM-callee register maps: ours first (the wave-1 file ends with the comment that stops the reader)
cat "$D/test/ipa_maps_ui.txt" "$ROOT/game/tests/oracle/test/ipa_maps.txt" >"$B/ipa_maps.txt"
ROOT="$ROOT" M64CTL="$M64CTL" W2CAP="$W2CAP" "$B/oracle" "$D/test/cases.txt" -k "$D/known_failures.txt" \
  -a "$B/ipa_maps.txt" -r "$B/report.tsv" -q ${W2UI_ORACLE_ARGS:-} >"$B/oracle.log" 2>&1
rc=$?
grep -E '^(FAIL|KFAIL|XPASS) ' "$B/oracle.log"
sed -n '/^functions: /,$p' "$B/oracle.log"
# every validated (gen/) function must PASS
bad=0
GENS=$(make -s -C "$D" list-ports)   # the validated ports (sources.mk UI_GEN_SRCS; )
for f in $GENS; do
  n=$(basename "$f" .c); [ "$n" = registry ] && continue
  v=$(awk -F'\t' -v n="$n" '$1==n{print $4}' "$B/report.tsv")
  if [ "$v" != PASS ]; then echo "FAIL wave2/ui: validated function $n is ${v:-missing} (must be PASS)"; bad=1; fi
done
#  evidence gate: the same ports + cases through the shared driver
# (+ test/cases_designed.txt: hand-designed perturbations, ; their os=1
# lines use test/os_stubs.txt)
# game/runtime/test/oracle.c (caller frame from the ROM disassembly, caller
# stack compared, VACUOUS = all-pass but the ROM wrote 0 compared bytes: not a pass)
echo "== evidence (shared oracle, ; VACUOUS is not counted as validated) =="
M64CTL="$M64CTL" W2CAP="$W2CAP" sh "$ROOT/tools/port/w2_evidence.sh" ui "$D" "$B" -- "$D/test/cases.txt" "$D/test/cases_designed.txt" -- -a "$B/ipa_maps.txt" -s "$D/test/os_stubs.txt" || rc=1
# : the hand ports that shadow this batch's ports in the merged production
# dispatch must agree with the ROM on this batch's cases (-x cross-check)
M64CTL="$M64CTL" W2CAP="$W2CAP" sh "$ROOT/tools/port/xcheck_w2.sh" ui "$D" "$B" -- "$B/evidence/cases_all.txt" -- -a "$B/ipa_maps.txt" -s "$D/test/os_stubs.txt" || rc=1
echo "per-function report: $B/report.tsv   full log: $B/oracle.log"
[ $rc -ne 0 ] && exit $rc
[ $bad -ne 0 ] && exit 1
npass=$(echo $GENS | wc -w | tr -d ' ')
echo "PASS wave2/ui: $npass validated functions identical to the ROM on every captured context"
exit 0
