Drivers of the round 3 U5 evidence runs. The paths are the ones of that run: /tmp/native-r3-U5/{cases,ref/game} and the worktree of the branch.

  fin.sh FN [SPEC|-]   seeds (the u5r3 spec of FN), perturbed check listing every failure, classification of the failures (mkskips.py appends the groups to
                       tools/native/targeted/r3_u5_skips.tsv), the check with the skips and the mutation run (--per 12), archive
  qc.sh FN             seeds and a recorded-only check
  dc.sh                the diffcheck command line with the native state modules
  mkskips.py FN        the classification rules: fault, oob, overlay, len15, bits, negmax, treeidx, window, uninit_heading (reasons in the script)
  gram_run.py          the G-ram native-head run: the merge base's game/ with this branch's game/native as head, the merge base as base
  mkrows.py, summ.py   the tables of plans/native-conversion.md and tools/native/converted.tsv from the fin_*.txt outputs
