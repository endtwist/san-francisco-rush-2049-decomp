#!/bin/sh
# coverage/1/tools/pipeline.sh — regenerate coverage/1/cases.txt for GROUP (default unknown).
#   1. build.sh (stock oracle + instrumented covtool/oracle_cov, outside the tree)
#   2. materialize perturbed dumps (patches/*.txt)
#   3. survey (rt/survey.c, every game function as a zero-arg root, clean or not)
#      over the durable dumps: repo fixtures, harness/m64ctl, coverage/1/fixtures,
#      perturbed dumps, + any paths listed in $COV1_EXTRA_DUMPS (one per line; e.g. the
#      other agents' /tmp/m64-*/ dumps used for the checked-in selection)
#   4. capture candidates -> covselect (keep lines adding C counters) = real contexts
#   5. argharvest + gen_direct -> covselect against suite+real = synthetic direct cases
#   6. fixturize.py -> cases.txt (+ fixtures/ copies of external dumps)
# The checked-in cases.txt came from this pipeline with COV1_EXTRA_DUMPS = the 256
# /tmp/m64-* dumps present on 2026-11-08 (fixtures/SOURCES.txt lists the ones kept).
GC_TREE=$(cd "$(dirname "$0")/../../../../.." && pwd); export GC_TREE   # this tree, for the repo tools it runs (docs/129)
set -eu
D=$(cd "$(dirname "$0")" && pwd); C1=$(cd "$D/.." && pwd); P=$(cd "$C1/../.." && pwd); ROOT=$(cd "$P/../../.." && pwd)
export GC_BUILD_DIR=${GC_BUILD_DIR:-${TMPDIR:-/tmp}/gcb-cov1}; G=$GC_BUILD_DIR; C=$G/cov1
JOBS=$(sysctl -n hw.ncpu 2>/dev/null || echo 8)
"$D/build.sh"
python3 "$D/materialize.py" "$C/patched" >/dev/null
L=$C/dumps.txt
{ ls "$ROOT"/game/*/fixtures/*.bin.gz; ls "$ROOT"/harness/m64ctl/*.bin; ls "$C1"/fixtures/*.bin.gz; ls "$C"/patched/*.bin
  [ -n "${COV1_EXTRA_DUMPS:-}" ] && cat "$COV1_EXTRA_DUMPS"; } 2>/dev/null | sort -u > "$L"
make -s -C "$P" BUILD="$G/ported" survey
xargs python3 "$D/survey_all.py" "$C/survey" < "$L" > /dev/null
python3 "$D/gen_capture.py" "$C/survey" "$C/cand_real.txt" 48 8
python3 "$D/covselect.py" "$P/test/cases.txt" "$C/cand_real.txt" "$C/sel_real.txt" "$JOBS"
cc -O2 -I "$P/rt" -o "$C/argharvest" "$D/argharvest.c" "$P/rt/mipsi.c" -lz -lm
mkdir -p "$C/harvest"
grep -v '/patched/' "$L" | head -60 | while read -r p; do
  o="$C/harvest/$(echo "$p" | md5 -q 2>/dev/null || echo "$p" | md5sum | cut -c1-32).tsv"
  [ -f "$o" ] || "$C/argharvest" "$p" "$C/survey/addrs.txt" > "$o"; done
python3 - "$L" "$C/dumps_direct.txt" <<'PY'
import gzip, sys
ok = []
for p in open(sys.argv[1]).read().split():
    if '/patched/' in p: continue
    d = gzip.open(p).read() if p.endswith('.gz') else open(p, 'rb').read()
    if len(d) == 0x800000: ok.append(p)
open(sys.argv[2], 'w').write('\n'.join(ok) + '\n')
PY
cat "$P/test/cases.txt" "$C/sel_real.txt" > "$C/base_r.txt"
python3 "$D/gen_direct.py" "$C/harvest" "$C/dumps_direct.txt" "$C/cand_dir.txt" 24 10
python3 "$D/covselect.py" "$C/base_r.txt" "$C/cand_dir.txt" "$C/sel_dir.txt" "$JOBS"
python3 "$D/fixturize.py" "$C1/cases.txt" \
  "$C/sel_real.txt:real contexts (capture: survey root reaching the target on a real or perturbed-real dump)" \
  "$C/sel_dir.txt:synthetic arguments on real dumps (direct; only where no real context adds the coverage)"
echo "pipeline done: $C1/cases.txt (failing candidates: $C/sel_real.txt.fail $C/sel_dir.txt.fail)"
