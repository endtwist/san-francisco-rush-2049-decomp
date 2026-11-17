#!/bin/sh
# game/tests/oracle/coverage/3/run.sh — run coverage/3's oracle cases (real
# captures, direct cases on real dumps, perturbed real states) for its 293
# functions (physics frontend objects camera track input inflate effects hud
# battle). Round 2 adds cases_pregs.txt (parent-register-seeded real paths, IPA
# maps) and cases_synth.txt (perturbed/synthetic states), both need tools/oracle3.
# Builds into $COV3_BUILD (default /tmp/m64-cov3/build/ported); never
# writes the tree. Exit nonzero on any FAIL not in known_failures.txt.
#   run.sh            oracle verdicts (tools/oracle3: standard oracle + poke=/ipa=)
#   run.sh --cov      + executed-line report (tools/cov.py -> $COV3_BUILD/cov.json)
#   run.sh --findings run cases_findings.txt (expected to FAIL until the ports are fixed)
GC_TREE=$(cd "$(dirname "$0")/../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -u
C3=$(cd "$(dirname "$0")" && pwd)
P=$(cd "$C3/../.." && pwd)
ROOT=$(cd "$P/../../.." && pwd)
B=${COV3_BUILD:-/tmp/m64-cov3/build/ported}
export COV3_BUILD="$B" ROOT M64CTL="${M64CTL:-/tmp/m64ctl}"
mkdir -p "$B"
sh "$C3/tools/build.sh" >/dev/null || { echo "FAIL coverage/3: build"; exit 1; }
[ -d "$M64CTL" ] || echo "SKIP: $M64CTL missing — cases on its dumps are skipped"
NAMES=$(paste -sd, "$C3/functions.txt")
if [ "${1:-}" = "--findings" ]; then
  "$B/oracle3" "$C3/cases_findings.txt" -a "$P/test/ipa_maps.txt" -A "$C3/capture_maps.txt" -q -S -f "$NAMES" | sed -n '/^FAIL /p;/^functions: /,$p'
  exit 0
fi
if [ "${1:-}" = "--cov" ]; then
  python3 "$C3/tools/cov.py" "$B/cov.json" "$P/test/cases.txt" "$C3/cases_real.txt" "$C3/cases_direct.txt" "$C3/cases_oracle3.txt" "$C3/cases_pregs.txt" "$C3/cases_synth.txt"
  exit $?
fi
cat "$P/test/cases.txt" "$C3/cases_real.txt" "$C3/cases_direct.txt" "$C3/cases_oracle3.txt" "$C3/cases_pregs.txt" "$C3/cases_synth.txt" > "$B/cov3_cases.txt"
"$B/oracle3" "$B/cov3_cases.txt" -k "$P/known_failures.txt" -a "$P/test/ipa_maps.txt" -A "$C3/capture_maps.txt" -r "$B/cov3_report.tsv" -q -S -f "$NAMES" > "$B/cov3_oracle.log" 2>&1
rc=$?
grep -E '^(FAIL|KFAIL|XPASS) ' "$B/cov3_oracle.log"
sed -n '/^functions: /,$p' "$B/cov3_oracle.log"
echo "report: $B/cov3_report.tsv  log: $B/cov3_oracle.log"
exit $rc
