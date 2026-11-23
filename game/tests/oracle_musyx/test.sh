#!/bin/sh
# game/tests/oracle_musyx/test.sh — wave-2 batch musyx: ROM-vs-C oracle over every real context.
# Builds the musyx oracle (Makefile: our ports + rt/oracle_w2.c + the wave-1 validation
# runtime from game/runtime, read-only) and runs every line of cases.txt (captures
# under real parents + direct0 calls of zero-parameter functions on real dumps; ${M64CTL}
# lines are skipped when /tmp/m64ctl is absent) and cases_entry.txt (real function-entry
# captures from the musyx capture emulator; ${W2CAP} lines skipped when absent), sharded by function over the CPUs, with argmaps and
# IPA maps. Gate: exit 1 on any FAIL not listed in known_failures.txt (KFAIL).
# Verdicts: $B/report.tsv (merged); logs: $B/shard*.log. Also runs game/audio/test.sh (mixer
# fixtures + mixer mutants) and the evidence pass over cases_designed.txt. Picked up by run_all.sh through a
# game/tests/oracle_all.sh that runs gamecore/wave2/*/test.sh (run_all globs one level deep).
GC_TREE=$(cd "$(dirname "$0")/../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs
set -u
case "${1:-}" in --build-only) BUILD_ONLY=1; shift;; esac; BUILD_ONLY=${BUILD_ONLY:-0}   # --build-only / BUILD_ONLY=1: compile and link every program, run none
D=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$D/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
B="$GCB/wave2-musyx/test"
mkdir -p "$B"
JOBS_NCPU=$( (sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4) | head -1); M=${GC_MAX_JOBS:-4}; [ "$JOBS_NCPU" -gt "$M" ] && JOBS_NCPU=$M   # min(ncpu, GC_MAX_JOBS=4), 
JOBS=${W2_JOBS:-$JOBS_NCPU}
echo "== build (musyx oracle) =="
if ! make -s -C "$D" -j"$JOBS" BUILD="$B" oracle lib >"$B/build.log" 2>&1; then
  tail -30 "$B/build.log"; echo "FAIL wave2-musyx: build failed ($B/build.log)"; exit 1
fi
tail -2 "$B/build.log"
if [ "$BUILD_ONLY" = 1 ]; then
  # the audio suite (mixer programs and mutants) builds too
  if ! GC_BUILD_DIR="$GCB" sh "$ROOT/game/audio/test.sh" --build-only > "$B/audio_test.log" 2>&1; then
    tail -20 "$B/audio_test.log"; echo "FAIL wave2-musyx: game/audio/test.sh --build-only ($B/audio_test.log)"; exit 1
  fi
  echo "PASS wave2-musyx (build only)"; exit 0
fi
# archived copies first (: tests prefer dumps/), /tmp as a fallback
M64CTL=${M64CTL:-$( [ -d "$ROOT/dumps/m64ctl" ] && echo "$ROOT/dumps/m64ctl" || echo /tmp/m64ctl)}
W2CAP=${W2CAP:-$( [ -d "$ROOT/dumps/m64-w2-musyx/cap" ] && echo "$ROOT/dumps/m64-w2-musyx/cap" || echo /tmp/m64-w2-musyx/cap)}
[ -d "$M64CTL" ] || echo "SKIP: $M64CTL missing — emulator-dump cases skipped, fixtures only"
[ -d "$W2CAP" ] || echo "SKIP: $W2CAP missing — real function-entry captures skipped (tools/port2/musyx/emu/run_session.sh recreates them)"
# all cases: parent captures + direct0 (cases.txt) and real function-entry captures (cases_entry.txt)
# + cases_boot.txt (tools/port2/musyx/boot_cases.py): real power-on entries of the audio start-up
#   path (w2cap captures archived in dumps/musyx/cap, references/audio-musyx.md)
cat "$D/cases.txt" "$D/cases_entry.txt" "$D/cases_boot.txt" > "$B/cases_all.txt"
NREG=$(grep -c '^    &pp_info_' "$D/registry.c")
echo "== oracle: $NREG musyx ports x every available real context ($JOBS shards) =="
# shard by function (heaviest functions spread round-robin in cases.txt order)
grep -v '^#' "$B/cases_all.txt" | awk '{print $2}' | awk '!s[$0]++' > "$B/fns.txt"
rm -f "$B"/shard*.log "$B"/shard*.tsv "$B"/shard*.rc
i=0
while [ $i -lt "$JOBS" ]; do
  F=$(awk -v n="$JOBS" -v k=$i 'NR % n == k' "$B/fns.txt" | paste -sd, -)
  if [ -n "$F" ]; then
    ( ROOT="$ROOT" M64CTL="$M64CTL" W2CAP="$W2CAP" "$B/oracle" "$B/cases_all.txt" -k "$D/known_failures.txt" -a "$D/ipa_maps.txt" \
        -f "$F" -r "$B/shard$i.tsv" ${PP_ORACLE_ARGS:-} >"$B/shard$i.log" 2>&1; echo $? > "$B/shard$i.rc" ) &
  fi
  i=$((i + 1))
