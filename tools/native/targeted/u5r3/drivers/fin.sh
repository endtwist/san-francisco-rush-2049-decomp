#!/bin/bash
# usage: fin.sh FN [SPEC|-]  -- full evidence for one unit: seeds (targeted spec), perturb 24 + full check listing failures, classify them into
# tools/native/targeted/r3_u5_skips.tsv, then the check with the skips and the mutation run (per 12), archived. Output: /tmp/native-r3-U5/fin_FN.txt
cd /Users/joshuagross/Source/rush-2149-rebuild/.claude/worktrees/wf_7aed5c1f-7f7-50
FN=$1
SPEC=${2:-tools/native/targeted/u5r3/$FN.py}
export DCB=/tmp/native-r3-U5/dcb_$FN
CASES=/tmp/native-r3-U5/cases
OUT=/tmp/native-r3-U5/fin_$FN.txt
: > $OUT
if [ "$SPEC" != "-" ] && [ -f "$SPEC" ]; then
  python3 tools/native/targeted/seed_cases.py --cases $CASES --ref-tree /tmp/native-r3-U5/ref/game --dc-tree game --fn $FN --spec $SPEC 2>&1 | tail -2 | cut -c1-300 >> $OUT
fi
EXTRA="$EXTRA_ARGS"
/tmp/native-r3-U5/dc.sh -v --cases $CASES --ref-tree /tmp/native-r3-U5/ref/game --perturb ${PERT:-12} $EXTRA $FN 2>&1 | grep "hash=\|^PASS\|^FAIL\|^NOTE\|^PERT\|^NOCASES\|harness error\|error:" > /tmp/native-r3-U5/cls_$FN.txt
grep "^PERT\|^PASS\|^FAIL\|^NOCASES\|error" /tmp/native-r3-U5/cls_$FN.txt | cut -c1-300 >> $OUT
if grep -q "hash=" /tmp/native-r3-U5/cls_$FN.txt; then
  python3 /tmp/native-r3-U5/mkskips.py $FN --write >> $OUT 2>&1
fi
SK=$(awk -F'\t' -v f=$FN '$1==f {print $3}' tools/native/targeted/r3_u5_skips.tsv | paste -sd, -)
SKARG=""
[ -n "$SK" ] && SKARG="--skip $SK"
/tmp/native-r3-U5/dc.sh --cases $CASES --ref-tree /tmp/native-r3-U5/ref/game $SKARG $EXTRA --mutate --per 12 --archive $FN 2>&1 | grep -v "^CASE.*PASS" | tail -14 | cut -c1-300 >> $OUT
echo FINISHED >> $OUT
