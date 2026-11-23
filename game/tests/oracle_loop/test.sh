#!/bin/sh
# game/tests/oracle_loop/test.sh — validation of the wave-2 `loop` batch:
# non-byte-matched C (drafts / attempts / hand decompilation) accepted on
# BEHAVIOURAL identity with the ROM ( A.2/B.4, references/boot-and-threads.md).
#
#  1. builds our ports (gen/ = chosen candidate per function, overrides/ = hand
#     fixes; list in gen/sources.mk, written by tools/port2/loop/gen.py select)
#     into libgamecore_w2loop.a and into the validation oracle, which links the
#     wave-1 runtime read-only (game/runtime: mipsi, ROM fallback,
#     pp_call dispatch) with our oracle driver rt/w2_oracle.c (wave-1 driver +
#     IPA register placement for direct cases);
#  2. runs the ROM-vs-C differential over every case in test/cases.txt
#     (capture contexts found by tools/port2/loop/discover.py on the repo
#     fixtures + /tmp/m64ctl dumps, plus direct cases from
#     tools/port2/loop/direct_specs.txt, some on perturbed real states (poke=)
#     and/or with libultra stubs (os=1, test/os_stubs.txt) — REF and C always
#     start from the identical state). PASS = 8 MB RDRAM + return identical
#     on every differential where the ROM itself ran cleanly;
#  3. exits nonzero on any FAIL not listed in known_failures.txt.
# Functions with no usable C at all are not in the build.
#
# Env: M64CTL (default /tmp/m64ctl), GC_BUILD_DIR, W2_ORACLE_ARGS (e.g. -v).
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -u
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}   # --build-only / BUILD_ONLY=1: compile and link every program, run none
D=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$D/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
B="$GCB/wave2-loop/main"
mkdir -p "$B"
JOBS=$( (sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4) | head -1); M=${GC_MAX_JOBS:-4}; [ "$JOBS" -gt "$M" ] && JOBS=$M   # min(ncpu, GC_MAX_JOBS=4), 

[ -f "$D/sources.mk" ] || { echo "FAIL wave2/loop: tests/oracle_loop/sources.mk missing"; exit 1; }
[ -f "$ROOT/game/runtime/test/mipsi.c" ] || { echo "FAIL wave2/loop: the runtime game/runtime missing"; exit 1; }

echo "== build (wave2/loop ports + oracle) =="
if ! make -s -C "$D" -j"$JOBS" BUILD="$B" lib oracle >"$B/build.log" 2>&1; then
  tail -30 "$B/build.log"; echo "FAIL wave2/loop: build failed ($B/build.log)"; exit 1
fi
tail -2 "$B/build.log"
if nm "$B/libgamecore_w2loop.a" 2>/dev/null | grep -q ' [TD] _*mipsi_'; then
  echo "FAIL wave2/loop: port library defines mipsi symbols"; exit 1
fi

[ "$BUILD_ONLY" = 1 ] && { echo "PASS wave2/loop (build only)"; exit 0; }
# archived copies first (: tests prefer dumps/), /tmp as a fallback
M64CTL=${M64CTL:-$( [ -d "$ROOT/dumps/m64ctl" ] && echo "$ROOT/dumps/m64ctl" || echo /tmp/m64ctl)}
W2CAP=${W2CAP:-$( [ -d "$ROOT/dumps/m64-w2-loop/cap" ] && echo "$ROOT/dumps/m64-w2-loop/cap" || echo /tmp/m64-w2-loop/cap)}
[ -d "$M64CTL" ] || echo "SKIP: $M64CTL missing — oracle runs on repo fixtures only (emulator-dump cases skipped)"
echo "== oracle: every wave2/loop function x every available real context =="
ROOT="$ROOT" M64CTL="$M64CTL" "$B/oracle" "$D/test/cases.txt" -k "$D/known_failures.txt" \
  -a "$D/test/ipa_maps.txt" -s "$D/test/os_stubs.txt" -r "$B/report.tsv" -q ${W2_ORACLE_ARGS:-} >"$B/oracle.log" 2>&1
rc=$?
grep -E '^(FAIL|KFAIL|XPASS) ' "$B/oracle.log"
sed -n '/^functions: /,$p' "$B/oracle.log" | sed 's/ported oracle/wave2\/loop oracle/'
echo "per-function report: $B/report.tsv   full log: $B/oracle.log"
#  evidence gate: the same ports + cases through the shared driver
# game/runtime/test/oracle.c (caller frame from the ROM disassembly, caller
# stack compared, VACUOUS = all-pass but the ROM wrote 0 compared bytes: not a pass)
echo "== evidence (shared oracle, ; VACUOUS is not counted as validated) =="
M64CTL="$M64CTL" W2CAP="$W2CAP" sh "$ROOT/tools/port/w2_evidence.sh" loop "$D" "$B" -- "$D/test/cases.txt" "$D/test/cases_designed.txt" "$D"/test/cases_designed_audio16*.txt -- -a "$D/test/ipa_maps.txt" -s "$D/test/os_stubs.txt" || rc=1
# : the hand ports that shadow this batch's ports in the merged production
# dispatch must agree with the ROM on this batch's cases (-x cross-check)
M64CTL="$M64CTL" W2CAP="$W2CAP" sh "$ROOT/tools/port/xcheck_w2.sh" loop "$D" "$B" -- "$B/evidence/cases_all.txt" -- -a "$D/test/ipa_maps.txt" -s "$D/test/os_stubs.txt" || rc=1
exit $rc