done
wait
head -1 "$B/shard0.tsv" > "$B/report.tsv"
for t in "$B"/shard*.tsv; do tail -n +2 "$t"; done | sort >> "$B/report.tsv"
cat "$B"/shard*.log | grep -E '^(FAIL|KFAIL|XPASS) ' | grep -v 'oracle:' | sort
# per function: bytes of RDRAM the ROM reference changed, summed over its valid differentials
# (0 = only return values / early-outs exercised; status.py shows it next to the verdict)
cat "$B"/shard*.log | grep '^CASE' | sed -E 's/^CASE ([A-Za-z0-9_]+)[(<].* changed ([0-9]+) bytes.*/\1 \2/' \
  | awk '{s[$1] += $2} END {for (k in s) print k, s[k]}' | sort > "$B/changed.txt"
rc=0
for r in "$B"/shard*.rc; do [ "$(cat "$r")" = 0 ] || rc=1; done
awk -F'\t' -v nreg="$NREG" 'NR > 1 { v[$4]++; dp += $5; dt += $6; inv += $12 }
  END { printf "functions: %d ported | %d PASS | %d FAIL | %d KFAIL (known) | %d XPASS | %d UNTESTED (%d with no case line)\n",
        nreg, v["PASS"] + v["XPASS"], v["FAIL"], v["KFAIL"], v["XPASS"], nreg - v["PASS"] - v["XPASS"] - v["FAIL"] - v["KFAIL"], nreg - (NR - 1);
        printf "differentials: %d pass, %d fail, %d invalid (REF faulted)\n", dp, dt - dp, inv }' "$B/report.tsv"
grep -h 'case lines skipped' "$B"/shard*.log | awk '{s += $(NF-5)} END {if (s) print s " case lines skipped (dump missing)"}'
#  evidence gate: the same ports + cases through the shared driver
# game/runtime/test/oracle.c (caller frame from the ROM disassembly, caller
# stack compared, VACUOUS = all-pass but the ROM wrote 0 compared bytes: not a pass)
echo "== evidence (shared oracle, ; VACUOUS is not counted as validated) =="
# + cases_designed.txt (tools/port2/musyx/designed.py): patch= perturbations of real dumps for
# the MusyX engine paths no capture reaches (SoundMacro VM + command handlers, sample-cache
# list); only the shared driver implements patch=. + cases_boot.txt / cases_boot_designed.txt:
# the start-up path and the sound-command thread sound_cmd_thread (inject=, references/audio-musyx.md)
# + test/cases_designed_audio12.txt: designed boundary / poison variants of real
#   dumps and entry captures for the surviving mutants and VACUOUS functions
#   + test/cases_designed_audio12_cc.txt (tools/port2/musyx/designed_audio12.py): controller states
# + test/cases_designed_audio13.txt / cases_designed_audio13_v1.txt (references/audio-musyx.md, batch 13 lane D): designed states
#   for the VACUOUS / V1 / V2 audio functions (emitters, streams, sequencer tracks, conversion arms ...)
# + test/cases_designed_audio15_*.txt (references/audio-musyx.md, batch 15 lane A): designed states for the remaining audio functions
# + test/cases_designed_audio16*.txt (references/audio-musyx.md, batch 16 lane A): ret=t1, logcall=, mmiolog=, recvpatch= states
M64CTL="$M64CTL" W2CAP="$W2CAP" sh "$ROOT/tools/port/w2_evidence.sh" musyx "$D" "$B" -- "$D/cases.txt" "$D/cases_entry.txt" "$D/cases_designed.txt" "$D/cases_boot.txt" "$D/cases_boot_designed.txt" "$D/test/cases_designed_audio12.txt" "$D/test/cases_designed_audio12_cc.txt" "$D/test/cases_designed_audio13.txt" "$D/test/cases_designed_audio13_v1.txt" "$D"/test/cases_designed_audio15_*.txt "$D"/test/cases_designed_audio16*.txt -- -a "$D/ipa_maps.txt" || rc=1
# high-level mixer: fixture checks + the mixer mutants (release decay constant,
# multi-wrap loop modulo, sinc vs cubic at 48 kHz) that its test must kill; archived fixtures
echo "== audio mixer (game/audio/test.sh: fixtures + 6 mixer mutants) =="
if GC_BUILD_DIR="$GCB" sh "$ROOT/game/audio/test.sh" > "$B/audio_test.log" 2>&1; then
  grep -E "^test_mixer:|^mixer mutants:" "$B/audio_test.log"
else
  tail -20 "$B/audio_test.log"; echo "FAIL wave2-musyx: game/audio/test.sh ($B/audio_test.log)"; rc=1
fi
if [ $rc -ne 0 ]; then echo "FAIL wave2-musyx oracle: unexpected FAIL (not in known_failures.txt)"; exit 1; fi
P=$(awk -F'\t' 'NR > 1 && ($4 == "PASS" || $4 == "XPASS")' "$B/report.tsv" | wc -l | tr -d ' ')
K=$(awk -F'\t' 'NR > 1 && $4 == "KFAIL"' "$B/report.tsv" | wc -l | tr -d ' ')
echo "PASS wave2-musyx oracle: $P/$NREG functions pass, $K known failures, $((NREG - P - K)) untested"
echo "per-function report: $B/report.tsv"
exit 0
