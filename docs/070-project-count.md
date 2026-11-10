# 070 — project count (one table, default scripts)

Refreshed by the ported lane, batch 8 (docs/059 sec. 14). Every number comes from the default scripts
in one build dir, no hand edits:

```
export GC_BUILD_DIR=/tmp/ported-build6 M64CTL=$PWD/dumps/m64ctl
sh gamecore/ported/test.sh                       # wave 1
for b in musyx loop ui vehicle world; do sh gamecore/wave2/$b/test.sh; done
python3 tools/port/report.py --md docs-table.md   # V3 from tools/port/data/mutation/*.json (sha-stamped)
```

```
PROJECT: 1604 ported functions (wave 1 + wave 2) | 652 VALIDATED (V2+: >=80% ROM branch outcomes, >=2 dumps) | by level: V1 only 455, V2 231, V3 421 | 343 VACUOUS | 0 FAIL | 13 KFAIL | 141 UNTESTED
```

Start of this batch (same command, after the two hygiene steps of docs/059 sec. 14.1-15.2, which change no level): 1604 ported | **638** VALIDATED
(V2+) | V1 only 466, V2 225, V3 413 | 346 VACUOUS | 0 FAIL | 13 KFAIL | 141 UNTESTED. (docs/073's
1602 / 632 / 412 was the batch-6b tree; the audio lane's musyx batch has since grown to 466 ports.)
Delta: +14 V2+, +8 V3, -3 VACUOUS (docs/059 sec. 14: real captures on the new states, one port bug
fixed). The musyx row is the audio lane's tree as of this run (their test.sh, this build dir).

| part | ported | VALIDATED (V2+) | V1 only | V2 | V3 | VACUOUS | FAIL | KFAIL | UNTESTED |
|---|---|---|---|---|---|---|---|---|---|
| wave1 | 930 | 491 | 186 | 158 | 333 | 236 | 0 | 12 | 5 |
| wave2/musyx | 466 | 112 | 137 | 40 | 72 | 97 | 0 | 0 | 120 |
| wave2/loop | 63 | 28 | 30 | 21 | 7 | 0 | 0 | 1 | 4 |
| wave2/ui | 50 | 5 | 29 | 4 | 1 | 4 | 0 | 0 | 12 |
| wave2/vehicle | 49 | 7 | 39 | 3 | 4 | 3 | 0 | 0 | 0 |
| wave2/world | 46 | 9 | 34 | 5 | 4 | 3 | 0 | 0 | 0 |
| **total** | 1604 | 652 | 455 | 231 | 421 | 343 | 0 | 13 | 141 |

| subsystem | ported | VALIDATED (V2+) | V1 only | V2 | V3 | VACUOUS | FAIL | KFAIL | UNTESTED |
|---|---|---|---|---|---|---|---|---|---|
| unknown | 603 | 242 | 147 | 83 | 159 | 161 | 0 | 1 | 52 |
| audio | 387 | 123 | 99 | 47 | 76 | 86 | 0 | 5 | 74 |
| physics | 100 | 53 | 28 | 19 | 34 | 17 | 0 | 1 | 1 |
| frontend | 86 | 31 | 19 | 11 | 20 | 29 | 0 | 0 | 7 |
| game_loop | 60 | 28 | 20 | 15 | 13 | 11 | 0 | 1 | 0 |
| objects | 49 | 23 | 20 | 8 | 15 | 4 | 0 | 2 | 0 |
| race | 41 | 22 | 15 | 3 | 19 | 4 | 0 | 0 | 0 |
| modes | 40 | 14 | 15 | 8 | 6 | 6 | 0 | 0 | 5 |
| render | 40 | 22 | 16 | 10 | 12 | 2 | 0 | 0 | 0 |
| track | 36 | 20 | 10 | 6 | 14 | 6 | 0 | 0 | 0 |
| camera | 35 | 15 | 16 | 3 | 12 | 3 | 0 | 1 | 0 |
| ai | 30 | 15 | 10 | 4 | 11 | 5 | 0 | 0 | 0 |
| input | 29 | 15 | 11 | 6 | 9 | 2 | 0 | 0 | 1 |
| effects | 16 | 5 | 11 | 1 | 4 | 0 | 0 | 0 | 0 |
| memory_res | 15 | 6 | 3 | 4 | 2 | 4 | 0 | 2 | 0 |
| inflate | 11 | 5 | 6 | 0 | 5 | 0 | 0 | 0 | 0 |
| hud | 8 | 2 | 3 | 1 | 1 | 2 | 0 | 0 | 1 |
| math | 7 | 5 | 2 | 1 | 4 | 0 | 0 | 0 | 0 |
| multiplayer | 5 | 1 | 3 | 0 | 1 | 1 | 0 | 0 | 0 |
| battle | 4 | 3 | 1 | 1 | 2 | 0 | 0 | 0 | 0 |
| boot_sched | 2 | 2 | 0 | 0 | 2 | 0 | 0 | 0 | 0 |
| **total** | 1604 | 652 | 455 | 231 | 421 | 343 | 0 | 13 | 141 |

Mutation evidence: every part reads the repo archive `tools/port/data/mutation/<part>.json`
(wave1 677 entries, loop 57, musyx 234, ui 34, vehicle 46, world 43; 0 stale). A port whose
source changes loses its V3 until `tools/port/mutgate.py` / `mutgate_w2.py` measures it again
(the 14 renamed wave-1 ports of docs/059 sec. 14 were re-measured, not re-stamped).
