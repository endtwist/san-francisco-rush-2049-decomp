#!/bin/bash
# usage: qc.sh FN [SPEC]  -- seeds then a recorded-only check (no perturbation / mutation)
cd /Users/joshuagross/Source/rush-2149-rebuild/.claude/worktrees/wf_7aed5c1f-7f7-50
export DC_BUILD=${DCB:-/tmp/native-r3-U5/dcb2}
FN=$1; SPEC=${2:-tools/native/targeted/u5r3/$1.py}; shift; shift
python3 tools/native/targeted/seed_cases.py --cases /tmp/native-r3-U5/tcases --ref-tree /tmp/native-r3-U5/ref/game --dc-tree game --fn $FN --spec $SPEC 2>&1 | tail -3 | cut -c1-400
/tmp/native-r3-U5/dc.sh --cases /tmp/native-r3-U5/tcases --ref-tree /tmp/native-r3-U5/ref/game --recorded-only "$@" $FN 2>&1 | tail -12 | cut -c1-400
