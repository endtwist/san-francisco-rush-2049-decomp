#!/bin/sh
# gamecore/ported/test/w2ovr.sh — validation of the wave-2 integration overrides
# (gamecore/ported/overrides/wave2/<batch>/<name>.c, docs/073 sec. 4).
#
# tools/port/merge.py compiles such a file INSTEAD of the batch's own port of the
# same name in the production registry. This script validates it with the shared
# ROM-vs-C driver (gamecore/ported/rt/oracle.c, as tools/port/w2_evidence.sh):
#   1. builds the batch's validation objects (make -C gamecore/wave2/<batch> oracle);
#   2. relinks them with the override object in place of the batch's object
#      ("ovr") and, for comparison, unchanged ("orig"), each with the shared driver;
#   3. runs the batch's real capture lines for <name> plus the designed lines of
#      test/cases_w2ovr.txt (perturbations of exactly what the override fixes);
#   4. PASS iff "ovr" agrees with the ROM on every differential (verdict PASS,
#      evidence VALIDATED) AND "orig" disagrees on at least one designed line
#      (the designed lines discriminate: they would have caught the defect).
# Called by gamecore/ported/test.sh. GC_BUILD_DIR as everywhere.
GC_TREE=$(cd "$(dirname "$0")/../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -u
D=$(cd "$(dirname "$0")/.." && pwd)          # game/tests/oracle
ROOT=$(cd "$D/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
B="$GCB/ported/w2ovr"
mkdir -p "$B"
PRT="$GC_TREE/runtime"
M64CTL=${M64CTL:-$( [ -d "$ROOT/dumps/m64ctl" ] && echo "$ROOT/dumps/m64ctl" || echo /tmp/m64ctl)}
export ROOT M64CTL
CF="-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$PRT -I$ROOT/game/core -I$ROOT/game"
NCPU=$( (sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4) | head -1); M=${GC_MAX_JOBS:-4}; [ "$NCPU" -gt "$M" ] && NCPU=$M   # min(ncpu, GC_MAX_JOBS=4), docs/070 batch 12
rc=0; n=0
cc $CF -c "$PRT/oracle.c" -o "$B/oracle.o" || { echo "FAIL w2ovr: oracle.c compile"; exit 1; }
for o in "$D"/overrides/wave2/*/*.c; do
  [ -f "$o" ] || continue
  batch=$(basename "$(dirname "$o")"); name=$(basename "$o" .c); n=$((n + 1))
  BD="$ROOT/game/tests/oracle_$batch"; BB="$B/$batch"
  mkdir -p "$BB"
  if ! make -s -C "$BD" -j"$NCPU" BUILD="$BB" oracle >"$BB/build.log" 2>&1; then
    tail -20 "$BB/build.log"; echo "FAIL w2ovr $batch/$name: batch build"; rc=1; continue
  fi
  LINK=$(make -n -B -C "$BD" BUILD="$BB" oracle 2>/dev/null | grep -E -- "-o +$BB/oracle([ \"]|\$)" | tail -1)
  OBJS=$(echo "$LINK" | tr ' "' '\n\n' | grep -E '\.o$' | grep -vE '/(w2_oracle|oracle_w2|oracle)\.o$')
  OWN=$(echo "$OBJS" | grep -E "/$name\.o\$" | head -1)
  [ -n "$OWN" ] || { echo "FAIL w2ovr $batch/$name: the batch builds no $name.o"; rc=1; continue; }
  cc $CF -c "$o" -o "$BB/ovr_$name.o" || { echo "FAIL w2ovr $batch/$name: override compile"; rc=1; continue; }
  OVR_OBJS=$(echo "$OBJS" | sed "s#^$OWN\$#$BB/ovr_$name.o#")
  cc -o "$BB/oracle_ovr" $OVR_OBJS "$B/oracle.o" -lz -lm || { echo "FAIL w2ovr $batch/$name: link (ovr)"; rc=1; continue; }
  cc -o "$BB/oracle_orig" $OBJS "$B/oracle.o" -lz -lm || { echo "FAIL w2ovr $batch/$name: link (orig)"; rc=1; continue; }
  grep -E "^(capture|entry|direct|loop) $name " "$BD/test/cases.txt" > "$BB/cases_real.txt"
  grep -E "^(capture|entry|direct|loop) $name " "$D/test/cases_w2ovr.txt" > "$BB/cases_designed.txt"
  cat "$BB/cases_real.txt" "$BB/cases_designed.txt" > "$BB/cases_all.txt"
  OPTS="-z $ROOT/tools/port/data/fninfo.tsv"
  [ -f "$BD/test/ipa_maps.txt" ] && OPTS="$OPTS -a $BD/test/ipa_maps.txt"
  [ -f "$BD/test/os_stubs.txt" ] && OPTS="$OPTS -s $BD/test/os_stubs.txt"
  "$BB/oracle_ovr" "$BB/cases_all.txt" $OPTS -f "$name" -r "$BB/report_ovr.tsv" -v >"$BB/ovr.log" 2>&1
  "$BB/oracle_orig" "$BB/cases_designed.txt" $OPTS -f "$name" -r "$BB/report_orig.tsv" -v >"$BB/orig.log" 2>&1
  V=$(awk -F'\t' -v n="$name" 'NR > 1 && $1 == n {print $4 " " $5 "/" $6 " " $15}' "$BB/report_ovr.tsv")
  OF=$(grep -c '^  FAIL ' "$BB/orig.log")
  ND=$(grep -c . "$BB/cases_designed.txt"); NR=$(grep -c . "$BB/cases_real.txt")
  echo "w2ovr $batch/$name: override vs ROM: $V (verdict diffs-pass/total evidence; $NR real + $ND designed lines) | batch port on the designed lines: $OF differentials FAIL"
  case "$V" in PASS*VALIDATED*) ;; *) echo "FAIL w2ovr $batch/$name: override disagrees with the ROM or has no evidence ($BB/ovr.log)"; rc=1;; esac
  [ "$OF" -gt 0 ] || { echo "FAIL w2ovr $batch/$name: the designed lines do not discriminate the batch port ($BB/orig.log)"; rc=1; }
done
[ $n -gt 0 ] || echo "w2ovr: no wave-2 integration overrides"
[ $rc = 0 ] && echo "PASS w2ovr: $n wave-2 integration override(s) validated against the ROM"
exit $rc
