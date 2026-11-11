#!/bin/bash
# tools/sbs/gate.sh — side-by-side gate (docs/081 sec. 7). DEVELOPMENT ONLY (needs the ROM and the local
# emulator tree harness/m64core-dbg; exit 2 = SKIP without them).
#
# Runs the race1p session (power-on -> start-up -> NO CONTROLLER PAK notice -> title -> menus -> TRACK 1
# race) in the emulator and in tools/playable on the same input, timing-synced, up to SBS_GATE_FRAMES
# sbs frames (default 913 = race start 613 + 10 s), and compares RDRAM at every game_loop entry
# with the expected-different list tools/sbs/expected.txt. PASS = every frame matches outside the list
# (KNOWN:* entries are filed divergences; they are listed, not failed). Also FAILs when the runner dies,
# times out, loses the timing sync, or the game-state timeline differs.
# Output: dumps/sbs/gate/report.txt (+ the per-side logs). Exit 0 PASS, 1 FAIL, 2 SKIP.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
OUT="${SBS_GATE_OUT:-$ROOT/dumps/sbs/gate}"
export SBS_FRAMES="${SBS_GATE_FRAMES:-913}"
export SBS_REQUIRE_FRAMES=$((SBS_FRAMES + 1))   # the whole window must be compared (a KNOWN timeline split does not pass it)
t0=$(date +%s)
"$HERE/sbs.sh" run race1p "$OUT" > "$OUT.log" 2>&1
rc=$?
[ $rc = 2 ] && { cat "$OUT.log"; exit 2; }
python3 "$HERE/verdict.py" "$OUT" | tee "$OUT/verdict.txt"
v=${PIPESTATUS[0]}
echo "gate: $(( $(date +%s) - t0 )) s"
exit $v
