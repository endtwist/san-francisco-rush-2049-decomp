# 100 — core13f: core V1 / VACUOUS / UNTESTED, batch 13 lane F

Lane F of batch 13. Scope: `tools/coverage/data/gaps.tsv` rows of class V1, VACUOUS or UNTESTED whose subsystem is
not audio / frontend / battle / modes / ui / hud / unlocks and whose evidence part is wave1, wave2/loop, wave2/ui,
wave2/vehicle or wave2/world (`dumps/b13f/mkshard.py` -> `tools/harvest/shards/core13f.tsv`: **178 functions**,
161 V1, 16 VACUOUS, 1 UNTESTED). No overlap with lane B (`dumps/b13b/lane92.tsv`); pure V2 functions are lane E's.

Build dirs: `/tmp/b13f-base` (the "before": `ported,wave2/{vehicle,world,loop,ui}` at the start of the lane),
`/tmp/b13f-r1` (after the designed and harvest lines; mutation runs), `/tmp/b13f-g` (final gate). Scripts, logs and
the candidate files of each round: `dumps/b13f/` (`try/*.txt` candidates, `try/*.result` before -> after per
function, `try2.sh` oracle wrapper, `worker.sh` + `run.sh`: one harvest slot held by one worker that runs the queued
jobs one after another, so the lane never had more than one heavy job of its own).

## 0. Summary

Levels of the 178 scope functions, `tools/port/report.py --tsv` over the gate build `/tmp/b13f-g` vs `/tmp/b13f-base`
(mutation from the shared archive `tools/port/data/mutation/wave1.json`):

| move | functions |
|---|---|
| V1 -> **V3** | 31 |
| V1 -> V2 | 2 (camera_aspect_ratio, func_800E313C: kill 6/8) |
| VACUOUS -> **V3** | 3 (func_800A3508, func_800A35F8, func_800A361C) |
| VACUOUS -> V2 | 1 (func_800CDC3C: every mutant equivalent) |
| V1 branch % up, still V1 | 8 (func_800CD8EC, func_800D348C, func_800E3724, func_800E56F8, func_800F6928, func_80108F40, func_80109F54; string_copy_format VACUOUS 80 -> 100 %) |
| unchanged | V1 128, VACUOUS 13, UNTESTED 1 |

i.e. V1 161 -> 128, VACUOUS 16 -> 12 + string_copy_format, **V3 +34**, V2 +3.

**Gate** `W2_EV_JOBS=3 GC_BUILD_DIR=/tmp/b13f-g sh gamecore/run_all.sh` -> **total: 20 pass, 1 fail, 2 skip** (ai: no
test.sh; track: legacy dumps absent). The fail is **wave2/ui**, and it is not this lane's: it fails identically in
the "before" build `/tmp/b13f-base` (taken before any core13f line existed; this lane's wave2/ui harvest file is
empty). Cause: `gamecore/wave2/ui/test.sh` computes `W2CAP` but does not pass it to its first (plain) oracle run, so
the 624 `${W2CAP}` entry lines SKIP there and 9 validated functions read UNTESTED ("must be PASS"); the evidence run
right after passes W2CAP and skips nothing. Fix as a patch for the owner: `dumps/b13f/wave2-ui-w2cap.patch` (one
line). With W2CAP exported the same suite passes (`dumps/b13f/ui-w2cap.log`: 40/50 PASS, 0 FAIL, 0 lines skipped,
`PASS wave2/ui: 32 validated functions identical to the ROM`). `report.py` over the gate build: `PROJECT: 1604
ported | 938 VALIDATED (V2+) | V1 only 278, V2 234, V3 704 | 153 EMPTY | 83 VACUOUS | 0 FAIL | 13 KFAIL | 139
UNTESTED` (batch-wide, every lane's lines; this lane's moves are the table above).

