# 078 — Wreck chain: crash detection, wreck timer, explosion, respawn (lane "crash10", batch 10)

Goal: wreck -> explosion -> wreck timer -> respawn end to end, compared frame by frame with the
ROM, and the crash functions at V3. Ground rules: docs/040, docs/056 sec. 9 (V3 everywhere,
model the ROM, standalone runtime), docs/066 (race), docs/067 (physics oracle method), docs/075
(snapshot-free start).

## 1. The named functions are not crash code

The task named 0x800A9390 "car_crash_detect", 0x800A99C8 "car_crash_response" and 0x800A51E0
"car_damage_visual" (labels of tools/port/data/fninfo.tsv). Their generated ports say what
they are (byte-matched decomp sources): **0x800A9390 = zlib deflate `build_tree`, 0x800A99C8 =
zlib `_tr_flush_block`** (group `zlib_deflate`; callers: 0x800A99C8 calls 0x800A9390 three
times, 0x800AA994.. call 0x800A99C8), **0x800A51E0 = a heap compaction** (codex_heap_release:
walks heap blocks after osRecvMesg on the message queue 0x80152770, releases unlocked unreferenced blocks). None runs in
a wreck. They are left to their generated ports (not touched).

The real wreck chain, found from the captures (sec. 2) and the ROM disassembly:

| step | ROM | port | level |
|---|---|---|---|
| crash detection (body impact, overspeed, spin, roof landing) | 0x800E0B20 (1580 B, caller per-car physics step 0x800E3724 after the pipeline 0x800E2A64) | **gamecore/crash/crash_detect.c** (new) | **V3** |
| other crash-byte setters | car-vs-car 0x800CE358 (from 0x800CED3C), wall face 0x800C5644 (V3, docs/067 sec. 10), wheel force 0x800C6AA0 (V3) | generated / physai | - |
| wreck timer ("crash response"): state rec+0x358 0 -> 1 (camera 0x800C4F68(2,car,0), explosion request rec+0xED = -1, stamp rec+0x10C = car+0x714) -> 2 after 3.5 s (battle 2.25 s) | 0x800D138C (360 B, decomp label "car_select_handler" wrong; caller car update 0x800E56F8) | **gamecore/crash/crash_wreck.c** (new) | **V3** |
| respawn trigger: state 2 -> 0x800D5828(index), 0x800E543C(2, index) | in 0x800E56F8 | wave2/vehicle | (generated) |
| reset caller / placement | 0x800E543C / 0x800D3B28 | race/respawn.c | V3 (docs/066) |
| re-placement finish (car+0x6C4 -2 -> -1, crash byte cleared) | 0x800D1248 -> 0x800D11BC -> 0x800D1004 | generated / wave2/loop | - |
| explosion start (rec+0xED < 0 in the race frame update 0x800FA9B4) | 0x800AF06C (registers the explosion callback objects 0x80090B68 / 0x800908A0) | wave2/ui hand override | - |
| explosion objects (fireball entities NEXPLOSION*, ground glow NEXPLOSIONG1, fire, smoke): filled into the per-car effect record 0x80154660 + slot*0x190 by 0x800908A0 -> 0x80090308, updated by 0x80090FEC | run by PhysicsObjectList_Update 0x800B0868 (game loop, sec. 6) | wave2 | - |
| damage visuals: car effect particle spawner (types 0-4 skid / exhaust from 0x800B0180 every frame, 5 explosion debris (battle venues), 6/7 trails from 0x800924F4) | 0x8008EA10 (5544 B, decomp label "entity_spawn_init" + game.c draft wrong; was a production loud stub) | **gamecore/crash/crash_effect.c** (new) | **V3** |

Registration: gamecore/ported/hand/crash10_adapters.c (+ .mk), auto-discovered; signatures as
the generated twins / callers ("i"/'v', "i"/'v', "iiii"/'v').

## 2. Emulator captures (dumps/crash10/)

`tools/gate/crash_m64.c` (an extended copy of tools/gate/emu/m64sf.c, built into
/tmp/m64-crash10 by `tools/gate/crash_emu_build.sh`): power-on, the game's own menus (choices of
capture_venue.py), then `hold` (persistent pad word), designed pokes (`addf` / `negf` / `setf`
/ `ahead`) and `recwin`: a ring of the last 60 polls and, when the player car's crash byte
car+0x640 becomes non-zero, a gzip frame stream of every poll (8 MB RDRAM, big-endian, XOR the
previous poll, + the pad words the game read) from 60 polls before to 900 polls after the
trigger (impact -> wreck -> respawn -> driving on). `tools/gate/crash_capture.py SCEN`,
reader `tools/gate/crash_frames.py` (info / track / changes / dump).

