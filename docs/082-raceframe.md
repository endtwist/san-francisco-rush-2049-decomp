# 082 — raceframe lane

## Item 1: race-frame stub ports (V3)

### 1.1 Ports (registered: `gamecore/ported/hand/raceframe_adapters.c`, sources `raceframe_adapters.mk`)

| addr | size | port | file | callers / convention |
|---|---|---|---|---|
| 0x800C0AC0 | 2 876 | `rf_anim_object_update(task, mode)` — animated level-object task (decomp label "camera_update" is wrong) | shipped: frontend/fe10_attract.c `fe_attract_anim`; race/rf_anim.c deleted in batch 11 (sec. 1.4) | physics object list 0x800B0868 `fn(task, 1)`; o32 |
| 0x800C04CC | 860 | `rf_anim_path_position(obj)` | shipped: frontend/fe10_attract.c `att_pos`; race/rf_anim.c deleted (sec. 1.4) | 0x800C0AC0; IPA a3 |
| 0x800C00E0 | 436 | `rf_anim_path_orient(obj)` | shipped: frontend/fe10_attract.c `att_rot`; race/rf_anim.c deleted (sec. 1.4) | 0x800C0AC0; IPA s1 |
| 0x800DFBA0 | 1 192 | `rf_car_surface_layers(car)` — per-wheel surface sound layers | race/rf_sound.c | 0x800E05F0 (s0 = car in the jal delay slot); IPA s0 |
| 0x800DFB08 | 152 | `rf_layer_update(state, level, style)` | race/rf_sound.c | 0x800DFBA0; IPA s0, f12, f28 |
| 0x8008C884 | 2 048 | `rf_car_quad(task, a1)` — per-car ground quad (battle marker / shadow) | race/rf_quad.c | per-car draw pass 0x800B1F30 `fn(rec+0x110+24k, 0)`; o32 |

Notes:
- 0x800DFBA0 does not *take* f12 / f28: they are the outputs it hands to 0x800DFB08 (IPA s0 / f12 /
  f28). Its only input is s0 = car. Both clobber s0, s1, f12..f30 without saving them (IPA group);
  in C every register input is an explicit parameter.
- 0x800C04CC / 0x800C00E0 were the next stubs 0x800C0AC0 reaches, 0x800DFB08 the next one 0x800DFBA0
  reaches, so they are ported in the same pass (reach order).
