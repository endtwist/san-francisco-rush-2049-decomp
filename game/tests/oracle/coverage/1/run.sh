#!/bin/sh
# game/tests/oracle/coverage/1/run.sh — the "unknown"-group coverage cases on the stock oracle.
#   1. builds gamecore/ported's validation oracle (same Makefile as test.sh);
#   2. materializes the perturbed dumps (coverage/1/patches/*.txt -> $C/patched/*.bin);
#   3. expands ${COV1_PATCHED} and runs the oracle over coverage/1/cases.txt + cases_entry.txt
#      (real function-entry captures, tools/emu/cov1cap) with the repo known_failures + ipa_maps;
#   4. runs the bounded differentials of cases_loop.txt (never-returning functions, tools/loopdiff.sh).
# Exit status nonzero on any unexpected oracle FAIL or any loop case not PASS.
# cases_failing.txt is NOT run (findings, see REPORT.md). Env: GC_BUILD_DIR (default
# $TMPDIR/gcb-cov1), PP_ORACLE_ARGS (e.g. -v).
GC_TREE=$(cd "$(dirname "$0")/../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -u
D=$(cd "$(dirname "$0")" && pwd); P=$(cd "$D/../.." && pwd); ROOT=$(cd "$P/../../.." && pwd)
GCB=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/gcb-cov1}; GCB=$(echo "$GCB" | sed 's#//*#/#g; s#/$##')
B=$GCB/ported; C=$GCB/cov1; mkdir -p "$C"
JOBS=$(sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4)
make -s -C "$P" -j"$JOBS" BUILD="$B" oracle >"$C/build_oracle.log" 2>&1 || { tail -20 "$C/build_oracle.log"; echo "FAIL cov1: oracle build"; exit 1; }
python3 "$D/tools/materialize.py" "$C/patched" >/dev/null || { echo "FAIL cov1: materialize"; exit 1; }
cat "$D/cases.txt" "$D/cases_entry.txt" | sed "s#\${COV1_PATCHED}#$C/patched#g" > "$C/cases.expanded.txt"
ROOT="$ROOT" "$B/oracle" "$C/cases.expanded.txt" -k "$P/known_failures.txt" -a "$P/test/ipa_maps.txt" \
  -r "$C/report.tsv" -q ${PP_ORACLE_ARGS:-} >"$C/oracle.log" 2>&1
rc=$?
grep -E '^(FAIL|KFAIL|XPASS) ' "$C/oracle.log"
sed -n '/^functions: /,$p' "$C/oracle.log"
echo "cov1 report: $C/report.tsv   log: $C/oracle.log"
GC_BUILD_DIR="$GCB" "$D/tools/loopdiff.sh" > "$C/loop.log" 2>&1; lr=$?
grep -vE '^PASS ' "$C/loop.log"; [ $lr = 0 ] || rc=1
exit $rc
