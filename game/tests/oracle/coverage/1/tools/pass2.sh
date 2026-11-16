#!/bin/sh
# coverage/1/tools/pass2.sh — second coverage pass for the "unknown" group (after pipeline.sh):
#   1. emulator sessions with entry breakpoints (tools/emu/sessions.sh: cov1cap = debugger-enabled
#      mupen64plus, one instance, /tmp/m64-cov1/dbg) -> RDRAM + registers at REAL entries;
#   2. gen_entry.py -> stock-oracle `direct` lines with the game's own args;
#   3. full executed-line mutation pass (every operator site, not a sample) over suite + cov1;
#   4. killselect.py over the passing entry lines (keep lines that kill survivors) and
#      sel_entry.py (coverage-adding + evidence-upgrade + kill-selected) -> cases_entry.txt
#      + fixtures/entry_*.bin.gz;
#   5. coverage + mutation again for the functions with entry lines; bounded-loop mutation
#      (mutate_loop.py, cases_loop.txt); gen_report2.py -> functions.tsv.
# SKIP_EMU=1 reuses the captures already in /tmp/m64-cov1/dbg/cap.
GC_TREE=$(cd "$(dirname "$0")/../../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -eu
D=$(cd "$(dirname "$0")" && pwd); C1=$(cd "$D/.." && pwd); P=$(cd "$C1/../.." && pwd)
export GC_BUILD_DIR=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/gcb-cov1}; G=$GC_BUILD_DIR; C=$G/cov1
"$D/build.sh"
if [ "${SKIP_EMU:-0}" != 1 ]; then "$D/emu/build_dbg.sh"; "$D/emu/sessions.sh"; fi
python3 "$D/gen_entry.py" "$G/entryA.txt" /tmp/m64-cov1/dbg/cap/*.cov1_A
"$C1/run.sh" >/dev/null || true                       # refresh $C/cases.expanded.txt
python3 "$D/covreport.py" "$G/cov_v2.json" "$P/test/cases.txt" "$C/cases.expanded.txt"
python3 "$D/mutate_exec.py" "$G/cov_v2.json" "$G/mut_full.json" "$P/test/cases.txt" "$C/cases.expanded.txt" --per 100000
python3 "$D/sel_entry.py" "$G/entryA.txt" "$C1/cases_entry.txt"        # also leaves the passing lines
OK=$(ls -td "$C"/selentry* | head -1)/ok.txt
python3 "$D/killselect.py" "$G/mut_full.json" "$OK" "$G/kill_entry.txt"
python3 "$D/sel_entry.py" "$G/entryA.txt" "$C1/cases_entry.txt" "$G/kill_entry.txt"
"$C1/run.sh"
python3 "$D/covreport.py" "$G/cov_v3.json" "$P/test/cases.txt" "$C/cases.expanded.txt"
ONLY=$(grep '^direct' "$C1/cases_entry.txt" | awk '{print $2}' | sort -u | tr '\n' ',' | sed 's/,$//')
python3 "$D/mutate_exec.py" "$G/cov_v3.json" "$G/mut_v3part.json" "$P/test/cases.txt" "$C/cases.expanded.txt" --per 100000 --only "$ONLY"
python3 - "$G/mut_full.json" "$G/mut_v3part.json" "$G/mut_v3.json" <<'PY'
import json, sys
a = json.load(open(sys.argv[1])); a.update(json.load(open(sys.argv[2]))); json.dump(a, open(sys.argv[3], 'w'), indent=1)
PY
python3 "$D/mutate_loop.py" "$G/mut_loop.json"
python3 - "$G/mut_loop.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
d['task_complete_signal'].update(lines=7, lines_exec=7, br=2, br_cov=2)   # llvm-cov, COV=1 tools/loopdiff.sh
json.dump(d, open(sys.argv[1], 'w'), indent=1)
PY
ROOT=$(cd "$P/../../.." && pwd) "$G/ported/oracle" "$C1/cases_entry.txt" -a "$P/test/ipa_maps.txt" -q -r "$G/entry_rep.tsv" >/dev/null
grep -hE 'hits [1-9]' /tmp/m64-cov1/dbg/cap/*.cov1_D*/session.log 2>/dev/null | awk '{print $2}' | sort -u > "$G/deadhits.txt" || true
python3 "$D/gen_report2.py" "$C1/functions_pass1.tsv" "$G/cov_v3.json" "$G/mut_v3.json" "$G/mut_loop.json" \
  "$G/entry_rep.tsv" "$G/deadhits.txt" "$C1/functions.tsv"