- The 0x800C0AC0 logic is the objects lane's emulator + oracle validated reading
  (`gamecore/objects/anim_path.c`, docs/045), with every call-log stub replaced by the real call:
  sfx 0x800BF394 / 0x800BF1C8 / 0x800BF45C (IPA s0), 0x800B2D20, reset 0x800C085C (IPA a0, s3),
  0x800AB750 (vel at the ROM frame's sp+0xC0), and the removal tail the stub skipped:
  0x80090088(slot, 0, 0) only without PTHD 0x8000, 0x800AFA84(0x80143FC8, obj), 0x8009079C(task, 1).
- Every port uses the ROM's own frame (`PP_FRAME_ROM`), so frame-local pointers handed to callees
  (0x800C04CC sp+0x74, 0x800C00E0 sp+0x50, 0x800C0AC0 sp+0xC0, 0x8008C884 sp+0x70 / 0x80 and its
  three stack arguments) are the ROM's addresses. 0x8008C884 reads frame byte sp+0x73 before writing
  it on some paths: it is the low byte of the word it stored from [0x8011B578], not residue.
- No ROM tables compiled in; constants are the lui immediates of the code, everything else is read
  from the mirror.

### 1.2 Oracle (`gamecore/race/rftest/`, run by `gamecore/race/test.sh`)

`oracle_rf.c` (adapted copy of `crash/test/oracle_crash.c`): REF = the ROM function in mipsi,
CAND = the C port with every callee as ROM code (IPA maps `ipa_maps_rf.txt`), compared all 8 MB +
caller frames from entry sp+16. States: `dumps/crash10/states` (in-race polls) and the first race
frames `dumps/load10/emu/*_grid` of all 19 venues + c01..c12 / x00. Cases (`gen_cases_rf.py`):
- real: every 0x800C0AC0 task at its real call from the list walk 0x800B0868 (`cap=800B0868:K`),
  the first 12 0x800C04CC / 0x800C00E0 calls of that walk, 0x800DFBA0 for every car,
  0x800DFB08 at its real calls inside 0x800DFBA0, 0x8008C884 at its real call inside the per-car
  draw pass 0x800B1F30 (battle venues);
- designed: segment stepping in both directions at segment 0 / middle / last with every PTHD
  combination (ping-pong, loop, stop-start, ping-pong2, sfx), key STOP / HOLDPOS / NOSCALE / NOROT /
  CONST / FIXROT, the trigger state machine with linked paths, texture-frame ids 0x169 / 0x16D,
  collision body, scale interpolation, removal with / without PTHD 0x8000, gates, mode 0, game mode
  5 sfx distance in / out; wheel surfaces x rpm x layer handles (live entity handles of the state),
  the [0x80124374] threshold, lock-queue capacity 1 / 2; quad visibility, colour paths, a car
  placed on a 10-degree circle around the view at two radii with 1 / 2 cameras (all three angle
  bands + the fall-through to the non-battle path), non-battle modes 0 / 2 / 4.
- The sound cases run with the audio thread not waiting on the command queue 0x801427A8 (mtqueue =
  __osThreadTail): in every capture it is waiting, and a send would yield (eret into
  __osDispatchThread) which mipsi has no scheduler for.

The anim / pos / orient rows were measured on the deleted `race/rf_anim.c` (sec. 1.4), not on the shipped
port. The shipped `frontend/fe10_attract.c` passes the same case set (sec. 1.4 table); its own mutation rates
per function are in sec. 1.3.1.

| target | identical | invalid (REF fault / no hit) | ROM wrote | branch outcomes | mutation (all sites) | level |
|---|---|---|---|---|---|---|
| 0x800C0AC0 anim (rf_anim.c, deleted) | 2 690 / 2 690 | 332 | 2 338 cases | 126/130 = 96.9 % | 403/445 = 90.6 % (rf_anim.c) | (deleted port; shipped: sec. 1.3.1) |
| 0x800C04CC pos (rf_anim.c, deleted) | 1 253 / 1 253 | 523 (trunc.w.s faults on NaN keys, both sides) | 960 | 29/30 = 96.7 % | 147/163 = 90.2 % (rf_anim.c) | (deleted port; shipped: sec. 1.3.1) |
| 0x800C00E0 orient (rf_anim.c, deleted) | 1 525 / 1 525 | 293 (no hit) | 858 | 18/18 = 100 % | 73/78 = 93.6 % (rf_anim.c) | (deleted port; shipped: sec. 1.3.1) |
| 0x800DFBA0 layers | 1 946 / 1 946 | 0 | 922 | 61/64 = 95.3 % | 110/118 = 93.2 % | V3 (race/rf_sound.c) |
| 0x800DFB08 layer | 1 084 / 1 084 | 412 (no hit) | 568 | 4/4 = 100 % | 24/25 = 96.0 % | V3 (race/rf_sound.c) |
| 0x8008C884 quad | 1 378 / 1 378 | 0 | 1 332 | 51/52 = 98.1 % | 298/320 = 93.1 % | V3 (race/rf_quad.c) |

Open outcomes: anim 0x800C0DC4 / 0x800C1294 / 0x800C1504 never taken, 0x800C1458 never falls
through; pos 0x800C0684 (the 3-iteration trunc loop's exit at its first test: structural); layers
3 (the `|x| < 0` arm after the abs, reachable only for -0 / NaN); quad 1.

### 1.3 Mutation (`rftest/mutate_rf.py`, `RACE_MUTATION=1`)

Every site of each target's own functions (stratified, `--per 100000`). Not counted: identical
object code (equivalent), `PP_FRAME_ROM` size (frame-only), and the PPArg count of a `pp_call` (not a
program site: the same arguments are placed and the callee's dead argument registers are not
observable). Survivor classes: comparisons at a clamp's own bound (`<` vs `<=` where both arms
store the same value), the 3-iteration loop bounds over a 4th dead lane, frame-local pointer offsets
(`fp + 0xC0` -> `fp - 0xC0` writes and reads the same moved slot), flag-bit neighbours that no state
reaches, and osRecvMesg's block flag 1 -> 2 (any nonzero blocks).

#### 1.3.1 The shipped port `frontend/fe10_attract.c`, per function (batch 11 audit)

The sec. 1.2 / 1.3 anim / pos / orient rows measured the deleted rf_anim.c. Re-measured on the shipped file:
`GC_BUILD_DIR=/tmp/fix11-mut/raceframe sh tools/harvest/slot.sh timeout 14400 python3
gamecore/race/rftest/mutate_rf.py <cases_rf_*.txt> --only anim,pos,orient --per 100000` (every site of each
target's own function bodies; record with survivors: `dumps/raceframe/mutation_fe10_attract.txt`).
The first run counted the PPArg count of fe10_attract.c's `CV(addr, sig, lbl, n, ...)` calls (its spelling of
`pp_call_v`) as sites, which the sec. 1.3 rule excludes for `pp_call_*`; `mutate_rf.py` now applies the rule to
`CV(` too. No count mutant was killed, so only the denominators change.

| addr | function (fe10_attract.c) | killed / counted | run 1 (count mutants counted) | level |
|---|---|---|---|---|
| 0x800C0AC0 | `fe_attract_anim` + colour / turn / att_ctrl / att_sound / att_keys | 485/548 = 88.5 % | 485/568 = 85.4 % | V3 |
| 0x800C04CC | `att_pos` | 198/227 = 87.2 % | 198/228 = 86.8 % | V3 |
| 0x800C00E0 | `att_rot` | 82/99 = 82.8 % | 82/103 = 79.6 % | V3 (margin: only with the sec. 1.3 count rule) |

0x800C00E0 is above 80 % only under the documented PPArg-count rule; counted the run-1 way it is 79.6 % and
would not be V3. Its 17 survivors: the three stores of dx / dy / dz into its own ROM frame (fp + 0x44 / 0x48 /
0x4C: delete, offset + 1, `+` -> `-`) and `out = fp + 0x50` (frame-local, 10), the near test `< r2` vs `<=`
(needs r2 exactly on the rodata bound), `dz * dz` -> `dz + dz`, the third argument 1 -> 2 of both
0x800BFBE8 calls, flag neighbours 8 -> 9 and 0x20 -> 0x21, and the loop-flag test 2 -> 3. The fe10 case set
(docs/076 sec. 11.1.1) measures the whole file, not per function.

### 1.4 Registration conflict with the fedraw lane (resolved, batch 11 integration)

While this pass ran, the fedraw lane ported the same three functions (`gamecore/frontend/fe10_attract.c`,
`fe_attract_anim` / `att_pos` / `att_rot`). Batch 11 cross-ran each port on the other's oracle and case set
(`/tmp/int11-xrun`, the oracles unchanged, only the C side swapped):

| port | raceframe oracle (anim / pos / orient) | fe10 oracle (attract / att_rot / att_pos) |
|---|---|---|
| fe10_attract.c | 2 690 / 1 253 / 1 525 identical | 842 / 730 / 684 identical |
| rf_anim.c | 2 690 / 1 253 / 1 525 identical | **836 / 842 FAIL** (6 designed cases), 730 / 684 identical |

The 6 failures (`/tmp/int11-xrun/fe_rf.out`): frame-animated objects (model texture ids 0x169 / 0x16D / 0x100)
with the task frame counter (task+4) and the frame count (obj+0x5A) both 0x7FFF. The ROM computes the next frame
`t9 + 1` as a 32-bit value (0x8000) and compares it with the frame count by `slt`: 0x8000 is not less than 0x7FFF,
so it resets the counter to 0 and leaves the colour table 0x8012E714 + 0x44 * slot alone. rf_anim.c truncated the
sum to 16 bits (`s16 fr = (s16)(RS16(task + 4) + 1)`, i.e. -0x8000), took the "less than" arm, stored 0x8000 as
the counter and wrote the colour table: 3 bytes differ from the ROM (0x80130EA8: ROM 0x30, rf_anim.c 0x00;
the counter 0x80138A4C: ROM 0x0000, rf_anim.c 0x8000; 0x8014E060: ROM 0x01, rf_anim.c 0x81). fe10_attract.c
matches the ROM on all three, and also mirrors the ROM's a0 / a1 spill into the caller's home slots. **Kept: fe10_attract.c**, registered (`fe10_attract_entries`, via hand/fe10_adapters.c).
`race/rf_anim.c` is deleted, with its declarations (raceframe.h), adapters and mk line
(hand/raceframe_adapters.c / .mk). The raceframe case set is merged into the kept port's validation: `rftest`
(`run_rf.sh`, `oracle_rf.c`, `mutate_rf.py`) now builds and mutates `frontend/fe10_attract.c` for the targets
anim / pos / orient, so the one port runs both case sets in every `gamecore/run_all.sh` (fe10 via
`frontend/test_fe10.sh`, raceframe via `race/test.sh`).

### 1.5 Reach after this pass (`tools/playable/run --modes`, `dumps/raceframe/modes.txt`)

Every mode script (title, title_menu, menus, attract, race, stunt, battle, obstacle) runs its
full field budget with **0 stubs** (verdict PASS); race / stunt / battle / obstacle reach state
0x400000 and race to the end of the script (race: ~857 game frames after the race load, ~28 s).
Before: race / obstacle first race-frame stubs 0x800C0AC0 then 0x800DFBA0, battle 0x8008C884
then 0x800DFBA0, stunt 0x800DFBA0, attract 0x800C0AC0 (the front-end draw stubs that came first
are the fedraw lane's, ported in parallel). No race-frame stub remains in the first ~28 s of
any mode.

### 1.6 Gate findings outside this lane (bisected: not caused by these ports)

- `tools/gate/first_frame_keys.sh` / `playable_keys.sh`: `car_records_6_7` has new differing
  bytes in every run (car 7 record +0x5C0..+0x7F0, e.g. 0x8014E048 ours 0x0093E744 vs the
  emulator's 0x44E79500: the values look byte-reversed). Same with the raceframe table empty and
  with the old 0x800AF5E0 behaviour: another lane's in-flight change.
- `slots+0x10`: the first_frame_keys runs v00..v18 / c01..c12 now MATCH (the item 2 fix); the
  listed deviations in `tools/gate/key_structures_known.txt` (load10 owner) must be removed.
- `RUSH_SELFTEST=walls` obstacle1 lands at (1.6, -1.7, 23.1) vs (1313.3, 0.5, 48.3): same with the
  raceframe table empty and with either 0x800C0AC0 port; not this lane. (Batch 11: the old reference had the
  task as a silent stub; re-derived with the task registered AND run as ROM code, docs/076 sec. 11.3.)
- `no_rom.sh --strict` app steps "load failed / child died": the app binary
  (`Rush2049-Mac/.build`) is shared and was rebuilt by other lanes during the run.

### 1.7 Twins of 0x800DFBA0 / 0x800DFB08 in wave2/ui (audit, batch 11)

Both addresses also have a wave-2 ui candidate: `gamecore/wave2/ui/unvalidated/func_800DFBA0.c` and
`gamecore/wave2/ui/unvalidated/mode_select_input.c` (0x800DFB08; its header still says `overrides/`). Neither ships:
`unvalidated/` is linked only into the wave2/ui oracle (`gamecore/wave2/ui/Makefile`, `make oracle`), not into the
batch's `list-ports` set, so `tools/port/merge.py` never puts them in `registry_prod.c`. The shipped
implementations are the hand ports in `race/rf_sound.c` (`rf_car_surface_layers`, `rf_layer_update`), registered in
`gamecore/ported/hand/raceframe_adapters.c` and installed by `pp_hand_install()` ahead of the registry. Their
evidence is this document (sec. 1.2 / 1.3: V3). `tools/port/report.py` still lists the twins (wave2/ui
func_800DFBA0 V1 1/4, mode_select_input V3 5/6, a 152-byte function whose oracle verdict in wave2/ui/STATUS.md is
VACUOUS); the coverage map (`tools/coverage/reachmap.py`) no longer takes a report row whose port is not in the
production registry when a shipped hand port exists for the address.

## Item 3: pre-GO airborne drift

**Result: no defect in the game port. The "drift" was a comparison of two different cars.**
Our pre-GO airborne trajectory is bit-identical to the ROM's, tick by tick, for the car the
reference was actually recorded with; nothing was changed in gamecore.

### Cause of the reported numbers
- The crash10 emulator captures (`tools/gate/crash_capture.py`, `dumps/crash10/*.crf.gz`) confirm
  car select with A and never press D-right. On a fresh profile the car-select cursor starts on car
  **index 2** (u8 0x8013A075; `tools/gate/emu/capture_load10.py` comment, docs/077 sec. 4). So the
  crash10 "car 0" captures are car 2. Evidence: the ROM car record at the first race frame has
  `car+0xC = 0x0102` and wheel offsets `car+0xFC / +0x108 = 6.25`, `+0x114 / +0x120 = -5.75`.
- `tools/gate/crash_drive.c`, `RUSH_SELFTEST=crash` and `tools/gate/standalone_drive.sh` start
  with `gcb_standalone_venue(V, 0, ..)`: car **index 0**, with two D-right. That car has
  `car+0xC = 0x0211` and offsets 6.75 / -5.25: a different car with different physics constants.
- Car 0 airborne with no input really accelerates at about -2.0 ft/s² in x from clock -3.0 to
  -1.0 s, then at -1.02 ft/s². Car 2 accelerates at a constant -1.09 ft/s². The audit's "~2.2 vs
  ~1.08" compares car 0 (ours) with car 2 (ROM). The same mismatch explains:
  - the stuck reset x of 1952.0 vs 1947.0 (docs/078 sec. 7);
  - the 7.7 ft landing x in RUSH_SELFTEST=crash (docs/078 sec. 5).

### Evidence (`dumps/raceframe/drift/`, development data)
New emulator captures from power-on (crash10 driver `/tmp/m64-crash10/m64sf`):
- `drop_car2_pre420`: the crash_capture `drop` program with PRE=420, so the window covers clock
  -3.0167 .. landing;
- `drop_car0`: the same program plus two `press 01 6` (D-right) on car select = car 0;
- a `stuck` capture with PRE=920 (first race frame .. stuck trigger; not archived, 50 MB, rebuild
  with `CAP=.. PRE=920 POST=1 python3 tools/gate/crash_capture.py stuck`).

Ours = the app library (`Rush2049-Mac/scripts/build_gamecore.sh`) with the standalone start, no
input, and the drop lift applied at the same car clock (-3.0167) as the ROM poke
(`dumps/raceframe/drift/drive.c`, env CAR). Compared per tick, keyed by car clock car+0x714:
position car+0x22C..0x234 and velocity car+0x220..0x228 (`crf.py`), and every word of the car and
player records (`cmp.py`).

| run | ticks compared | max dev pos / vel | ax ROM (-170..-60 / -60..0 / 0..150 ticks) | ax ours | x at tick 160 ROM / ours |
|---|---|---|---|---|---|
| car 0 vs ROM car 0 (`drop_car0`) | -180..165 | 0 | -1.987 / -1.020 / -1.026 | -1.987 / -1.020 / -1.026 | 1879.6017 / 1879.6017 |
| car 2 vs ROM car 2 (`drop_car2_pre420`) | -180..170 | 0 | -1.089 / -1.088 / -1.091 | -1.089 / -1.088 / -1.091 | 1887.2290 / 1887.2290 |
| stuck (no lift), car 2 vs ROM, first race frame (clock -3.5) .. tick 490 | 700 | 0 | — | — | 1926.2888 / 1926.2888 at tick 480 |

Car-record words at the first race frame: car 2 vs ROM: the car record is identical. The player
record differs only in draw-pass handles (+0xF4, +0x12C.., +0x264..: values the frame draw writes,
docs/078 sec. 3). After that, only the known frame-schedule fields differ (car+0x7D4 / +0x7E8,
rec+0 / +4 / copies, one tick of phase: the per-car frame copies, docs/078 sec. 3). The physics
words stay identical.

### Follow-up (other lanes' files, not changed here)
To compare against `dumps/crash10/*.crf.gz`, use car index 2. Either:
- `gcb_standalone_venue(0, 2, ..)` in crash_drive.c / SelfTest crash and walls; or
- re-record the references with two D-right (`dumps/raceframe/drift/drop_car0.prog` shows how).

Once the car matches, `RUSH_SELFTEST=crash` can assert the landing x.

## Item 2: 0x80390D2C

**Result: 0x80390D2C (fe_car_snd_release) is registered. The render-walk fault after a car change was
caused by a lost return value in the generated port of 0x800AF5E0, not by the release, the render walk or
the object ports. Fixed by an override; `tools/gate/playable_keys.sh` passes c02 / v00 / v14 with the six
slots+0x10 deviations gone.**

### What the ROM does on a car change (car-select overlay, ROM 0x80390DCC)
On the hide path of the shown car (alpha 0, +1 hide pending, sound resident): `jal 0x80390D2C` at
0x80390F40 (release the car's model resource: slot release 0x80096130 zeroes the model directory
0x801161F4 + 8 * slot), slot reset, then `lh a0, 2(v1)` / `jal 0x80090228` at 0x80390F88 / 0x80390F98:
v1 = 0x80139320 + 64 * car, the car's node-handle record; its +0 word is the car's root node
(46 = 0x2E for car 2 in `dumps/load10/emu/c02_car`, with +0x10.. the part nodes 47..52).
0x80090228 calls 0x80090088 (node, freeChildren 1, freeSiblings 0): the root node and its subtree are
unlinked and get model 0xFFFF, so the next scene walk never reaches a node whose model directory was
released. Emulator `c03_car` (car 2 -> 3, 30 frames later): nodes 46 / 53 have flags 0x80042E0C,
model 0xFFFF, node 45's next = 60 (car 3's root), carmdl[2] = 0.

### What our build did
lldb on `tools/playable` v00 with 0x80390D2C registered (watchpoint on carmdl[2] word 0x801393A0,
breakpoints on fe_car_snd_release / race_load_slot_release / pp_entity_spawn_callback):
- carmdl[2] (and [28], [3], [29]) +0..+0x28 were never non-zero: the only writes were the set-up memset,
  then **0 from pp_music_seq_load** (0x800B15B4, the car-model builder, wave-2 musyx gen), then the
  release path's own zeroing;
- so the release path read node 0 from carmdl[2]+2 and called 0x80090088(0, 1, 0): it freed the scene
  root node 0 (flags 0x80040E00, model 0xFFFF in the death dump, root 0x8015B254 moved to 1) instead
  of node 46. Nodes 46 / 53 (models 0x5000 / 0x5400, resource slots 20 / 21 of resource 0x5A) stayed
  linked with flags 0x42E1C; their model directory had just been zeroed by the release, so
  `pp_particle_system` (gen/track/scene_walk.c) computed set = 0 and loaded from 0x16.
The earlier `FE10_SKIP=... --discover` run faulted the same way because 0x800B15B4 / 0x800AF5E0 are
C ports there too; only the menu code ran as ROM.

### Root cause
0x800B15B4 stores `handles+0 = 0x800AF5E0(...)` (and +0x10, +0x14, +0x1C.. the same way).
0x800AF5E0 (decomp name save_slot_valid, a node-allocation wrapper) ends with
`jal 0x8008E26C` at 0x800AF678 and an epilogue that only restores ra / sp (0x800AF680..0x800AF68C):
it returns 0x8008E26C's v0, the new node index. The decomp types it `void`, so the generated port
(gen/modes/save_slot_valid.c) had ret 'v' and its thunk returned 0 to every caller. The registry check
had this listed as five open `CALLRET 0x800AF5E0` items (tools/port/data/regcheck_allow.txt: callers
save_load_data, func_800B08FC, func_800B0A88, audio_frame_update, music_seq_load). The ROM-vs-C
oracles never saw it: they run callees as ROM code (pp_prefer_ports = 0), where v0 is correct.

### Fix
- `gamecore/ported/overrides/save_slot_valid.c` (via tools/port/new_override.py + tools/port/regen.sh):
  returns the s32 from 0x8008E26C, registry ret 'i'. gen/registry.c / gen/sources.mk / manifest
  regenerated (override 5 of 5; no other generated change).
- The five `CALLRET 0x800AF5E0` lines removed from tools/port/data/regcheck_allow.txt (resolved).
- `gamecore/frontend/fe10_carfns2.c`: &e_sndrel moved from fe10_carfns2_pending[] into
  fe10_carfns2_entries[] (0x80390D2C registered; comment updated).
- `tools/gate/playable_keys_known.txt`: the v00 / v14 `slots+0x10` lines removed (gone).

### Results
- `GC_BUILD_DIR=/tmp/rf-i2-a tools/gate/playable_keys.sh` (c02,v00,v14): all three reach the race;
  **PASS key structures: 3 runs (0 missing), 14 gated structures each, 0 mismatches** (only the known
  car_records_6_7 sets remain). Before the fix, v00 died at field 675 (`pp_fault bad address 0x16`).
- Override 0x800AF5E0 on the ported oracle (`GC_BUILD_DIR=/tmp/rf-i2-g JOBS=6 sh gamecore/ported/test.sh`,
  the full suite, EXIT 0): save_slot_valid origin 'o' **PASS 124/124** (60 case lines, return value now
  compared: ROM v0 == port), VALIDATED, ROM branch outcomes 4/4, insns 44/44; regcheck 0 errors with the
  five allow lines gone; whole suite 0 FAIL. Mutation (`tools/port/mutgate.py --names save_slot_valid`):
  6/6 killed (100 %), archived in tools/port/data/mutation/wave1.json. V3.
- `gamecore/run_all.sh --only frontend` (fe10 oracle with 0x80390D2C registered): PASS.