Port bugs found: **0**. Oracle findings (C != ROM): **0** (harvest feed 1,997 candidates, 0 findings; 218
designed lines in `cases_gate_core13f.txt`, every one agrees ROM vs port; no KFAIL in this lane's functions).

## 1. New sessions (rare states)

Inputs only, no pokes. Option rows mapped first with an exploration session (`tools/coverage/sessions/
core13f_trackopts.txt`: SELECT TRACK, one RDRAM dump + screenshot per cursor row): row 0 track, 1 LAPS, 2 BACKWARD,
3 MIRROR, 4 FOG, 5 WIND. Option bytes measured in the `opts_set` dump of each race session against row 0:

| session | measured | content |
|---|---|---|
| `tools/harvest/sessions/core13f_backward.txt` | laps 0x8014611E 3 -> 1, backward 0x80146120 = 1 | backward race, 2 wall wrecks (respawn camera), finish, results, RACE AGAIN, pause -> quit |
| `core13f_mirror.txt` | laps 1, mirror 0x80146127 = 1 | same, mirror track |
| `core13f_bmfw.txt` | laps 1, backward 1, mirror 1, fog 0x80146125 = 4 (wind byte unchanged: not identified) | same, backward + mirror + fog |

Run: `capture.py --shard core13f --sessions core13f_backward,core13f_mirror,core13f_bmfw` (96-119 s each, 641-681
captures, 2 timeouts each in the post-quit tail), `feed.py --prune`, `eval.py`. **15 lines kept** (wave1 7,
wave2/world 4, wave2/loop 3, wave2/vehicle 1), 0 findings:

| function | part | before -> after | note |
|---|---|---|---|
| world_trigger_activate 0x800EE5DC | wave2/loop | V1 75 % -> **V3** 80 % (16/20) | track trigger on the backward / mirror course; archived kill 4/5 |
| func_80108F40 | wave2/loop | V1 77 -> 79.5 % (35/44, shown as 80) | one outcome short of V2; archived kill 4/7 |
| func_800CD8EC | wave2/world | V1 61 -> 78 % | |
| func_80109F54 | wave2/world | V1 53 -> 57 % | |
| func_800D348C | wave2/world | V1 51 -> 52 % | |
| func_800E56F8 | wave2/vehicle | V1 42 -> 43 % | |
| func_800E3724 | wave1 | V1 62 -> 71 % | 3 lines |
| func_80109A60, Input_ProcessGameplayPad, func_800B66B0, func_800F0914, string_copy_format (2) | | new contexts, no level change | |

The mirror / backward states reached few new outcomes: the track code of this lane's functions is mostly
direction-independent (the course data is mirrored / reversed at load, docs/093), so the same branches run.

## 2. Designed lines (`gamecore/ported/test/cases_gate_core13f.txt`)

Real dumps (battle / frontend / debugmenu fixtures, coverage captures) with deliberate argument / register /
memory edits applied identically to ROM and port; scratch structures at 0x80400000 (expansion RAM); written words
poisoned (5A5A5A5A / A5) so a missing store shows. Each line's comment names the outcome it aims at.

All rows of this lane whose level or branch % changed, gate build `/tmp/b13f-g` vs `/tmp/b13f-base` (V0 = VACUOUS;
kill = archived mutation record):

| function | part | level before -> after | ROM branch % | kill | designed edit |
|---|---|---|---|---|---|
| camera_aspect_ratio | wave1 | V1 -> V2 | 50 -> 83 | 6/8 | state 0/1/2 x table 0/2/3 on a scratch camera, track flag both ways |
| camera_clip_planes | wave1 | V1 -> V3 | 67 -> 100 | 7/8 | blend a = -1, 2, 0, 1, -0.0 (a3) |
| camera_fov_control | wave1 | V1 -> V3 | 75 -> 92 | 7/8 | scratch camera: states, tables, track flag, poisoned bytes below |
| camera_race_setup | wave1 | V1 -> V3 | 75 -> 100 | 5/6 | car 2 inactive; car count 0 |
| camera_update_d | wave1 | V1 -> V3 | 75 -> 81 | 1/1 | axis-aligned look / up vectors: unit components hit the 127 / -128 clamps |
| car_crash_detect | wave1 | V1 -> V3 | 82 -> 82 | 8/8 | deflate contexts (content_car_12, pak area) on second dumps (kill already 8/8: dumps rule) |
| exhaust_smoke_effect | wave1 | V1 -> V3 | 75 -> 88 | 7/8 | fovx > 0 with fovy <= 0, interlaced 480 lines, ortho |
| func_8008705C | wave1 | V1 -> V3 | 62 -> 100 | 4/4 | pending bits all set, masks 0x01/0x10/0x20/0x30/0x31, two dumps |
| func_8008A148 | wave1 | V1 -> V3 | 69 -> 94 | 2/2 | image modes / palettes 0..5 x 0/1 (new image), image already loaded |
| func_8008B000 | wave1 | V1 -> V3 | 75 -> 100 | 8/8 | part < 0 with 2 parts / 0 parts |
| func_8008BEA4 | wave1 | V1 -> V3 | 79 -> 86 | 8/8 | venue byte 3 / 5 (alternate light table), three dumps |
| func_80099B30 | wave1 | V1 -> V3 | 75 -> 100 | 2/2 | 0x80161430 != 0: texture load emitted |
| func_800A3508 | wave1 | VACUOUS -> V3 | 100 -> 100 | 2/2 | (n+255)>>8 at 0, 1, 255..257, -1, -256, -257, 0x7FFFFF00, 0x7FFFFFFF on two dumps (return-only) |
| func_800A35F8 | wave1 | VACUOUS -> V3 | 100 -> 100 | 4/4 | per-player s8 field read for players 0..3, neighbours poisoned, negative s8 |
| func_800A361C | wave1 | VACUOUS -> V3 | 100 -> 100 | 3/3 | same, the other per-player field |
| func_800B7438 | wave1 | V1 -> V3 | 67 -> 100 | 3/3 | table not initialised / initialised with 8 entries |
| func_800BDD90 | wave1 | V1 -> V3 | 50 -> 100 | 6/6 | zero vector: length 0 -> (1, 0) |
| func_800BE6A4 | wave1 | V1 -> V3 | 36 -> 93 | 2/2 | 0xFF wide strings (2 chars, empty, low byte 0) and plain strings, destination poisoned |
| func_800BE744 | wave1 | V1 -> V3 | 29 -> 93 | 4/4 | same strings (length) |
| func_800BFBE8 | wave1 | V1 -> V3 | 75 -> 100 | 6/6 | zeroed source, poisoned destination |
| func_800C7200 | wave1 | V1 -> V3 | 50 -> 90 | 5/6 | free slot 2 / 3 / 4 / 7 (first and second group) |
| func_800CD8EC | wave2/world | V1 -> V1 | 61 -> 78 | 2/6 | harvest (sec. 1) |
| func_800CDC3C | wave1 | VACUOUS -> V2 | 83 -> 100 | - | designed chain at 0x80400000, args 6/4/5/7/0/-1 (return-only); 8 of 8 mutants equivalent: no V3 measure possible |
| func_800D18D8 | wave1 | V1 -> V3 | 50 -> 100 | 7/8 | counter at the wrap limit: wraps to 1 |
| func_800D348C | wave2/world | V1 -> V1 | 51 -> 52 | 4/8 | harvest (sec. 1) |
| func_800DC120 | wave1 | V1 -> V3 | 60 -> 90 | 6/6 | symbol width 0 / 1 / 3 on two dumps |
| func_800E2D18 | wave1 | V1 -> V3 | 75 -> 88 | 7/8 | rpm -1000 / 15000, throttle 200: both clamps |
| func_800E313C | wave1 | V1 -> V2 | 33 -> 83 | 6/8 | shift threshold -inf / 0 / 1.0; car+1052 = 0 at threshold 0 (value == threshold) |
| func_800E3724 | wave1 | V1 -> V1 | 62 -> 71 | 7/7 | harvest (sec. 1) |
| func_800E56F8 | wave2/vehicle | V1 -> V1 | 42 -> 43 | 5/7 | harvest (sec. 1) |
| func_800E7710 | wave1 | V1 -> V3 | 50 -> 100 | 4/4 | pak queue not created; rumble flags poisoned (incl. the fifth) |
| func_800E8CB8 | wave1 | V1 -> V3 | 75 -> 100 | 4/4 | car+244 < 0 / = 0 with the word below poisoned |
| func_800F1114 | wave1 | V1 -> V3 | 75 -> 100 | 8/8 | results boxes allocated / mixed / count 2-3 with tables below zeroed |
| func_800F6928 | wave1 | V1 -> V1 | 67 -> 72 | 6/8 | harvest (sec. 1) |
| func_80108F40 | wave2/loop | V1 -> V1 | 77 -> 80 | 4/7 | harvest (sec. 1) |
| func_80109F54 | wave2/world | V1 -> V1 | 53 -> 57 | 6/8 | harvest (sec. 1) |
| input_status_update | wave1 | V1 -> V3 | 50 -> 100 | 6/7 | arg2 < 0 with 0xFFFF; +22 == 2 |
| main_menu_input | wave1 | V1 -> V3 | 50 -> 100 | 8/8 | node -1 |
| player_mode_set | wave1 | V1 -> V3 | 75 -> 100 | 6/7 | player 4 (neither -1 nor < 4) |
| player_state_set | wave1 | V1 -> V3 | 75 -> 100 | 6/7 | player 4 |
| speed_set | wave1 | V1 -> V3 | 67 -> 100 | 8/8 | blend / amount < 0, > 1, 0, -0.0 |
| string_copy_format | wave1 | VACUOUS -> VACUOUS | 80 -> 100 | - | NULL / empty name, first < 0, last < 0 / >= count, first > last (branches 100 %, still VACUOUS: see sec. 4) |
| validate_and_call | wave1 | V1 -> V3 | 50 -> 100 | 2/2 | arg0 == 0, arg1 == 0 |
| visual_objects_update | wave1 | V1 -> V3 | 75 -> 100 | 6/7 | list of two disabled nodes |
| world_trigger_activate | wave2/loop | V1 -> V3 | 75 -> 80 | 4/5 | harvest (core13f sessions) |

## 3. Mutation

`GC_BUILD_DIR=/tmp/b13f-r1 python3 tools/port/mutgate.py --jobs 3 --per 8 --names <21>` then a second pass over 8
functions after killing lines were added (the per-function mutant set is deterministic, so pass 2 measures the same
mutants). Archived by mutgate's own `mutarchive.py` call into `tools/port/data/mutation/wave1.json`; the per-run
`mutation_gate.json` files were moved aside (`mutation_gate.b13f-names*.json`) as docs/080 sec. 5 requires.

Killing lines designed for the survivors of pass 1 (`dumps/b13f/try/e1..e4.txt`):
- `<` vs `<=` against 0.0 with a clamp to 0.0 (speed_set, camera_clip_planes): equivalent for every value but -0.0;
  the lines pass -0.0 (kept as -0.0 by the ROM, a `<=` mutant stores +0.0).
- address-offset mutants (`p + k` -> `p - k`): the words k bytes **below** the structure poisoned with the value that
  flips the branch (camera_fov_control state byte, func_800E8CB8 car+244, func_800F1114 slot tables, func_800E313C
  car+1052), and the loop counts patched so the second iteration runs.
- func_800E7710 `i < 4` -> `i <= 4`: the fifth rumble flag (past the table) poisoned, so the extra store shows.

Pass 2: speed_set 5/8 -> 8/8, func_800F1114 6/8 -> 8/8, func_800E7710 3/4 -> 4/4, func_800E8CB8 3/4 -> 4/4,
camera_clip_planes 6/8 -> 7/8, camera_fov_control 6/8 -> 7/8, func_800E313C 4/8 -> 6/8, camera_aspect_ratio 6/8.

Survivors left (all checked by hand):
- func_800E313C: `pp_ld_s16` -> `pp_ld_u16` of the gear field, read right after the function stores 1 / an
  increment bounded by 4: semantically equivalent (the value is never negative). 6/8 = 75 %: stays V2.
- camera_aspect_ratio: `s16` -> `u16` of the table index (only a negative index would differ: not a game state) and
  `t + 28` -> `t - 28` (survives the table-2 lines; not resolved). 6/8: stays V2.
- camera_clip_planes `a > 1` -> `a >= 1`: the clamp stores 1.0 either way at a == 1.0: equivalent.
- camera_fov_control `t + 36` -> `t - 36`: not resolved.

## 4. What is left, and why

| function(s) | state | why not further |
|---|---|---|
| func_8009E8B4, func_800AF844, func_800FD754 | V1, 3/4 | fixed-count loops (3 iterations) compiled with a mid-body exit test: the missing outcome is the exit at an intermediate iteration, which the constant trip count never takes. Structurally unreachable; candidates for an HWONLY-style "proven never" exclusion (tooling decision, not made here) |
| car_angular_velocity_clamp (deflateInit) | V1, 5/10 | the 5 never-taken outcomes are the allocation-failure exits (audio_dma_sync returning 0). Reaching them needs an exhausted heap; not designed (it would be a state the game never builds) |
| init_wait_completion | V1, 0/4 | the wait loop on func_800202C4: the ROM's first poll already returns non-zero in every dump; making it return 0 would spin forever in both |
| func_80108F40 | V1, 35/44 | one outcome short; no session or dump reached it |
| func_800E3724, func_800F6928, func_800CD8EC, func_80109F54, func_800D348C, func_800E56F8 | V1 | improved (sec. 1-2) but still below 80 %; the remaining outcomes need race states (collisions, AI, track sections) not in any dump |
| the other 115 V1 rows | V1 | not attempted this batch: larger gaps (5-147 missing outcomes: render_display_list, object_render, net_*, Input_ProcessGameplayPad, scene_walk, track_geometry_process, race_setup_1, ...); the three new sessions added no outcome for them |
| func_80100D24 | VACUOUS | `return 1`: constant return, no store. Nothing observable can ever vary; an EMPTY-class decision for the tooling (empty.py treats only void bodies) |
| func_800FBE30 | VACUOUS | empty counting loop over 0x8014A108, no store, void: same remark |
| string_copy_format | VACUOUS, 100 % | returns vary and agree, but the oracle's static check sees non-stack stores in its ROM code (the name copy into its own frame through a pointer), so the docs/080 sec. 2 return rule does not apply |
| func_800E7DD0 | VACUOUS | same static-store reason |
| draw_text, func_800A5158, PrevMaxPath, InitMaxPath, func_8008ABE4 | VACUOUS | designed init-path lines (`dumps/b13f/try/c1-c3`, `d1`) reached the missing outcome but were REF-invalid (the ROM faulted in the callee chain from the designed state) or the ROM still wrote no compared byte: not kept in the case file |
| resource_slot_clear, resource_slots_clear_multiple, struct_init_and_call | VACUOUS | the work is in callees that write nothing compared in any context (slot already free); not designed |
| func_800C8918 (wave2/loop) | UNTESTED | no gating line; never entered by the core13f sessions (not in the feed list) |
| mutation: camera_aspect_ratio, func_800E313C (6/8), camera_clip_planes / camera_fov_control (7/8) | | survivors listed in sec. 3 |

## 5. Files

New: `docs/100-core13f-v1-vacuous.md`, `gamecore/ported/test/cases_gate_core13f.txt`,
`gamecore/{ported,wave2/world,wave2/loop,wave2/vehicle,wave2/ui}/test/cases_gate_harvest_core13f.txt` (feed.py;
the wave2/ui one is empty), `tools/harvest/sessions/core13f_{backward,mirror,bmfw}.txt`,
`tools/coverage/sessions/core13f_trackopts.txt`, `tools/harvest/shards/core13f.tsv`. Changed:
`tools/port/data/mutation/wave1.json` (mutgate archive). Captures kept under `dumps/harvest10/core13f/` (untracked).
Patch (not applied): `dumps/b13f/wave2-ui-w2cap.patch` (sec. 0). No other shared tooling or app change.
