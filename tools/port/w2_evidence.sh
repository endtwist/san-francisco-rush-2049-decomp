#!/bin/sh
# tools/port/w2_evidence.sh — evidence oracle for one wave-2 batch (docs/059).
#
#   w2_evidence.sh BATCH BATCH_DIR BUILD_DIR -- CASEFILE... -- ORACLE_OPTS...
#
# Called by game/tests/oracle_<batch>/test.sh AFTER the batch's own oracle build
# (BUILD_DIR holds its objects). Relinks the batch's validation objects with the
# shared driver game/runtime/oracle.c in place of the batch's copy of it
# (same ports, registry, mipsi, ROM fallback), and runs the batch's case files
# through it, sharded by function. The shared driver adds what the batch copies
# lack: per-function caller-frame replication from the ROM disassembly, caller
# stack comparison, and the evidence rule — VALIDATED only if the ROM wrote >0
# compared bytes in some differential (or returns a varying value with no
# non-stack stores); an all-pass function without that is VACUOUS, never a pass.
# Report: BUILD_DIR/evidence/report.tsv (read by tools/port/report.py).
# FAILs the batch's known_failures.txt does not list may be listed (with the
# evidence) in tools/port/data/w2_known/<batch>.txt — a gate-owned overlay for
# failures only this stronger oracle sees. Exit 1 on any other FAIL.
set -u
BATCH=$1; D=$2; B=$3; shift 3
[ "${1:-}" = "--" ] && shift
CASES=""
while [ $# -gt 0 ] && [ "$1" != "--" ]; do CASES="$CASES $1"; shift; done
[ "${1:-}" = "--" ] && shift
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
. "$ROOT/tools/refactor/tree.sh"   # GC_TREE -> GC (default game; a scratch copy: tools/refactor/tree.sh)
PRT="$GC_RT"   # ported/rt | runtime (tree.sh; docs/133)
E="$B/evidence"
mkdir -p "$E"
NCPU=$( (sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4) | head -1); M=${GC_MAX_JOBS:-4}; [ "$NCPU" -gt "$M" ] && NCPU=$M   # min(ncpu, GC_MAX_JOBS=4), docs/070 batch 12
JOBS=${W2_EV_JOBS:-$NCPU}

LINK=$(make -n -B -C "$D" BUILD="$B" oracle 2>/dev/null | grep -E -- "-o +$B/oracle([ \"]|\$)" | tail -1)
[ -n "$LINK" ] || { echo "FAIL wave2/$BATCH evidence: cannot find the batch's oracle link line"; exit 1; }
OBJS=$(echo "$LINK" | tr ' "' '\n\n' | grep -E '\.o$' | grep -vE '/(w2_oracle|oracle_w2|oracle)\.o$')
for o in $OBJS; do [ -f "$o" ] || { echo "FAIL wave2/$BATCH evidence: missing object $o (batch build incomplete)"; exit 1; }; done
CF="-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$PRT -I$GC/core -I$GC"
cc $CF -c "$PRT/oracle.c" -o "$E/oracle.o" || { echo "FAIL wave2/$BATCH evidence: oracle.c compile"; exit 1; }
cc -o "$E/oracle" $OBJS "$E/oracle.o" -lz -lm || { echo "FAIL wave2/$BATCH evidence: link"; exit 1; }

# + the gate's evidence-directed contexts for this batch (tools/port/evidence_ctx.py --batch,
#   docs/059 sec. 13): gating here, in the shared-driver step, not in the batch's own oracle
EVC="$D/test/cases_gate_evidence.txt"
[ -f "$EVC" ] && CASES="$CASES $EVC"
# + real captures on the new states (tools/port/newcaps.py --batch, docs/059 sec. 14): gating
NCC="$D/test/cases_gate_newcaps.txt"
[ -f "$NCC" ] && CASES="$CASES $NCC"
# + real function-entry captures from the scripted sessions (tools/harvest, docs/080):
#   one file per harvest shard, gating
for HC in "$D"/test/cases_gate_harvest_*.txt; do [ -f "$HC" ] && CASES="$CASES $HC"; done
cat $CASES > "$E/cases_all.txt"
# manifest for the wave-2 mutation pass (tools/port/mutgate_w2.py): link objects,
# oracle options, batch dir, the dump locations
printf '%s\n' $OBJS > "$E/objs.txt"
printf '%s\n' "$@" > "$E/opts.txt"
printf '%s\n' "$D" > "$E/batch_dir.txt"
printf 'M64CTL=%s\nW2CAP=%s\n' "${M64CTL:-}" "${W2CAP:-}" > "$E/env.txt"
KN="$E/known.txt"
cat "$D/known_failures.txt" > "$KN" 2>/dev/null
[ -f "$HERE/data/w2_known/$BATCH.txt" ] && cat "$HERE/data/w2_known/$BATCH.txt" >> "$KN"
grep -v '^#' "$E/cases_all.txt" | awk 'NF {print $2}' | awk '!s[$0]++' > "$E/fns.txt"
rm -f "$E"/shard*.log "$E"/shard*.tsv "$E"/shard*.rc "$E"/shard*.cov
i=0
while [ $i -lt "$JOBS" ]; do
  F=$(awk -v n="$JOBS" -v k=$i 'NR % n == k' "$E/fns.txt" | paste -sd, -)
  if [ -n "$F" ]; then
    ( ROOT="$ROOT" "$E/oracle" "$E/cases_all.txt" -k "$KN" -z "$HERE/data/fninfo.tsv" -f "$F" -r "$E/shard$i.tsv" -C "$E/shard$i.cov" -q "$@" \
        >"$E/shard$i.log" 2>&1; echo $? >"$E/shard$i.rc" ) &
  fi
  i=$((i + 1))
done
wait
head -1 "$E/shard0.tsv" > "$E/report.tsv"
for t in "$E"/shard*.tsv; do tail -n +2 "$t"; done | sort -t"$(printf '\t')" -k2,2 >> "$E/report.tsv"
cat "$E"/shard*.log > "$E/oracle.log"
# per-branch never-covered outcomes (oracle -C), read by tools/port/report.py for the HWONLY rule (docs/056, batch 12)
cat "$E"/shard*.cov > "$E/branches_unexecuted.txt" 2>/dev/null
rc=0
for r in "$E"/shard*.rc; do [ "$(cat "$r")" = 0 ] || rc=1; done
grep -E '^(FAIL|XPASS) ' "$E/oracle.log" | grep -v ' oracle' | sed "s/^/  evidence: /"
NREG=$(grep -c . "$E/fns.txt")
awk -F'\t' -v b="$BATCH" 'NR > 1 { v[$4]++; dp += $5; dt += $6; sk += $26 }
  END { printf "evidence wave2/%s: %d PASS VALIDATED | %d VACUOUS (not counted) | %d FAIL | %d KFAIL | %d UNTESTED | differentials %d/%d pass, %d case lines skipped\n",
        b, v["PASS"] + v["XPASS"], v["VACUOUS"], v["FAIL"], v["KFAIL"], v["UNTESTED"], dp, dt, sk }' "$E/report.tsv"
echo "evidence report: $E/report.tsv"
[ $rc = 0 ] || echo "FAIL wave2/$BATCH evidence: unexpected FAIL (stronger oracle; see $E/oracle.log)"
exit $rc
