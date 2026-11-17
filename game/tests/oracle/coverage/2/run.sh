#!/bin/sh
# game/tests/oracle/coverage/2/run.sh — coverage group 2 oracle run (audio,
# game_loop, race, render, modes, ai, memory_res, math, multiplayer, boot_sched).
#
#  1. STOCK gamecore/ported oracle (ROM in mipsi vs generated C, 8 MB RDRAM +
#     return) on the stock-format case files:
#       cases_capture.txt  real call contexts (tools/discover2.py) on repo fixtures,
#                          coverage/2/fixtures (emulator captures), perturbed variants
#                          (variants.txt), and /tmp/m64ctl when present;
#       cases_direct.txt   direct calls on real states with real/probed arguments.
#  2. "oracle2" = the stock oracle (tools/oracle2/build.sh installs it; every
#     former oracle2 case op patch=/pre=/regs=/stopat=/inject=/ignore=/args= and -K
#     is in rt/oracle.c since docs/059) on ALL case files: the two above plus
#       cases_struct.txt     direct calls on real structures found in captures;
#       cases_pert.txt       perturbed real states (tools/pert.py, generated);
#       cases_pert_hand.txt  hand-written perturbations / thread-loop bounds.
#  3. cases_pert_findings.txt (C port disagrees with ROM on a perturbed state):
#     informational here; it GATES in game/tests/oracle/test.sh (xfail=TAG lines
#     listed as NAME@TAG in game/tests/oracle/known_failures.txt, docs/059 sec. 8).
# Exit 1 on any FAIL not in known_failures2.txt (steps 1 and 2).
#   env: GC_BUILD_DIR (default $TMPDIR/game-build), COV=1 also line coverage
#        (instrumented build in GC_COV_BUILD_DIR, see README.md)
GC_TREE=$(cd "$(dirname "$0")/../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -u
D=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$D/../../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/game-build}
export GC_BUILD_DIR=$GCB
B="$GCB/ported"
rc=0
make -s -C "$ROOT/game/runtime" BUILD="$B" -j8 oracle >/dev/null || { echo "FAIL coverage/2: oracle build"; exit 1; }
"$D/tools/oracle2/build.sh" "$B" >/dev/null || { echo "FAIL coverage/2: oracle2 build"; exit 1; }
python3 "$D/tools/variants.py" || exit 1

gate() {   # report.tsv label
  bad=$(awk -F'\t' 'NR>1 && $4=="FAIL" {print $1}' "$1" | while read n; do grep -q "^$n " "$D/known_failures2.txt" || echo "$n"; done)
  printf '%s: ' "$2"; awk -F'\t' 'NR>1 {c[$4]++} END {for (k in c) printf "%s %d  ", k, c[k]; print ""}' "$1"
  if [ -n "$bad" ]; then echo "FAIL coverage/2 ($2): unexpected FAIL: $bad"; rc=1; fi
}
echo "== stock oracle: cases_capture + cases_direct =="
python3 "$D/tools/run_oracle2.py" "$D/cases_capture.txt" "$D/cases_direct.txt" || exit 1
gate "$B/cov2/report_plain.tsv" stock
echo "== oracle2 -K: all case files =="
ALL="$D/cases_capture.txt $D/cases_direct.txt $D/cases_struct.txt $D/cases_pert.txt $D/cases_pert_hand.txt"
python3 "$D/tools/run_oracle2.py" --o2 $ALL || exit 1
gate "$B/cov2/report_plain_o2.tsv" oracle2
if [ -s "$D/cases_pert_findings.txt" ]; then
  echo "== findings (informational): perturbed states where C != ROM =="
  ROOT="$ROOT" "$B/cov2/oracle2/oracle2" "$D/cases_pert_findings.txt" -a "$ROOT/game/tests/oracle/test/ipa_maps.txt" \
    -k "$ROOT/game/tests/oracle/known_failures.txt" -q -K \
    | grep -E '^(FAIL|PASS) ' | sed 's/^/  /'
fi
if [ "${COV:-0}" = 1 ]; then
  "$D/tools/oracle2/build.sh" "${GC_COV_BUILD_DIR:-${TMPDIR:-/tmp}/game-build-cov}/ported" \
    -fprofile-instr-generate -fcoverage-mapping >/dev/null || exit 1
  python3 "$D/tools/run_oracle2.py" --cov --o2 $ALL && python3 "$D/tools/linecov.py" --o2 --groups
fi
[ $rc = 0 ] && echo "PASS coverage/2 oracle (reports: $B/cov2/report_plain.tsv, report_plain_o2.tsv)"
exit $rc
