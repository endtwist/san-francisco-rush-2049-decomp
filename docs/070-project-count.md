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

## 2026-11-11 — batch 11, tooling lane (docs/080 sec. 8)

Fresh build dirs, default scripts, no hand edits:

```
export M64CTL=$PWD/dumps/m64ctl
GC_BUILD_DIR=/tmp/tool-base sh gamecore/run_all.sh --only ported,wave2/musyx,wave2/loop,wave2/ui,wave2/vehicle,wave2/world   # before
GC_BUILD_DIR=/tmp/tool-g1 sh gamecore/run_all.sh                                       # after (the gate), then
(the gate run_all.sh above ran after every feed of this batch, so its ported + wave2 reports are final)
GC_BUILD_DIR=/tmp/tool-g1 python3 tools/port/report.py --md ... --tsv /tmp/tool-g1/evidence.tsv
```

```
before (/tmp/tool-base, start of batch 11 = the batch-10 headline):
PROJECT: 1604 ported | 802 VALIDATED (V2+) | V1 only 384, V2 301, V3 501 | 265 VACUOUS | 0 FAIL | 13 KFAIL | 140 UNTESTED
after (/tmp/tool-g1):
PROJECT: 1604 ported | 803 VALIDATED (V2+) | V1 only 383, V2 281, V3 522 | 265 VACUOUS | 0 FAIL | 13 KFAIL | 140 UNTESTED
```

| part | ported | VALIDATED (V2+) | V1 only | V2 | V3 | VACUOUS | FAIL | KFAIL | UNTESTED |
|---|---|---|---|---|---|---|---|---|---|
| wave1 | 930 | 571 | 141 | 193 | 378 | 201 | 0 | 12 | 5 |
| wave2/musyx | 466 | 162 | 124 | 54 | 108 | 60 | 0 | 0 | 120 |
| wave2/loop | 63 | 33 | 25 | 16 | 17 | 0 | 0 | 1 | 4 |
| wave2/ui | 50 | 10 | 25 | 6 | 4 | 4 | 0 | 0 | 11 |
| wave2/vehicle | 49 | 12 | 37 | 6 | 6 | 0 | 0 | 0 | 0 |
| wave2/world | 46 | 15 | 31 | 6 | 9 | 0 | 0 | 0 | 0 |
| **total** | 1604 | 803 | 383 | 281 | 522 | 265 | 0 | 13 | 140 |

Delta +1 V2+, +21 V3, VACUOUS unchanged. All 22 level changes, each with its mutation record:
- V2 -> V3, wave-2 hand overrides measured for the first time (`mutgate_w2.py` body fix): loop func_800979A0 6/7,
  entity_iterate 5/5, func_800EB028 7/8, func_8010A53C 8/8, func_8010B9C8 5/5; ui func_80101D84 7/7,
  mode_select_input 5/6; world particles_update 7/8, best_times_display 8/8, func_800E762C 8/8, func_8010221C 7/8,
  object_bytes23_sum 1/1; musyx func_80011D24 1/1, func_80015318 1/1, func_8001785C 7/8.
- V2 -> V3, wave 1 re-measured in a fresh build (the walls 0/0 archive entries were stale-build link errors):
  camera_reset 6/7, func_800D0AA0 8/8, steering_apply 4/5, func_800D1248 6/7, func_8008B424 5/6, audio_channel_alloc 5/6.
- V1 -> V2: func_800F56E0 (a 3P track-race capture, misc_race3p).

Gate (`cd gamecore && GC_BUILD_DIR=/tmp/tool-g1 sh run_all.sh`, 13:19): 21 pass, **1 fail**, 1 skip. The fail is
`race`: `first_frame_keys` reports 46 key-structure mismatches. Another lane's uncommitted work causes it:
`tools/gate/playable_keys_known.txt` lost its two `slots+0x10` lines, and `tools/playable/run.c` and
`gamecore/race/test.sh` are modified. This lane touches none of those files. The real `gamecore/ported/test.sh`
passes in that run, and report.py over it gives the same count as above. (An earlier run of this batch failed
`ported` at the registry conflict check: fe10 and raceframe registered 0x800C0AC0 / 0x800C04CC / 0x800C00E0 twice.
The other lanes have since resolved it.)
