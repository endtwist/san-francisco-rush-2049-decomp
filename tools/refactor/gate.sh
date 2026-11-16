#!/bin/sh
# tools/refactor/gate.sh — the refactor gate a phase-1 / phase-2 lane runs before it merges (docs/121 sec. 4,
# docs/129 sec. 5). Run it from the lane's worktree, on the lane's branch, with the work committed or not.
#
#   tools/refactor/gate.sh [--phase 1|2] [--base-rev REV] [-j N] [--quick]
#
#   1. G-obj  tools/refactor/gobj.py --base-rev <merge-base of HEAD and main>: every C unit the lane's edits to
#             game/ can reach, compiled before and after with its production flags; the object code must be
#             identical. Phase 1 (syntax, names, constants): a difference FAILS the gate. Phase 2 (typed state):
#             object code may change, so G-obj is reported but not required.
#   2. G-ram  tools/refactor/gram.py: the runner built from gamecore/ (the frozen reference) and from game/ play
#             every modes, playthrough and pak session; the 8 MB RDRAM and the scratch region must hash the same
#             at every field. Required in both phases.
#             Across the phase-1 step-1 layout move (docs/133) G-obj pairs the units of the two layouts through
#             tools/refactor/layout_map.tsv by itself (the merge base is in the porting-era layout).
#   --quick   G-ram on the modes sessions only (a few minutes; for iterating, never for a merge)
# Env: GRAM_WORK (default $TMPDIR/gram-gate), GOBJ_ARGS / GRAM_ARGS (extra arguments).
# Exit 0 iff the required gates pass. The ROM oracles and the whole-game gates (game/run_all.sh, docs/121 sec. 4)
# are run in addition, as before every merge.
# Run time (docs/129 sec. 5; measured 2026-11-15 on the owner's Mac, -j 5, shared with other lanes): G-obj a few
# seconds for a handful of files, 46-62 s for every unit; G-ram 164 s (87 s building the two runners side by side,
# then 22 sessions / 140876 fields, the longest pair about 50 s). The whole gate: about 3.5 minutes.
set -u
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
PHASE=1; REV=""; J=5; QUICK=0
while [ $# -gt 0 ]; do
  case "$1" in
    --phase) PHASE=$2; shift 2;;
    --base-rev) REV=$2; shift 2;;
    -j) J=$2; shift 2;;
    --quick) QUICK=1; shift;;
    *) echo "usage: $0 [--phase 1|2] [--base-rev REV] [-j N] [--quick]" >&2; exit 2;;
  esac
done
cd "$ROOT" || exit 2
[ -n "$REV" ] || REV=$(git merge-base HEAD main 2>/dev/null) || { echo "gate: no merge base with main (use --base-rev)" >&2; exit 2; }
T0=$(date +%s)
if git cat-file -e "$REV:game" 2>/dev/null; then
  echo "== G-obj (game/ at $REV vs the working tree) =="
  python3 "$ROOT/tools/refactor/gobj.py" --base-rev "$REV" -j "$J" ${GOBJ_ARGS:-}
else   # the merge base predates game/ (phase 0 itself): against the reference
  echo "== G-obj (no game/ at $REV: gamecore/ vs game/, every unit) =="
  python3 "$ROOT/tools/refactor/gobj.py" --all -j "$J" ${GOBJ_ARGS:-}
fi
RO=$?
T1=$(date +%s)
echo "== G-ram (gamecore/ vs game/, every field) =="
SETS=modes,playthru,pak; [ $QUICK = 1 ] && SETS=modes
python3 "$ROOT/tools/refactor/gram.py" --sets "$SETS" -j "$J" --work "${GRAM_WORK:-${TMPDIR:-/tmp}/gram-gate}" ${GRAM_ARGS:-}
RR=$?
T2=$(date +%s)
vo=PASS; [ $RO -ne 0 ] && vo="FAIL (rc $RO)"
vr=PASS; [ $RR -ne 0 ] && vr="FAIL (rc $RR)"
echo "refactor gate (phase $PHASE): G-obj $vo in $((T1 - T0))s$([ "$PHASE" = 2 ] && echo ' (not required in phase 2)'), G-ram $vr in $((T2 - T1))s$([ $QUICK = 1 ] && echo ' (--quick: modes only, not a merge gate)')"
ok=1
[ $RR -ne 0 ] && ok=0
[ "$PHASE" = 1 ] && [ $RO -ne 0 ] && ok=0
[ $QUICK = 1 ] && [ $ok = 1 ] && { echo "PASS (quick) refactor gate"; exit 0; }
[ $ok = 1 ] && { echo "PASS refactor gate"; exit 0; }
echo "FAIL refactor gate"; exit 1