| scenario | venue | how | impact poll | wreck 0->1 | respawn placed |
|---|---|---|---|---|---|
| wall | TRACK 1 | gas from the grid, full right stick from grid+400 -> head-on into the right wall | 1662 | 1663 | 1882 |
| jump (big landing) | TRACK 1 | gas; grid+300 the car is lifted 600 ft (a velocity poke is overwritten by the ROM's next tick); lands at ~206 ft/s | 1635 | 1636 | 1855 |
| flip (landing upside down) | BATTLE 1 (arena, 2 players) | gas; grid+300 lifted 30 ft and rows 0/1 of car+0x2EC negated (180 deg about forward); roof landing sets crash + car+0x641 | 1434 | 1435 | 1576 (2.25 s battle delay) |
| carcar | TRACK 1 | gas; grid+400 the player car is put 150 ft ahead of AI car 1, facing it, velocity reversed -> head-on | 1417 | 1418 | 1638 |
| drop | TRACK 1 | no input; grid+30 (pre-GO, at rest) lifted 600 ft; the self-test reference (sec. 5) | 1365 | 1366 | 1587 |
| stuck | TRACK 1 | no input at all; trigger = wreck state rec+0x358 (stuck-car reset, sec. 7) | - | 2 at 1882 | 1885 |

Files: `NAME.crf.gz` (75 MB each), `NAME.log`, `NAME.prog`, `NAME_grid.bin` (first race frame),
`states/` (single polls cut by `tools/gate/crash_states.py` for the oracle, MANIFEST.sha256),
`compare/` (sec. 3 outputs). Emulator screenshots of the drop wreck: sec. 6.

## 3. Frame-by-frame comparison (tools/gate/crash_compare.{c,sh})

The app's library + GameCoreBridge, started from a captured poll (`--from POLL`; a development
fixture load, never the app's path) or the standalone start (`--grid`), then the recorded pads.
Schedule = the ROM's, read from the capture (`--sched emu`, default): as many sim ticks
(gcb_step input+AI) as the tick counter 0x80143FF4 advanced, a game frame (race_frame_update
0x800FA9B4) when the frame-time accumulator 0x80118E30 changed (the game-loop counter
0x80142AFC lags a poll after a 3-field frame; with it, per-frame fields of every car differ at
such polls). A mid-race capture leaves the game thread inside its frame, so gcb's own frame-sync
phase never starts from it (`--sched host` shows that). Compared after every poll: the 8 car
records, 8 player records, 8 effect records 0x80154660 + i*0x190, game state, mode, run flag,
tick counter, AI round robin, race clock. `--objects 1` also runs the game loop's
UpdateActiveObjects / PhysicsObjectList_Update after the frame update (sec. 6). Not run by the
tool: the frame draw (so values the draw pass writes are expected to differ, see below).

First differing tick / field per scenario (start: 60 polls before impact; 900 polls after):

| scenario | player car record | player record | effect record (explosion) | with `--objects 1` |
|---|---|---|---|---|
| wall | **identical through impact, wreck, respawn, 690 polls of driving** | +0x374..0x37C at tick 6 (draw pass, below) | tick 66 (impact + 6): ROM fills the explosion, ours stays empty | effect record filled at the same tick with the same handles; 44 bytes of particle randoms differ (RNG draws of the draw pass) |
| jump | identical through the stream | +0x374 at tick 279 | tick 66 | **effect record identical through the stream**; first difference rec+0x374 at tick 595 |
| flip (battle) | +0x7D7 (car-flag byte, bit 0x08, transient) at tick 241, after respawn | +0x1AC..+0x1F8 at tick 24 (battle-only fields; the battle record callback 0x8008C884 and 0x800AEB54 are loud stubs) | tick 66 | effect record from tick 86 (battle-overlay effects) |
| carcar | +0x7D7 at tick 514 (transient flag bit 0x08) | +0x374 at tick 257 | tick 42 | effect record identical until tick 581 |
| drop | identical | +0x374 at tick 281 | tick 66 | **everything compared identical for all 960 polls** |

Explained differences (not crash chain): rec+0x374..0x37F is written by 0x800930A4 through the
car draw callback 0x80093B20 (the record's +0x274 callback, run by the frame draw); the car-flag
bit 0x08 of car+0x7D4 is set by race_frame_players 0x800E847C (0x800E8B84) and cleared on the
game thread later in the frame (a one-tick schedule effect; the car's physics stays identical);
battle: 0x8008C884 (record callback) and 0x800AEB54 are other lanes' stubs (docs/077 sec. 6).
Remaining real differences found: the explosion (sec. 6) and the 0x8008EA10 stub (fixed).

## 4. V3 (gamecore/crash/test, run by gamecore/crash/test.sh)

`test/oracle_crash.c` = the physai oracle (docs/067 sec. 2) with these targets; states:
dumps/crash10/states (59 polls of the five captures) and, for 0x8008EA10's real calls, the
archived physai captures (dumps/physai, docs/067 sec. 9: cars skidding in the race frame
update -> 0x800B0180 -> 0x8008EA10). Real calls: crash detection inside 0x800E3724 (every car of
every state), the wreck timer inside 0x800E56F8 (IPA s4), the spawner inside 0x800FA9B4.
Designed perturbations (`test/gen_cases_crash.py`, each line commented): wheel load levels at
and around the three thresholds, body-impact corner counts 0-4, overspeed / spin at the
boundaries, human + 0x80142B00, modes 4 (stunt state) / 6 (overlay 0x803914B4), roof pairs and
the three roof exits; wreck states 0-4/-1, rec+0x359, delays exactly at 2.25 / 3.5; spawner
types 0-8 x speeds x humans x models x marks x colour classes x flag bits x fade byte.
`test/mutate_crash.py` (the physai method; PP_FRAME_ROM size mutants are frame-only).

| target | addr | differentials identical | ROM wrote bytes in | branch outcomes | mutants killed, ALL sites (`--per 100000`) | level |
|---|---|---|---|---|---|---|
| crash_detect | 0x800E0B20 | 1474/1474 | 507 | 106/106 100 % | 213/213 = 100 % (10 reviewed equivalent) | V3 |
| crash_wreck_timer | 0x800D138C | 550/550 | 77 | 18/18 100 % | 49/49 = 100 % (1 reviewed equivalent) | V3 |
| crash_effect_spawn | 0x8008EA10 | 3359/3359 (265 NOHIT: capture index beyond the calls of that frame) | 2923 | 138/138 100 % | 868/916 = 94.8 % (5 equivalent, 1 frame-only) | V3 |

Audit follow-ups (this pass): designed body-impact cases where the corner reduction decides the
crash (n = 3 / 4 corners, |car+0x10| just below / at / above the reduced limit, between the
true and a misread constant, corners exactly lim*K with a limit for which sqrt(x*x) == x in
f32), crash byte 2 / 0x641 set, car 1 with rec+0x359 / +0x35A split (rec stride), every roof
value exactly -700 alone, each roof pair alone at 3 / 5 / above 5, 0x2FC exactly [AC] / [B0];
type 6 / 7 trails with the previous point equal to the new one (zero length, f32 position
computed by the generator) and offset. `test/equivalent_mutants.txt` lists the reviewed
equivalents with reasons (pp_call argument counts beyond what the ROM callee reads; roof
values only compared as 0 < r / 2 <= r; `lim < m` -> `<=` where the block only lowers m).
The default sample (`--per 16`) is now stratified over the whole function body; the run is
throttled (`--jobs 3`, shared machine). Spawner survivors (48): own-frame slot offsets
(sp+0x2C4..0x2CC, sp+0x296: the oracle compares caller frames only), pp_call argument counts,
the speed boundaries v == 10 / 85 / 115 / 150 (no case sits exactly on them), car-flag bit
constants of the toggles (0x10, 0x80, 0x80000 + 1), the fade clamp 0x35, and the deletion /
flag argument of 0x8008B0D8 (model_transform_setup: no compared byte changes on these states).

Not reached: 0x8008FCC0 (trail length exactly 0: the previous trail point equal to the new
one). `test/scan_literals_crash.py`: no ROM-derived literals (lui/ori immediates written as
`hi << 16 | lo`).

## 5. RUSH_SELFTEST=crash (Rush2049-Mac/Sources/Game/SelfTest.swift)

The 'drop' wreck in the app: standalone start (TRACK 1, car 0), no input, the same 600 ft lift
when the car clock car+0x714 reaches the capture's value at its poke (-3.0167 s, pre-GO: a car
at rest is the same in the ROM and the standalone start, docs/075 sec. 4). Asserted against the
ROM capture (dumps/crash10/drop.crf.gz): crash byte at car clock 2.7167, wreck state 1 at
2.7333, respawn at 6.2500, the placement (1308.0338, 527.9786, 1867.6000) and the next three
positions within 0.01 ft (measured max dev 0.0004), live frames built between crash and
respawn, no faults, and the explosion (sec. 6; RUSH_SELFTEST_CRASH_EXPLOSION=0 reports it
without asserting). Result: PASS. Dispatch: one line in Sources/main.swift (outside
this lane's paths; the self-test cannot run without it). The landing x differs by 7.7 ft from
the ROM's (the airborne car's x drift before / at GO; not crash chain, not investigated).
`tools/gate/crash_drive.c` is the same run in C (development).

## 6. The explosion in the live renderer — and the gap that hides it

Emulator (drop wreck, screenshots at impact + 25 / + 55 polls): an orange fireball over a
yellow ground glow, then the burnt hulk with smoke. App (live mode, offscreen RenderHLE, via
`tools/gate/crash_render.sh` and RUSH_SELFTEST_DUMPDIR): only NEXPLOSIONG1 (a small glow) is
drawn; the effect record stays empty (-1). Cause, verified three ways: the explosion start
0x800AF06C registers callback objects (0x80090B68, 0x800908A0 via the free list 0x801392C8);
the game loop runs them in **PhysicsObjectList_Update 0x800B0868**, after UpdateActiveObjects
0x800F733C, right after the race state handler (ROM order: gamecore/boot/boot_spine.c);
**gcb_step never calls these two** (only race_frame_update, then the live prep / draw). With
them added after race_frame_update:

* crash_compare `--objects 1`: the effect record is filled at impact + 6 ticks with the ROM's
  handles and is identical to the ROM's for the whole jump / drop streams (table, sec. 3);
* `tools/gate/crash_render.sh --objects` (a private patched copy of gcb.c): handles at +6 ticks,
  freed at +48 (ROM +49), fire until respawn; the rendered live frames show the fireball + glow
  (c25) and smoke + flames (c55) as the emulator does.

**Applied** (by the coordinator, gcb.c, as `guarded_call0`): gcb_step now runs
UpdateActiveObjects 0x800F733C and PhysicsObjectList_Update 0x800B0868 after the race frame
update; RUSH_SELFTEST=crash asserts the explosion by default (4/4 entity handles + fire, 30
NEXPLOSIONG* objects drawn by the live renderer between crash and respawn): PASS.

**The fix** (gcb.c, applied by the coordinator; it changes every app session's
per-frame work, so the app gates must be re-run with it): in `gcb_step`, after
`guarded_call0(0x800FA9B4u, "race_frame_update", race_frame_update);` add
`pp_call_v(0x800F733Cu, "", "UpdateActiveObjects", 0);` and
`pp_call_v(0x800B0868u, "", "PhysicsObjectList_Update", 0);` (both PASS V2 generated ports).
Then RUSH_SELFTEST_CRASH_EXPLOSION=1 makes the self-test assert the explosion.

## 7. Stuck-car reset 0x800CF69C (exercised)

0x800CF69C (race frame update, once per game frame; decomp label "menu_controller_remap"
wrong) times a car whose speed car+0x3F0 stays below 25 (after 0x800CF604 accepts it and
car+0x7EC > [0x80124124]) from car+0x7D8; after 6 s (12 s with the input flag set) it calls the
camera 0x800C4F68(2, car, 1) and sets rec+0x358 = 2 / rec+0x359 = -1 / car+0x6CC = 1: the car
update then respawns it without a crash. Scenario `stuck` (TRACK 1, no input at all; trigger =
rec+0x358; dumps/crash10/stuck.*): the ROM resets at car clock 11.033 and places the car at
(1864.03, 534.00, 1868.60).
* crash_compare from 120 polls before (dumps/crash10/compare/stuck.txt): the player car record
  is identical through the reset and the respawn (first difference: the transient flag bit
  car+0x7D7 at tick 163, sec. 3); player record only the draw-pass field.
* standalone start (tools/gate/crash_drive.c, no input, 1000 ticks): reset at car clock 11.017
  (one tick earlier: the car rolled back to x 1952.0 vs the ROM's 1947.0 before GO, the known
  start drift of docs/075 sec. 5), placement (1864.034, 534.000, 1868.600) = the ROM's.

## 8. Commands

```
tools/gate/crash_emu_build.sh                                   # /tmp/m64-crash10
python3 tools/gate/crash_capture.py wall|jump|flip|carcar|drop|stuck  # -> $M64CRASH/cap/NAME.crf.gz
python3 tools/gate/crash_frames.py track dumps/crash10/wall.crf.gz --every 10
python3 tools/gate/crash_states.py                              # dumps/crash10/states
GC_BUILD_DIR=/tmp/crash10-build tools/gate/crash_compare.sh dumps/crash10/wall.crf.gz --from 1602 [--objects 1] [--rom 800AF06C:iifi]
GC_BUILD_DIR=/tmp/crash10-build tools/gate/crash_render.sh [--objects] /tmp/shots
GC_BUILD_DIR=/tmp/crash10-build sh gamecore/crash/test.sh       # oracle + literals
GC_BUILD_DIR=/tmp/crash10-build/crash python3 gamecore/crash/test/mutate_crash.py /tmp/crash10-build/crash/cases_crash.txt
RUSH_SELFTEST=crash [RUSH_SELFTEST_DUMPDIR=D] [RUSH_SELFTEST_CRASH_EXPLOSION=1] Rush2049-Mac/.build/debug/Rush2049
```
