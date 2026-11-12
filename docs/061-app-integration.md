# 061 — gamecore in the Mac app (play-testable build)

> **Current state (batch 12): read sec. P9 first.** The app has ONE view, the live renderer
> (docs/084): the game's own display lists, built by the decompiled frame code each game frame and
> drawn by RenderHLE. The extracted-mesh "stand-in" scene, its host chase camera, the view switch
> **G** / `RUSH_RENDER`, the camera key **C**, `RUSH_ORBIT` / `RUSH_CAMDIST` / `RUSH_INTERP` and the
> host-drawn race HUD are gone; `Rush2049-Mac/Legacy/` and `Resources/meshes/` are gone from the app
> (meshes: `tools/content/meshes/`). Every mention of them in P1..P8 and sec. 0..7 below is history
> The app now starts with the game's own power-on boot and menus (no host front end; the app sets
> `RUSH_BOOT=1` itself for that run, `RUSH_VENUE` is the developer quick start) and the keyboard produces every N64 button.
>
> **Update (pass 8 / snapfree: no RAM snapshots at run time) — read sec. P8 next**,
> then P7 (appfix: the walls "regression", the main thread modelled statement for
> statement and ROM-checked, blend mid-points, the app gate), P6, P5, P4, P3, sec. 0
> (pass 2). Where they conflict, the newer pass wins; sections 1–7 are the pass-1
> record. Every mention of `Resources/start/snap_*.gz`, `snap_menu_music.gz` or
> `Resources/frontend/` below is history: those files are development fixtures under
> `dumps/standalone/fixtures/` now.

## P9. Batch 12: the live renderer is the only view (docs/084)

What runs now (owner decisions docs/056 sec. 9 "One renderer" and "App cleanup"; details docs/084):

| piece | now | removed (history below) |
|---|---|---|
| view | the live renderer only: the decompiled frame code builds the game's F3DEX2 display lists every game frame; RenderHLE (`Sources/RenderHLE`) draws them, with draw-time interpolation (P6.2) | the stand-in scene (`SceneAssets.swift`, `Rush2049.metal`, `Interp.swift` pose blend, host chase / orbit camera) and the **G** switch between the two |
| HUD | the game's own HUD inside its frame DL | the host-drawn speedo / clock / minimap / LAP-POS block and its `gcb_hud_*` / `gcb_minimap_*` side channel |
| resources | `Rush2049-Mac/Resources`: `textures/<KEY>.png` (+ `aliases.json`), `models/<OBJ>.glb` replacements, `ui/`, `dev/`, `data/` (Resources/README.md) | `Resources/meshes/` (moved to `tools/content/meshes/`: content-tool data, the app never reads it), `Rush2049-Mac/Legacy/` (deleted; the pre-gamecore Swift approximation, never compiled) |
| starts | every venue / car from the game's own code (P8, docs/075) | RAM snapshots |

**Start (batch 12, owner decision docs/056 sec. 9):** `swift run` / the app boots the game from power-on
with its own decompiled spine (the former `RUSH_BOOT=1` path, P5.3): start-up screens, controller-pak
notice, title, the game's own menus, its SELECT TRACK / car select and race load. The host-drawn front end
(Swift title / MAIN MENU via `Sources/RushFrontend` / START GAME list / debug car + track selector /
results screen, `Frontend.swift`, the menu-music image of `menuAudio`) is removed. The default run is exactly
the validated `RUSH_BOOT=1` configuration: `GameCore.init` sets `RUSH_BOOT=1` before `gcb_init` unless
`RUSH_VENUE` or `RUSH_SELFTEST` is set, so `gcb_init` leaves out the snapshot-path hooks (`hi_sp_task`
0x8000DF80, `gc_sound_cmd_attach`); the quick start and the self-tests keep them (batch 12 audit fix). Developer quick start: `RUSH_VENUE=<key|index> [RUSH_CAR=n]` (straight into a race started by
the game's own code, docs/075; the xtrack prototype runs as `RUSH_VENUE=track1 RUSH_XTRACK=sf`).

Keys: the pad mapping (every N64 button, for the docs/054 codes) is the table in `Rush2049-Mac/README.md`
"Controls" (`Sources/Input/PadInput.swift`): arrows / WASD = stick + D-pad, and in a race (state word
0x801174B4 = 0x200000 / 0x400000) also A / B; X = A, Escape / Backspace = B, Return = START, Space / Z = Z,
Q = L, E = R, I / K / J / L = C-Up / C-Down / C-Left / C-Right. Host keys, quick-start race only: **R**
restart, **H** AI on/off, **P** pause, **F5** live / captured frame (`RUSH_HLE_LIVE=0` starts captured),
**F6** draw-time interpolation (`RUSH_HLE_INTERP=0` starts off). The old Esc selector and sec. 2's keys
(C orbit, X reverse, Q gear down, Z/Space only Z) are history.

Environment switches that remain: `RUSH_VENUE`, `RUSH_CAR`, `RUSH_AI`, `RUSH_AUTOPILOT` (test driver),
`RUSH_BOOT_SCRIPT` (scripted pad on the boot path), `RUSH_BOOT` (set by the app itself for the boot run), `RUSH_SHOT` / `RUSH_SHOT_QUIT`, `RUSH_SELFTEST=…`,
`RUSH_RESOURCES`, `RUSH_GUARD_CODE=1`, `RUSH_HLE_LIVE`, `RUSH_HLE_INTERP`, `RUSH_HLE_TRACE`,
`RUSH_SHOW_EXIT_GAME`, `RUSH_FIXEDSTEP`, `RUSH_PERF`, audio switches `RUSH_AUDIO*`. `RUSH_XTRACK` is a
development prototype (gated, off by default; not part of the gates). Gone: `RUSH_RENDER`,
`RUSH_ORBIT`, `RUSH_CAMDIST`, `RUSH_INTERP`, `RUSH_SCREEN`, `RUSH_AUTORACE`.

Self-tests (`tools/gate/app_selftest.sh`): physics, walls, interp (now the live view's `LiveBlendClock`
on real live frames), framesync, hleinterp, audio (not in the gate: `RUSH_SELFTEST=crash`, docs/078 sec. 5); XCTest `testRaceClock` replaces
`testRaceClockAndHud` (docs/084 sec. 1).

## P8. Pass 8 (snapfree): every start from the game's own code (docs/075)

* **Venues / cars**: `GameCore.load(venue:car:)` -> `gcb_standalone_start` (fork): power-on
  boot from the resources folder, the game's own menus to SELECT TRACK, the SELECT TRACK and
  car-select outputs (gamecore/race/race_menu.c, labelled scaffolding: the ROM statements of
  0x8038E5DC / 0x803A0FD8 / 0x803A1EAC / 0x803A3A1C on main-image state), the game's own state
  changes 0x80 -> 0x100 -> 0x40000 and race load, stop at the first race frame (0x200000). The
  session starts pre-GO on the grid (GO ~3.5 s later), not mid-race as the old images did.
  `Venue.snapshot` / `.note` are gone; `Venue.index` is the game's venue index.
* **Menus**: `loadMenuState` = the game's own main menu (field 410, the song the game started).
  **Front end**: `Frontend` loads its RAM slices from the game's own SELECT MODE state
  (`gcb_standalone_read`, field 530) and the string table through `fe_str`
  (`rom_strings.json` is gone). **Car names**: the game's data section
  (`gcb_resource_ram_read`, table 0x80110D70).
* **HOST** (new): the fork + pipe, a 6-entry cache of start states, finishing the gfx task the
  boot left in flight at the stop point (sec. 2 of docs/075), the pad script timings.
* **Validation**: first race frame vs the emulator after the same menu choices, all 19 venues +
  12 more cars, every range classified (docs/075 sec. 4); key structures byte-identical; drive
  after GO matches the emulator (sec. 5). Real differences fixed on the way: control mapping
  (0x800D7E88(0)), battle team colours (0x800B2928(1) in the car-select set-up), 0x8013A074 in
  stunt / battle, BATTLE rec+0x42 / table 0x80110E78, the skipped 0x100 state change.
* **Self-tests / swift tests** adapted to the grid start (docs/075 sec. 5); walls references
  re-derived and ROM-checked with tools/gate/walls_rom.sh from the new start.
* tools/gate/main_thread_oracle.sh runs on the fixture images (`dumps/standalone/fixtures/start`).

## P7. Pass 7 (appfix): walls, the main thread, blend mid-points, the app gate

Build dir `GC_BUILD_DIR=/tmp/appfix-build6`. Evidence: `dumps/render/appfix/`
(gitignored, local). Gate: **`tools/gate/app_selftest.sh`** (P7.5).

### P7.0 Boot gate (tools/playable/run --modes)

Start (`dumps/render/app_gate/fix_start/modes_table.txt`) and end (`fix_end/`):

```
mode         fields  frames   first_own_stub_field   first_own_stub stubs  final_state
attract      1800    291->292 -1 -> 602              - -> 0x800F6AB8 ?->2  0x00000008(DIED) -> 0x00000008 (other lanes' tree changed meanwhile; not linked to anything this pass touched)
battle       2400    203      422                    0x80394DD8   5      0x00000080
menu_audio   1800    892      -1                     -            0      0x00000800
menu_options 1800    892      -1                     -            0      0x00000200
menu_video   1800    243      502                    0x8010F218   1      0x00001000
obstacle / race / stunt: as battle (203 frames, field 422, state 0x80)
title_menu   1200    591      -1                     -            0      0x00000010
title        900     439      -1                     -            0      0x40000000
```

Title: full run, 0 own stubs. Every mode's frames-before-first-stub >= its start
value; race / stunt / battle / obstacle reach state 0x80 as at the start. The
runner links nothing this pass changed (gcb.c, gamecore/render tools, tools/gate).

### P7.1 The walls "regression" is the ROM: the car-reset check now runs

`RUSH_SELFTEST=walls` failed on battle 1 ((-137.93, -13.73, 41.15) vs docs/067's
(-520.37, -13.73, 231.39)) and Track 2. Bisect (harnesses: `dumps/render/appfix/bisect_w.c`,
`tools/gate/walls_rom.{c,sh}`):

| run | battle1 t=880 | track2 t=880 |
|---|---|---|
| current gcb.c + current library | (-137.93, -13.73, 41.15) | (1601.18, 150.45, -2585.90) |
| `GCB_NO_FRAMESYNC=1` / `GCB_AUDIO_SNDCMD=0` / `RUSH_HLE_LIVE=0` / `RUSH_AUDIO_DRIVE=0` (each, and combined) | same | same |
| **docs/067-era gcb.c** (`/tmp/walls/newapp/gcb.c`) + current library | same | same |
| docs/067-era gcb.c + docs/067-era library | (-520.37, -13.73, 231.39) | (1706.22, 150.52, -2699.61) |

So no gcb.c change of batch 8 moves the cars: the library does. A watchpoint on
the player car's position: at tick 538 car_update 0x800E56F8 -> **race_car_reset
0x800E543C(2, 0) -> race_respawn_place**, requested by record +0x358 = 2 / +0x359 =
0xFF, which **0x800CF69C** (the per-frame car-reset check run from
race_frame_update; the decomp calls it "menu_controller_remap") wrote at tick 537.
Batch 8's ported lane fixed that function's car-loop bound (`wave2/ui/overrides/
menu_controller_remap.c`: the count is the s8 at 0x80152744; the old attempt read
0x80152544 = 0, so no car was ever reset — found on the very wall states of
docs/067). The player sits against a wall from tick ~140; the game's stuck-car
logic re-places it after ~400 ticks and it drives off. That is ROM behaviour:

| check (`tools/gate/walls_rom.sh`, 5 venues, every 20th tick, 4 decimals) | result |
|---|---|
| `ROM=800CF69C,800E543C:ii,800C5644:iii` (reset check, car reset, face contact as ROM code in mipsi) | **identical trajectories** to the production ports in all 5 venues (`walls_port.txt` == `walls_rom_reset_contact.txt`; 2250 / 44 / 107,656 ROM calls) |
| control `NOOP=800CF69C` (no reset check: the tree docs/067 measured) | docs/067's t=880 column exactly: (-520.3681, -13.7293, 231.3859), (1706.2159, 150.5204, -2699.6057), the other three unchanged |

Bisecting "until walls match docs/067" would mean reintroducing the 0x80152544 bug:
not done (owner rule: model the ROM). Instead **the walls self-test now asserts the
ROM-checked positions** (0.01 per axis; it already asserted positions since P6.3,
plus inside-the-venue and 0 faults), and prints the docs/067 deviation for
reference:

| venue | t=880 reference (ROM-checked) | docs/067 (no reset check) |
|---|---|---|
| battle1 | (-137.3904, -13.7297, 39.4852) | (-520.37, -13.73, 231.39) |
| battle4 | (365.9802, -10.7963, -445.6975) | same |
| obstacle1 | (5252.1548, 160.6477, -3731.0776) | same |
| stunt1 | (750.5321, 0.5161, -387.2613) | same |
| track2 | (1599.5385, 150.4432, -2585.5679) | (1706.22, 150.52, -2699.61) |

(battle1 / track2 differ from the bisect rows above by the frame phase of P7.2.)

### P7.2 The main thread, statement for statement (world_trigger_activate 0x800EE5DC)

gcb.c's three hand-played fragments became one handler, `main_thread_msg`, that
follows the ROM disassembly (`tools/playable/mdis.py 0x800EE5DC fn`):

| | before (P6) | now (ROM) |
|---|---|---|
| done message (type 2) toggle | 0x80115BCC (a word that holds 6 on every start image: it went 6 <-> 7) | **0x801161CC** (800EE774 `lui t7,0x8011; lw t7,0x61CC(t7); xori; sw 0x61CC(at)`) |
| retrace (type 1) | always taken | taken iff osViGetNextFramebuffer == osViGetCurrentFramebuffer (the VI contexts `__osViCurr/__osViNext->framep`, 0x8002C460/4) && !(s8)0x80035471 && !(s8)0x80035470 && !(s8)0x80035472 && sc+0x27C (0x8002EB64) != 0x8002EB98 && *0x80114730 < 2 (unsigned) |
| taken branch | begin, 0x80035470 = 1, "osJamMesg" | 0x80151AE0 = 0, begin 0x800EDDC0, 0x80035470 = 1, **osSendMesg** 0x800075E0 (0x8002ECC0, 0x80142D90, block 1) |
| 0x80151AE0 | not modelled | `+= 1` on every retrace, taken or not (every field: the scheduler is created with numFields 1) |
| 2750 / unknown types | as ROM | as ROM (type 4, pre-NMI, ends in a spin loop: counted, not run) |

Scheduling (HOST, unchanged in kind): the frame sync's blocking wait is where the
main thread runs (its queue, then this field's retrace); a wait whose retrace is
not taken leaves the queue empty and the receive's block policy reports it
(`gcb_framesync_notaken`, 0 in every run). The game thread's CPU time stays the one
host assumption (2 fields per frame), now **checked**: on the field between two
frames gcb evaluates the ROM condition and counts it if it would have been taken
(`gcb_framesync_early`, 0 in every run: 0x80035471 = 1 there).

**Frame phase from the ROM.** Every start image has the game thread parked in the
wait (0x80035470/71/72 = 0), RSP depth 1, field count = frame-end copy + 1, no swap
pending, and the field's retrace message (sc, type 1) still in the main queue. The
ROM therefore begins the next frame at once; P6 began it at tick 2 (its first
osScDeltaTime was 3 fields). The phase is now the first tick whose retrace branch
is taken (tick 1 on all six images), then every 2nd tick: the field delta is **2
from the first frame** (framesync: 2 x 300). Still one field later than the ROM
(field 0 of the image, which no tick represents); the image's queued retrace is
consumed in the first wait, not taken there (0x80035472 is already 1). Not modelled
(platform): osViSwapBuffer and the VI context swap (the HLE renderer presents).

**ROM oracle** `tools/gate/main_thread_oracle.{c,sh}`: one message in the main queue
of a real start image (track2, battle1, stunt1, obstacle1), then gcb's handler
(`gcb_test_main_thread_msg`, ROM statements only; begin / end = production ports)
vs **0x800EE5DC itself in mipsi** (its osRecvMesg, conditions, VI calls, begin /
end, osSendMesg all ROM code; only osStartThread / osStopThread go to the host shims
as in rdl_frame_oracle; parked waiters detached on both sides). 20 designed cases
per image: retrace with each of the six conditions false in turn (incl. depth
0xFFFFFFFF unsigned, 0x80035472 = 0x80 signed byte), all true, 0x80151AE0 near
overflow taken / not taken; done message at depth 1 / 0 (wraps) / index 1; 2750 at
index 0 / 1 / render flag 1 / depth 0xFFFFFFFF; unknown type.

| check | result |
|---|---|
| all 8 MB identical after each case | **80/80** |
| ROM branch outcomes of 0x800EE5DC reached | **19/20** (the one left: 0x800EE618 taken = type 4, the spin loop) |
| mutation (`tools/gate/mutate_main_thread.py`, 24 mutants: the old toggle address, toggle ^2, no depth +-1, frame index not flipped / forced, each retrace condition dropped or altered, signed depth, 0x80151AE0 not reset / not counted, no begin / end, 0x80035470 not set, message / queue swapped, type confusion) | **24/24 killed** (the "render flag kept" mutant survived the first case set; the 2750-with-render-flag-1 case was added for it) |

`RUSH_SELFTEST=framesync` now also asserts, per game frame: 0x8015F72D flips, the
live task alternates between the two task records (0x80156BF0 / 0x80156C70), the
done toggle 0x801161CC flips once (the previous frame's task), 0x80115BCC keeps its
value, 0 waits not taken, 0 early fields, the phase found, field delta 2 from the
first frame. **Deleting the frame-index flip now fails it** (frame index wrong 150,
task not alternating 298; checked with the mutated gcb.c built into the app), and
the oracle kills the same mutant.

### P7.3 Blend mid-points vs an independent reference (task item 3)

`tools/render/test_blend_mid.c` (docs/065 sec. 17.6): double-precision log/exp-map
reference of the 17.2 contract on every blended vertex at six t in (0, 1), plus five
designed perturbations; **0 vertices outside 2e-4** on the three archived pairs
(worst 1.4e-5). `tools/render/mutate_blend.py`: **28/28 mutants of the blend math
killed by test_blend_mid alone** (test_blend's endpoint checks alone: 10/28).

### P7.4 Changes

| file | change |
|---|---|
| `Rush2049-Mac/Sources/GameCoreBridge/gcb.c` | main_thread_msg (P7.2), ROM retrace condition + phase, 0x801161CC, osSendMesg, 0x80151AE0; `gcb_framesync_notaken/early/phase`, `gcb_main_thread_counts`, `gcb_test_main_thread_msg` (gcb.h) |
| `Sources/Game/SelfTest.swift` | walls: ROM-checked references, faults asserted, PASS line; framesync: P7.2 assertions |
| `tools/gate/` (new) | `app_selftest.sh`, `walls_rom.{c,sh}`, `main_thread_oracle.{c,sh}`, `mutate_main_thread.py` |
| `tools/render/` | `test_blend_mid.c`, `mutate_blend.py` |
| `gamecore/render/` | Makefile `blendmid` (BLEND_SRC for mutants), test.sh step 16b |

### P7.5 The app gate: tools/gate/app_selftest.sh

`GC_BUILD_DIR=/tmp/<key>-build6 tools/gate/app_selftest.sh`: builds the app's
gamecore library into $GC_BUILD_DIR (`scripts/build_gamecore.sh`) and the app,
makes the resources folder if missing, runs `swift test`, `RUSH_SELFTEST` =
physics, walls, interp, framesync, hleinterp, audio, the main-thread ROM oracle and
(when the archived live pairs exist locally) test_blend_mid; logs under
`$GC_BUILD_DIR/gate/app_selftest/`; summary of every step; **exit != 0 on any
failure** (a failed build stops it). `--quick` skips hleinterp / audio (not for
gates). This pass, end of work: **ALL PASS** (13 steps, 85 s; swift test 12/12;
`dumps/render/appfix/app_selftest/`). `gamecore/render/test.sh`: ALL PASS (80 PASS
lines, incl. 16b).

### P7.6 ROM logic vs stand-in (pass 7 changes)

| piece | state |
|---|---|
| main thread message handling (0x800EE5DC) | **ROM** statements (ROM-oracle 80/80, 19/20 outcomes, 24/24 mutants); WHEN it runs = HOST scheduling |
| frame phase | **ROM** condition decides the first frame; the 2-field cadence = HOST CPU-time assumption, checked every field |
| VI framebuffer swap | not modelled (platform; HLE renderer presents) |
| walls reference | ROM code (mipsi) for 0x800CF69C / 0x800E543C / 0x800C5644 == production ports |

### P7.7 For other lanes

- **physai (docs/067 sec. 10):** the "port t=880" column for battle 1 and Track 2
  was measured before the batch-8 fix of 0x800CF69C (no car was ever reset); with
  the ROM's reset check both cars are re-placed after sitting at the wall
  (battle 1 at tick ~538). `NOOP=800CF69C tools/gate/walls_rom.sh` reproduces the
  old numbers; the ROM-checked ones are in P7.1.
- **loop (wave2/loop world_trigger_activate, 0x800EE5DC):** the generated port
  toggles **0x80115BCC** in the type-2 branch; the ROM toggles **0x801161CC**
  (800EE774..800EE78C). Its oracle row (4/6 outcomes) never reaches type 2.
  `tools/gate/main_thread_oracle.c` has ready-made type-2 cases. Same file: the
  call at 0x800075E0 is osSendMesg (label says osJamMesg; behaviour unaffected).
- **ui / port lane:** the 0x800CF69C fix is confirmed end to end against ROM code
  (P7.1).

## P6. Pass 6 (batch 8): HLE interpolation, the ROM frame sync, audit fixes

Build dir `GC_BUILD_DIR=/tmp/app-build6`. Evidence under `dumps/render/app_b8/`
and `dumps/render/app_gate/b8_{start,end}/` (gitignored, local). Renderer side:
docs/065 sec. 16.9 and 17.

### P6.0 Boot gate (tools/playable/run --modes)

Recorded before any change (`app_gate/b8_start/modes_table.txt`) and after
(`app_gate/b8_end/`):

```
mode         fields  frames   first_own_stub_field   first_own_stub      stubs  final_state
attract      1800    291      -1                     -                   ?      0x00000008(DIED)   (unchanged)
battle       2400    203      422                    0x8039842C -> 0x80397AD8   1 -> 5   0x00000020
menu_audio   1800    892      -1                     -                   0      0x00000800
menu_options 1800    892      -1                     -                   0      0x00000200
menu_video   1800    243      502                    0x8010F218          1      0x00001000
obstacle / race / stunt: as battle (203 frames, field 422)
title_menu   1200    591      -1                     -                   0      0x00000010
title        900     439      -1                     -                   0      0x40000000
```

Title: full scripted length, 0 stubs. Frames before the first own stub: equal
to the start value in every mode (203 / 243 / 892 / 591 / 439). The first stub of
the four mode scripts moved from 0x8039842C to 0x80397AD8 players_entry_layout
(then 0x80396FA0, 0x80394DD8, 0x800D91A0, an indirect call at 0x803A9EEC) at the
same field because another lane ported 0x8039842C meanwhile; this pass touched
nothing the runner links (gamecore/boot, gamecore/ported). `other_lanes.txt`
got a status note: none of its five audio entries is reached; the players-screen
stubs are the playable worklist's own.

### P6.1 gcb_step runs the ROM frame sync 0x800C9AE0

P5 called only its callee viUpdateTime. Now per game frame (every 2nd tick):

1. the frame sync port 0x800C9AE0 (game_mode_handler, production dispatch): render
   flag 0x80035472 = 1, jams message 2750 into the main queue 0x8002ECF8, drains and
   then **blocks** on 0x8002ECC0. A wrapper on osRecvMesg 0x80007270, installed only
   while the port runs, is the scheduling point: the main thread runs there —
   consumes 2750, frame begin 0x800EDDC0 (world_trigger_activate 0x800EE5DC's
   retrace branch), 0x80035470 = 1, jams 0x80142D90 (0xABF) into 0x8002ECC0 — then
   the shim receives it and the port continues: 0x80035471 = 1, 0x80035470 = 0,
   0x801497F4 = gfx cursor, **viUpdateTime**, **process_inputs 0x800C997C**, 0x800C9528;
2. race_frame_update 0x800FA9B4 (HOST call site as before);
3. prep 0x800B811C + draw 0x800A04C4 (live);
4. the main thread's reaction to the next frame sync's 2750, applied right after
   the draw as on the N64 (the game thread posts it immediately): render flag 0,
   frame end 0x800EDACC, frame index 0x8015F72D ^= 1, RSP depth 0x80114730 += 1, the
   task completed (P5), its done message (type 2) handled: 0x80115BCC ^= 1,
   0x80114730 -= 1. The port's own 2750 is then only consumed.

Changes against P5: process_inputs now runs once per game frame from the frame sync
(its only ROM callers are game_mode_handler, game_loop and control_settings), not
per tick from gcb (kept per tick only for gcb_step without GCB_STEP_RACE); the frame
index alternates (P5 built every frame into buffer 0); the frame begin runs before
race_frame_update (ROM order) instead of after. Not modelled: 0x80151AE0 (retraces
since the frame begin; no ported reader) and the VI framebuffer conditions of the
retrace branch (taken every game frame). Dev switch `GCB_NO_FRAMESYNC=1` = no frame
sync at all.

`RUSH_SELFTEST=framesync` (T2, 600 ticks, live, AI on):

| | stray opcode byte at 0x803417E0 | field delta (osScDeltaTime / s per field) | frame syncs / served waits / live frames |
|---|---|---|---|
| default | **0 ticks** (word stays F2xxxxxx) | 2 ×299 (first frame 3: the start image's phase) | 300 / 300 / 300, 0 faults |
| `GCB_NO_FRAMESYNC=1` (control) | 597 ticks, first at tick 4 (`F32E8000`, docs/073 sec. 8) | raw counter 11666… | — |

The check discriminates; the stray word is gone. (0x8002EB98 itself holds the raw
counter again after each frame end — the ROM's frame end stores it there; the
delta is read from osScDeltaTime.) Shim notes seen: the start images caught the
game thread parked on 0x8002ECC0 ("waiter left parked"), as expected.

### P6.2 Draw-time HLE interpolation (owner decision)

`HLEView` (Renderer.swift) keeps the last two live frames (RDLF blob + the
gamecore/render blend copy from `gcb_hle_build_ex` + the gcb tick each frame was
ended at, `gcb_live_frame_tick`) and, at every display refresh (60/120 Hz), draws
the newer frame with its vertices from `gcb_hle_blend_verts(prev, cur, f)`:
f = (T − lag − tick_cur) / (tick_cur − tick_prev), T = gcb ticks + the tick
accumulator's fraction (Game.pullState → `renderer.presentTick`), lag = EMA of
the measured arrival lag of built frames. Matching (object identity → matrix-pool
slot → nearest instance), TRS/quaternion blending of the modelview and the
camera, HUD / 2D / pop-in / snap rules: docs/065 sec. 17. No blend for captured or
boot frames, across loads (`gcb_session`), in fixed-step runs (screenshots draw the
newest frame exactly) or when off (I key, `RUSH_HLE_INTERP=0`). The label shows f
and the match counts; `RUSH_HLE_TRACE=interp` logs them.

| check | result |
|---|---|
| `RUSH_SELFTEST=hleinterp` (T2, stunt 1, battle 1; 79 pairs each) | t = 1 byte-identical to frame N+1's RDLF vertices (33.9 MB compared, 0 differ); t = 0 bit-identical to frame N on 655,112 identical-geometry vertices; t = 0.25/0.5/0.75 finite; **all 8 MB identical after each of 160 ticks with and without interpolation** (control: two runs without agree) — PASS ×3 |
| offscreen images, first pair | t = 1 == frame N+1 pixel for pixel (3/3); `docs/061-p6-hle-interp-stunt1.png` (N, t = 0.5, N+1) |
| `tools/render/test_blend` (render test.sh step 16) | 11/11 checks on each archived pair (endpoints, HUD rects, teleport, camera cut, pop-in, self-blend, purity) |
| app, T2 live, 10 s | 73–102 of every 120 refreshes blended (the others hold f = 1 until the next build has decoded its textures), arrival lag about 1.1 ticks |
| `swift test` | 12/12 (new `testHLEInterpolationEndpoints`) |

### P6.3 Audit fixes

| finding | fix | evidence |
|---|---|---|
| walls self-test asserted only min y | asserts each venue's tick-880 position == docs/067 sec. 10 "port t=880" within 0.01 per axis (table rounding 0.005 + margin) plus inside | 5/5: max deviation 0.0037–0.0049 (the table's rounding), exit 0 — with the frame-sync change |
| race-clock set "kills trunc->lrint in every case it claims" was only shown for the set | `mutate_live.py --claims` runs each `_trunc` case alone against the mutant; the old 0.0006 s case did **not** kill it (ms byte stays in the clock's stack frame); replaced by 0.0096 s (hundredths) + 599.9996 s (tens of minutes), old line kept unclaimed | 4/4 pairs killed (docs/065 sec. 16.9), render test.sh step 14b |

### P6.4 The four sound STUBs (task item 4): dropped

The audio lane documents the sound-command thread func_800992AC (docs/063 sec. 11,
hand port VALIDATED 468/468) and its snapshot-path host model in gamecore/audio
(`gc_sound_cmd_attach` / `gc_sound_cmd_drain`, `gc_audio_vi_tick` now drains it,
`gc_audio_vi_reset`); docs/063 lists "the app does not call gc_audio_vi_tick yet"
as open. The P5 "handle 0x2" faults of 0x800E0050 / 0x80091E5C / 0x80091F34 /
0x80091CA4 were that thread never running (the 128-block command pool ran dry,
func_80091B00 returned NULL; audio_thread.c). Now:

- `gcb_init` (snapshot path, not boot) calls `gc_sound_cmd_attach()` last;
- the audio side per tick is `gc_audio_vi_tick()`, and `gc_audio_vi_reset()` runs
  at every load (replaces gcb's own copy of the sequence and its carry);
- the four STUB entries, `GCB_SOUND_STUBS_OFF` and their comments are deleted from
  gcb.c (`GCB_AUDIO_SNDCMD=0` = the P5 sequence without the thread, dev only).

| check | result |
|---|---|
| walls, 5 venues x 900 ticks, production ports of the four | **0 faults** (P5: 400–800 per run); positions == docs/067 (max dev 0.0049) |
| `RUSH_SELFTEST=audio` vs `tools/audio/native/prove.sh 2400` (PASS) | **byte-identical** native48.wav (7,683,180 bytes) |
| app, T2 live, 10 s, CoreAudio recorded | 584 audio tasks in 583 ticks, underrun 0, dropped 0, 0 faults |
| every self-test / `swift test` | exit 0 ×6 / 12 of 12, 0 faults |

### P6.5 Checks

| check | result |
|---|---|
| `RUSH_SELFTEST=physics / interp / walls / audio / framesync / hleinterp` | exit 0 ×6 (`dumps/render/app_b8/selftest_*.txt`) |
| `swift test` | 12/12 |
| `gamecore/render/test.sh` | ALL PASS (77 PASS lines; steps 1–13, 14b, 15, 16) |
| `tools/playable/run --modes` | P6.0 |

### P6.6 ROM logic vs stand-in (pass 6 changes)

| piece | state |
|---|---|
| frame sync | **ROM** 0x800C9AE0 port (viUpdateTime, process_inputs, 0x800C9528); the main thread's statements around it HOST-sequenced (thread scheduling), their bodies ROM (frame begin / end ports) |
| HLE interpolation | HOST presentation on the interpreted frames (never in game memory) |
| sound calls 0x800E0050 / 0x80091E5C / 0x80091F34 / 0x80091CA4 | **ROM** production ports (STUBs removed); the sound-command thread's scheduling = the audio lane's host model (gc_sound_cmd_attach) |

### P6.7 For other lanes

- **race / battle:** an opponent car (`CAR3FRAME1`) is emitted on every third game
  frame only, on Track 2 and battle 1 through gcb (also with `GCB_NO_FRAMESYNC=1`
  and without the gfx-thread toggles, so not from this pass): check against the
  ROM. Every live frame of a run can be saved with
  `RUSH_SELFTEST=hleinterp RUSH_SELFTEST_DUMPALL=<dir>` (8 MB + trailer each).
- **audio:** the app now calls `gc_audio_vi_tick` / `gc_audio_vi_reset` and
  `gc_sound_cmd_attach` (docs/063 sec. "Not done" item 1 can go); the four sound
  STUBs are gone (P6.4).
- **frontend / boot:** the four mode scripts now stop at 0x80397AD8 players_entry_layout (field 422).

## P5. Pass 5: walls, music, the game's own boot in the app, audit fixes

Build dir `GC_BUILD_DIR=/tmp/app-build6`. Evidence archived under
`dumps/render/app_*` (gitignored, local). Screenshots `docs/061-p5-*.png`
(local only, gitignored).

### P5.0 Boot gate (tools/playable/run --modes)

Recorded **before any change** (`dumps/render/app_gate/start/`): every mode
`frames before first own stub = 0`, first "own" stub 0x80020598 at field 1;
title 900 fields, 3 such stubs. Those three (0x80020598, 0x80010840,
0x8001536C) are MusyX start-up functions newly reached because the audio lane's
port of 0x800A5D34 audio_threads_init now runs (wave2/musyx override); they
are VACUOUS in wave2/musyx and kept out of production — the audio lane's, so
`tools/playable/other_lanes.txt` was out of date. With them listed the start
value is the docs/072 table (172 frames per mode, title -1).

**After** (`dumps/render/app_gate/end/modes_table.txt`, other_lanes.txt updated
honestly; the boot lane added scripts and fields meanwhile):

```
mode         fields  frames   first_own_stub_field   first_own_stub stubs  final_state
attract      1800    291      -1                     0x00000000   ?      0x00000008(DIED)   (new script; dies at field 601, docs/072 sec. 5)
battle       2400    203      422                    0x8039842C   2      0x00000020
menu_audio   1800    892      -1                     0x00000000   1      0x00000800
menu_options 1800    892      -1                     0x00000000   1      0x00000200
menu_video   1800    243      502                    0x8010F218   2      0x00001000
obstacle     2400    203      422                    0x8039842C   2      0x00000020
race         2400    203      422                    0x8039842C   2      0x00000020
stunt        2400    203      422                    0x8039842C   2      0x00000020
title_menu   1200    591      -1                     0x00000000   1      0x00000010
title        900     439      -1                     0x00000000   0      0x40000000
```

Title: full scripted length, **0 stubs**. Every mode >= its start value (0, and
172 with the corrected list). other_lanes.txt now also lists 0x800178B0 (MusyX
sequence constructor, wave2/musyx UNTESTED, reached at field 302 when START on
the title starts music) as the audio lane's. Nothing under gamecore/boot or
gamecore/ported was changed by this pass.

### P5.1 Walls (face contact 0x800C5644 live in the app)

The merged production library carries `phys_face_contact` (physai lane,
docs/067 sec. 10; `hand/physai_adapters.c`), so `./build.sh` makes it live.
`RUSH_SELFTEST=walls` (new; exit 0) runs the docs/067 end-to-end case inside
the app (AI on, full throttle, 900 ticks; stunt 1 stick +50 from tick 200):

| venue | app, tick 880 (ROM x, y, z) | speed | faults | docs/067 port t=880 |
|---|---|---|---|---|
| battle1 | (-520.37, -13.73, 231.39) | 2.0 | 0 | same |
| battle4 | (365.98, -10.80, -445.70) | 160.3 | 0 | same |
| obstacle1 | (5252.15, 160.65, -3731.08) | 30.3 | 0 | same |
| stunt1 | (750.53, 0.52, -387.26) | 133.9 | 0 | same |
| track2 | (1706.22, 150.52, -2699.61) | 1.7 | 0 | same |

Bit-identical to the physai lane's harness, and unchanged by this pass's
frame-sync / audio changes. Screenshots (`RUSH_VENUE=<v> RUSH_AUTOGAS=1`,
frame 880): the car sits against the wall in every venue
(`061-p5-walls-{battle1,battle4,stunt1,obstacle1,track2}.png`, plus
`061-p5-walls-battle1-hle.png` = the game's own frame via HLE live).

### P5.2 Audio: the decompiled MusyX engine plays in the app

- `gcb_step` runs the audio side once per tick, before the sim (the audio thread
  outranks the game threads): the `gc_audio_vi_tick` sequence (audio_thread.h:
  scheduler audio tasks, AI interrupts at the DAC rate, retrace -> MusyX frame
  callback 0x80013DEC, DMA list, RSP stage -> mixer -> ring). gcb owns the
  AI-interrupt carry and restarts it with every start image (the library's
  carry is a function-local static: two runs from one image in one process
  differed — found by the stronger interp check, P5.4). `gcb_audio_vi_tick()` =
  the same without the sim (menus). The 0x8000DF80 RSP hook sends audio tasks
  to `gc_audio_sp_task_start`. Pending messages a start image caught are handled
  at load (`audio_resume`, same order as tools/audio/native).
- **Resources folder serves the cartridge.** `tools/playable/make_resources.py
  Rush2049-Mac/Resources` installed `Resources/data` (187 files, never committed:
  `Rush2049-Mac/.gitignore`). `gcb_resources_init` maps `boot.bin` and every
  raw resource of MANIFEST.txt into the PI (`gc_pi_map_file`): the MusyX sample
  streamer's KSEG1 reads land in `009.bin` (the raw sample bank). No ROM image is
  opened; audio is driven only when the folder is mapped.
- **Menus**: the app loads `Resources/start/snap_menu_music.gz` (main menu, song
  6 = `dumps/musyx/rec/menuwav/rdram_f02400`, the native proof's start state;
  `scripts/make_snapshots.sh`) and runs one audio VI frame per 1/60 s tick.
- **Race**: the live gfx task the frame end 0x800EDACC submits used to stay in
  the scheduler's 8-entry task queue (nothing ran it), so after 8 game frames
  the audio thread could not post its task (race music stopped after 16 tasks).
  gcb now completes that task as `__scTaskComplete` does (HOST: the HLE renderer
  is the RCP): out of the queue, done message to its queue. 120 ticks = 120 audio
  tasks on T1, T2, T4, battle 1, stunt 1, obstacle 1.
- **AudioOutput**: jitter buffer (start at 50 ms queued; a callback that cannot
  be served whole outputs silence and re-primes, so the stream is never split),
  `RUSH_AUDIO_REC=file.wav` records what the device pulls, `RUSH_QUIT_AFTER=s`.

Proof (`scripts/check_audio.sh`):

| check | result |
|---|---|
| tools/audio/native/prove.sh 2400 (audio lane) | PASS: SFD gate 4595/4595 blocks identical, 48 kHz metrics PASS, 0 stubs |
| `RUSH_SELFTEST=audio` (the app's path headless, 2400 VI frames) | **byte-identical to the proof's native48.wav** (7,683,180 bytes), 2401 tasks, 0 faults, 20x real time |
| the app itself, 45 s on the menus, CoreAudio 48 kHz, recorded, first 40 s vs the emulator's RSP output (tools/audio/rec/check.py) | **PASS**: env_r 0.997, env 0.15 dB, spec 0.999 / 0.997, onsets 143/143 at 0 ms, pitch 0.36 cents (same as the native proof); underrun fill 0, dropped 0 |
| race (T2, 20 s live) | non-silent, RMS 0.25–0.34 per second, 1176 tasks in 1175 ticks |

Before the jitter buffer the live recording had 18,290 frames of underrun fill
and failed the envelope gate (0.61); that is why it exists. Found on the way
(audio lane): the native output itself clips (peak 2.148, 21,764 clipped
samples in 40 s, identical in the proof).

Still STUB (labelled): the four sound calls 0x800E0050 / 0x80091E5C /
0x80091F34 / 0x80091CA4. Measured with the engine running: their production
ports fault on handle 0x2 400–800 times per 900-tick run in every venue
(`GCB_SOUND_STUBS_OFF=1` dev switch). In the boot path (P5.3) they are not
installed. Owner: audio / vehicle lane.

### P5.3 RUSH_BOOT=1: the game boots from its own main loop in the app

`gcb_boot_start(resources)` runs gamecore/boot `boot_run` on a host thread
(16 MB stack); the host gives only hardware (boot.h hooks): one VI field per
app tick (`gcb_boot_tick`, wall-time 60 Hz; the boot thread waits in the
retrace hook), pad 1 = keyboard (`gcb_set_pad`), **audio SP tasks ->
`gc_audio_sp_task_start`** (mixer -> AudioOutput), gfx SP tasks -> a copy of
the mirror taken when the scheduler starts the task -> the HLE feed (source 3,
interpreted off-thread like a live frame). Exclusive per process (boot_run
installs blocking OS entries); the sound STUBs and the 0x8000DF80 hook are not
installed. `RUSH_BOOT_SCRIPT=tools/playable/scripts/<x>.txt` replays a runner
script (unattended screenshots).

| | |
|---|---|
| ![title](061-p5-boot-title.png) field 249: the game's controller-pak screen, its own frame (77 draws) | ![menu](061-p5-boot-mainmenu.png) field 600: START GAME menu (title_menu script) |
| ![race 1790](061-p5-boot-race-1790.png) race script, field 1790: options screen (state 0x200; the script's row choice is unverified, docs/072) | |

Debug line (boot): field, game frames, state, gfx / audio tasks, stubs (0 on
these runs). Audio tasks under boot: **0** so far — the booted game has not
posted an audio task yet (audio lane: MusyX start-up under boot_run).

### P5.4 Live-lane audit fixes

| finding | fix | evidence |
|---|---|---|
| race clock trunc.w.s vs rounding untested (rdl_hud.c) | 3 oracle cases (59.9996 s: trunc `00:59.99` vs round `01:00.00`; 9.9996 s; 0.0006 s) + mutation operator trunc -> round | 65/65 oracle cases; the trunc->round mutant is **killed** by clock_59.9996s_trunc (docs/065 sec. 16.8) |
| stale dumps/render/live/mutate_live.txt | rerun on current sources | 236/295 killed, 59 survivors listed |
| SelfTest.interp compared final positions only | FNV-1a 64 of all 8 MB after each of 120 ticks, with vs without queries, plus a control (two runs without queries) | first run of the new check FAILED (control too): the audio AI carry static (P5.2) and the 2-tick phase counted since process start; both now reset per start image; `RUSH_SELFTEST=interp` exit 0 |
| rdl_tmem.c LOADTILE wrap | hardware order: rows to `& 0xFFF` in order, later rows win (the old bound kept the first rows) | tools/render/test_tmem.c 4011/4011 vs an unbounded write-order model; old code fails 8/11 designed cases (render test.sh step 15) |

Also fixed in gcb (docs/073 sec. 8, app item): the frame sync. gcb counts the
VI field into the scheduler's retrace counter sc+0x27C (0x8002EB64) every tick
and calls the ROM's `viUpdateTime` 0x800013F4 (the callee of the frame sync
0x800C9AE0 that game_loop runs first) before `race_frame_update`, so
0x8002EB98 is the field delta (2), not the raw counter; this removes the
F2 -> F3 display-list carry docs/073 found. The Track 1 car-variant XOR images
are applied to the base bytes before any audio work runs (load order fix).

### P5.5 HLE interpolation: not yet, and why (measured)

Presentation interpolation stays on the stand-in scene (P4.1). For the HLE path
the plan was: blend the car poses into a scratch copy of the mirror and run the
gfx-task build on it. Measured with `dumps/render/app_interp/probe_interp.c`
(T2, battle 1, stunt 1, 40 ticks): writing car+0x22C (+10 ft), +0x2EC (10°
yaw) or +0x238 into the copy changes **0 bytes** of the frame the build writes.
The build draws render-side state that `race_frame_update` derived earlier
(object and camera matrices), so blending poses alone cannot move anything.
Needed first: the map of that derived state (which the race/camera lanes'
ports write), or running the frame update itself on blended input on the copy
(game logic on a scratch mirror: a design decision for the owner). HLE frames
remain at the game's 30 Hz.

### P5.6 Checks

| check | result |
|---|---|
| `swift test` | 11/11 (`testAudioDrivenPerTick` replaces the "silent" test: menu image 120 VI frames >= 119 tasks, non-silent, 0 faults; race T2 60 ticks >= 59 tasks) |
| `RUSH_SELFTEST=physics / interp / walls / audio` | exit 0 / 0 / 0 / 0 |
| `gamecore/render/test.sh` | ALL PASS (steps 1–13, 15) |
| `tools/playable/run --modes` | P5.0 |

### P5.7 ROM logic vs stand-in (pass 5 changes)

| piece | state |
|---|---|
| music / sfx | **ROM**: decompiled MusyX engine (production ports) driven per tick; RSP stage = high-level mixer (owner decision); host delivers thread messages (`gc_audio_vi_tick` order) — HOST call site |
| menu music start state | STAND-IN start image (menu song playing) until the app boots through boot_run by default |
| engine-sound / voice ops | STUB (4 calls, handles fault), labelled |
| frame sync | ROM `viUpdateTime` (shim, docs/060); field count = HOST (VI + the scheduler's first statement) |
| live gfx task completion | HOST (scheduler + RCP, `__scTaskComplete` semantics) |
| RUSH_BOOT=1 | **ROM** boot / scheduler / game_loop / front end (gamecore/boot + production ports); host = hardware hooks |

### P5.8 For other lanes

- **audio:** (1) under boot_run the game posts no audio task yet; (2)
  0x800178B0 / 0x80020598 / 0x80010840 / 0x8001536C (MusyX start-up, sequence
  constructor) are reached by the boot runner and are not in production; (3)
  `gc_audio_vi_tick` keeps its AI carry in a function-local static — a
  `gc_audio_vi_reset()` would let gcb call it directly again; (4) the native
  output clips (peak 2.1); (5) the four sound-call ports fault on handle 0x2
  with the engine running.
- **race/camera:** the derived render state map (P5.5) is what HLE
  interpolation needs.
- **boot:** nothing changed in gamecore/boot; the app now uses `boot_run`
  through `BootHooks` (sp_task / retrace / pad) as documented.

## P4. Pass 4: live frames + render interpolation

### P4.1 Render interpolation (presentation only) — `Sources/Game/Interp.swift`

The sim stays at 60 Hz ticks scheduled from wall time; the view now runs at the
screen's rate (`preferredFramesPerSecond = screen.maximumFramesPerSecond`, 120
on ProMotion). Each car keeps the pose of its **own** last two updates and is
drawn blended by how far wall time has moved past its newest one:

    T = ticks run + accumulator fraction (tickAccum * 60)
    f = clamp((T - t1) / (t1 - t0), 0, 1);   pose = lerp(pos), slerp(axes)

- player: updated every tick → f = the fraction;
- AI cars: race_sim_step updates them round-robin with a doubled dt, each one
  every 2nd tick → blended over its own 2-tick interval;
- an update is a change of the car's mirror pose (pos or M); jumps > 60 ft
  (re-place / respawn) are not blended;
- camera: the stand-in chase camera follows the blended player pose.

Nothing is written back. `RUSH_SELFTEST=interp` (exit 0) checks it on real ticks
(T2, AI on, 120 ticks): measured cadence player 119/119 gaps of 1 tick, each AI
car 59/59 gaps of 2 ticks; f = 1 equals the mirror pose; mid-interval poses lie
on the segment with orthonormal axes; the mirror is identical with and without
interpolation queries. I toggles it (`RUSH_INTERP=0` = off). Fixed-step runs
(screenshots, autopilot) draw f = 1, i.e. exactly the old images.

HLE frames are shown at the game's own frame rate (one live build per game
frame); see docs/065 sec. 16.7.

### P4.2 Live frames in the HLE view (docs/065 sec. 16)

G = HLE on/off, **L = live / captured** (default live; `RUSH_HLE_LIVE=0` =
captured). In live mode `gcb_step` runs the game's own per-frame gfx-task
build (frame begin 0x800EDDC0, prep 0x800B811C, draw 0x800A04C4, end
0x800EDACC — all decompiled, whole-8 MB ROM oracle 58/58) once per game frame
(every 2nd tick, after `race_frame_update`); that task is interpreted on a
background queue (4–14 ms per frame) and drawn by RenderHLE. The build runs
whenever live is on, also with the stand-in view shown (the ROM builds every
frame; prep/draw update game state such as the scenery node flags and the text
state). The game's own HUD
(speedo, clock, lap, coins, map, position) is part of that frame. The label
says LIVE with build / fault / stub counts; CAPTURED says why.

| | |
|---|---|
| ![live](065-live-t2-tick600.png) G (live): the game's own frame, T2 tick 600 | ![stand-in](061-p4-standin-interp-t2.png) default: stand-in scene, interpolated, labelled STAND-IN |

New bridge API (`gcb.h`): `gcb_live_enable`, `gcb_live_enabled`,
`gcb_live_info` (frames, faults, task, DL range, stub calls). `gcb_init` also
installs `rdl_hud_vararg_ports()` (gamecore/render: sprintf 0x800B4360 and
text printf 0x800BE9E8 hand ports; the generated ports drop varargs, so every
HUD number was garbage — docs/065 sec. 16.2 says why they are not a lane
table entry).

### P4.3 Build: follow the merge pass (docs/071)

`scripts/build_gamecore.sh` + `gcb.c` were still linking the pre-merge layout
(wave-2 archives with renamed registries + adapter lanes compiled again); with
the merged production library that gave 705 duplicate symbols. Now:

- `libgamecore_ported.a` is taken as is: merged registry (wave 1 + wave 2 PASS
  sets; KFAIL/FAIL rows left out by merge.py), every adapter lane, HAND_SRCS;
- a libgamecore object whose globals are all defined by the ported archive is
  dropped (same source), partial overlap = error; weak defaults are allowed;
- libgamecore gets `-I ported/rt -I ported` (gamecore/render/rdl_live.c,
  gamecore/boot and gamecore/audio units use the runtime headers);
- `gcb_init`: `pp_hand_install()` (merged + lanes) + this file's adapters; the
  `pp_registry_w2_*` merge and the known-fail list are gone (merge.py does it).

### P4.4 Evidence

| check | result |
|---|---|
| `swift test` | **11/11** (new: `testHLELiveFrames`: 20 live builds in 40 ticks, all new frames, 0 faults, < 20 s; `testHLECapturedFrame`: captured path unchanged) |
| `RUSH_SELFTEST=interp` | exit 0 (numbers above) |
| `RUSH_SELFTEST=physics` | unchanged |
| app, T2, autopilot, 600 ticks, G live | 299 live builds = 299 game frames, 0 faults, 2 stub calls per build (0x80007D20 VI registers) |
| app, T4 / stunt 2 / battle 3, 400 ticks, G live | 199 live frames each, 0 faults, 4–11 ms per build (docs/065 sec. 16.5 screenshots) |
| gamecore/render/test.sh | ALL PASS (steps 1–13) |

### P4.5 ROM logic vs stand-in (pass 4 changes only)

| piece | state |
|---|---|
| renderer G (live) | **ROM** frame build (decompiled, oracle-identical), drawn by the HLE renderer; call site HOST (the gfx / game threads are not ported; gamecore/boot's spine will call it) |
| renderer G (captured, L) | the start image's own frame, frozen |
| render interpolation | HOST presentation (blend of ROM poses; never written back) |
| stand-in scene | STAND-IN (extracted meshes + host chase camera), labelled on screen |


## P3. Pass 3: what changed, what is ROM logic, what is a stand-in

### P3.1 Sim step + race frame (task item 1)

`gcb_step` (Sources/GameCoreBridge/gcb.c) per 1/60 s tick:

| order | call | source | status |
|---|---|---|---|
| 1 | pad read 0x800E73D8, pad process 0x800E7134, process inputs 0x800C997C | gamecore/input | ROM; call site HOST (controller thread not ported) |
| 2 | `race_sim_step` 0x800E6AF8 | gamecore/race, V3 (docs/064) | ROM |
| 3 | **every 2nd tick:** `race_frame_update` 0x800FA9B4 → 0x800EC0DC → 0x800E847C, per-player update 0x800EB90C (race lane hand port, registered), mode branches, `race_check_checkpoints` 0x800F8EC8, re-placed-car handling, 0x800BD2C8 / 0x800CF69C / 0x800F0100 | gamecore/race/race_frame.c, oracle **VALIDATED 1632/1632**, branch outcomes 46/48 (run here: `oracle_hand` on `cases_race_frame_*.txt`) | ROM function; **call site HOST**: its ROM caller is the race state handler 0x800FBF88 on the game thread (not ported), which runs once per rendered frame = 2 ticks in every capture |
| 4 | GO: state 0x200000 → 0x400000 when the race clock ≥ 0 | — | **BRIDGE rule**. In the ROM: 0x800FBF88 at 0x800FC230 requests 0x801174B8 = 0x400000, the state switch 0x800CA3B4 applies it; neither ported |

Gone since pass 2: the bridge call site of 0x800E847C + `race_check_checkpoints`
(now reached through `race_frame_update`, as in the ROM). Bridge rules 1–5 of
sec. 6 stay deleted.

Dispatch (`gcb_init`) now builds the runtime's own hand table:
`pp_hand_install()` (ported/hand built-ins: gamecore/race hand ports, race
hooks → pp_call) + **every discovered lane** `ported/hand/<key>_adapters.c`
(today `race`, `battle`), then the wave-2 tables **only where no hand port
exists** (docs/058) and **never a row whose wave-2 gate says KFAIL/FAIL**, then
this file's adapters. `scripts/build_gamecore.sh` compiles the adapter lanes
(the production `libgamecore_ported.a` leaves them out), generates
`pp_hand_discovered_register()` by the same glob as ported/Makefile, drops a
libgamecore object when an adapter unit `#include`s the same source (sim_step,
race_frame, player_update, race_init, stunt_frame today; partial overlap =
error) and checks duplicate symbols **before** replacing the app archive.

Fixes found on the way (all in owned files):

- **Driving restored** (sec. 0.6 regression): 0x800AC9BC is now registered to
  gamecore/track `trk_grid_descend` (hand port, PAIR, track/STATUS.md), the
  same pattern as `trk_edge_near`. Owner of the missing registration remains
  ported/ (it is still a loud stub in ported's own production table).
- **wave-2 KFAIL port excluded**: `entity_spawn_init` 0x8008EA10 (wave2/loop
  STATUS: KFAIL 0/29, wrong signature) was registered by wave2/loop and
  faulted on every call from 0x800B0180 inside race_frame_update. It is now a
  loud stub (`gcb_w2_known_fail[]`, generated from the wave-2 STATUS rows).
  Needs a hand port (owner wave2/loop).

### P3.2 Audio (item 2)

Unchanged from sec. 0.2 and still exactly right: mixer bridge linked
(`gcb_audio_*` → gamecore/audio), `AudioOutput` started from `main.swift`,
producer hook 0x8000DF80 → `gc_audio_submit_task`. **Music and sfx are only as
complete as the MusyX engine port** (docs/063 sec. 6: 182 PASS / 96 UNTESTED,
181 static engine functions not decompiled) — today no ported code submits an
audio task, the output is silence, and the HUD says so. The engine-sound and
voice-op STUBs of sec. 3 remain.

### P3.3 HLE renderer (item 3)

Toggle G / `RUSH_RENDER=hle`, path as sec. 0.3, with two changes:

- **Source = the captured frame**, not the live mirror, until ported code
  submits a gfx task (source 1 = the 0x8000DF80 hook, live mirror). Reason,
  measured: with race_frame_update running, ported per-frame code rewrites
  buffers that the stale captured command stream points at; after 10 ticks on
  T2 the interpreter ran 2,000,000-command LOADBLOCK loops (~100 s per probe).
  That mix is no frame the ROM built; the start image as loaded is.
  `gcb_load_snapshot*` keeps a copy; the VI-displayed task is found once per load.
- **Host view**: the drawable aspect goes to `rdl_set_host_view` and the build
  uses `rdl_host_clip_x_scale()` (docs/065 sec. 7, widescreen x clip).

With the current RenderHLE + gamecore/render the frame is **fully textured**
(the flat-texture / translucent-rect problem of sec. 0.3 is gone on the
renderer side): T1 391 draws / 2,551 tris / 969 textures (339 from
`Resources/textures`), T2 211 draws / 1,087 tris. Build time 0.01–0.02 s per
frame (was 3–8 s). Still **frozen**: the DL builders are not ported.
No RenderHLE API change needed.

### P3.4 Legacy paths (item 4)

- `Renderer.loadTrackMesh` & co. were removed in pass 2. Pass 3 also takes the
  **invented pre-gamecore Swift code out of the build**: `Sources/Physics/*`
  (approximation physics), `Core/Cars.swift` (made-up torque curves / car
  defs), `Core/Tracks.swift` (generated tracks), `Core/Types.swift`,
  `Core/TrackData.swift` → `Legacy/Sources/` (not compiled). The chase camera
  reads the player pose from the mirror (`Renderer.CarPose`); the self-test
  lost its OLD-SWIFT column (OLD-DECOMP stays).
- Key edges: `input.update()` cleared key-down edges before `game.update()`
  read them; order fixed.
- One-lap test: `testOneLapFinishAIOn` (AI **on**, test driver) passes again.

### P3.5 One resources folder (item 5)

As sec. 0.5, plus: the car names are no longer compiled into Swift
(`romCarNames`/`romMainMenu`/`romTrackList` deleted). `romCarNames` is read at
run time from the start image `Resources/start/snap_t1_car00.gz` through the
ROM's pointer table 0x80110D70 (`gcb_snapshot_read`, live mirror untouched),
one entry per Track 1 car start state present. Remaining host text: the debug
venue list labels in `GameCore.swift` (`TRACK 1`…, labelled DEBUG SELECTOR).

### P3.6 Evidence

| check | result |
|---|---|
| `swift test` | **10/10 pass** (8 s): venues load, T1 car XOR, drive west on T1, **one lap AI on** (finished, lap 1), steering, hand == wave-1 physics, clock + HUD, sim-step ticks, audio linked + silent, HLE captured frame (draws >100, VI task, RDLF >100 KB, unchanged after 10 ticks, not rebuilt) |
| `RUSH_SELFTEST=physics` | exit 0: ROM car 429.7 ft in 5 s on the road, hand == wave-1 on all 300 frames |
| 1,200 ticks each, C harness on the app lib: T1, T2, T3, T4, battle 3, stunt 2, obstacle 1 | race_frame_update: 0 faults; car-update guard: 1 fault (car 5, as in pass 1) on T1/T2/T3/battle 3/obstacle 1, 0 on T4/stunt 2 |
| loud stubs reached per run | 0x800DFBA0, 0x800AEB54 (camera_position_update, VACUOUS), 0x800C5644 (camera_play_script, VACUOUS), 0x8008EA10 (KFAIL, excluded), engine-sound + voice STUBs, 0x800A43FC (pad_read), 0x80094EC8 (minimap) |

| | |
|---|---|
| ![T1](061-p3-simstep-track1.png) T1, car 5 (name read from the ROM table), test driver, AI on, stand-in scene | ![HLE T1](061-p3-hle-track1.png) G on T1: the captured game frame via RenderHLE, textured |
| ![HLE T2](061-p3-hle-track2.png) G on T2 | ![cars](061-p3-menu-cars.png) debug car selector, names from the start image |

### P3.7 ROM logic vs stand-in (pass 3)

| piece | state |
|---|---|
| per-tick sim (race_sim_step) | **ROM**, V3 |
| per-frame race update (race_frame_update → per-player update, checkpoints, laps, places, re-place handling) | **ROM** functions (race lane levels); call site HOST (every 2nd tick) |
| car physics, AI, input mapping, quadtree collision lookup (trk_grid_descend) | ROM functions at their own levels |
| GO flip | **BRIDGE rule** |
| pad read call site, tick scheduling from wall time, 2-tick game-frame cadence | HOST |
| fault guard, AI-off switch (H / RUSH_AI=0), test driver | HOST dev tools |
| audio | mixer + output real; producer hook idle; **silent** (MusyX engine not native) |
| renderer default | STAND-IN (extracted meshes + host chase camera) |
| renderer G | real HLE path on the **captured** frame (DL builders not ported) |
| start states | STAND-IN snapshots (boot / race init not driven) |
| car names | ROM text read from the start image at run time |
| menus title/main/mode | decompiled front end; car/track select = debug selector |

### P3.8 For other lanes (documentation only; nothing was asked)

- **ported/ (port/gatefix):** register 0x800AC9BC (gamecore/track
  `trk_grid_descend` is a validated hand port); consider shipping the hand
  adapter lanes in a production object so apps need not compile them.
- **wave2/loop:** stop registering KFAIL rows (0x8008EA10).
- **race lane:** port 0x800FBF88 (state handler, GO request) + 0x800CA3B4 so
  the GO bridge rule and the HOST call site of race_frame_update can go.
- **RenderHLE:** no change needed.

## 0. Pass 2: what changed, what is ROM logic, what is a stand-in

### 0.1 Sim step (task item 1)

`gcb_step` (Sources/GameCoreBridge/gcb.c) per tick:

| order | call | source | status |
|---|---|---|---|
| 1 | `in_pad_read` 0x800E73D8, `in_pad_process` 0x800E7134, `in_process_inputs` 0x800C997C | gamecore/input hand ports | ROM; their call site (controller thread) = HOST |
| 2 | `race_sim_step` 0x800E6AF8: clock, speeds, car controls 0x800E681C, local-player timebase / auto clutch 0x800E5C9C / reset request / car update 0x800E56F8, AI round-robin (2–3 AI cars per tick), `players_race_update` when the AI cursor wraps, 0x800DEC8C | gamecore/race, **V3** (docs/064) | ROM |
| 3 | 0x800E847C, `race_check_checkpoints` 0x800F8EC8 | wave-2 / gamecore/race | ROM functions, **BRIDGE call site** (real caller 0x800EB90C not ported; docs/064 sec. 4) |
| 4 | GO: state 0x200000 → 0x400000 when the race clock ≥ 0 | — | **BRIDGE rule** (countdown/state code not ported; docs/064 sec. 4) |

Deleted (docs/064 sec. 4, obsolete): rule 1 (host car order / every car every
frame), rule 2 (+0x718 seeded to 1/60), rule 3 (host frame counter +0x710 and
its GO side effect), rule 4 (+0x714 = clock after the step), rule 5 (host auto
clutch), and the host `race_clock_tick` call.

Hand-table entries added in gcb.c: 0x800E6AF8 → `race_sim_step`; 0x800E681C →
`in_car_controls` (validated hand port primary over the wave-1 port, docs/058
rule); 0x800E56F8 → wrapper around the wave-2 port = **fault guard** (dev
safety net; restores car + record on a fault) + the **AI-off dev switch**
(H / `RUSH_AI=0`: updates of non-human cars are skipped; the ROM has no such
switch; default on, so with AI on every call reaches the port unchanged).

Timing: `Game.update` runs as many ticks as wall time asks for (60 Hz,
`CACurrentMediaTime` accumulator, cap 0.25 s); `RUSH_FIXEDSTEP=1`,
`RUSH_SHOT` or `RUSH_AUTOPILOT` give 1 tick per frame (reproducible runs).

### 0.2 Audio (item 2)

`gamecore/audio/audio_out.h` is linked through gcb (`gcb_audio_init/render/
set_gain/submit_task`); `AudioOutput.swift` calls those directly (no dlsym) and
`main.swift` starts it (`RUSH_AUDIO=0` off, `RUSH_AUDIO_GAIN`). Producer: a
hand-table hook at 0x8000DF80 (symbol file `osSpTaskLoad_full`) sends type-2
OSTasks to `gc_audio_submit_task` (data_ptr +0x30, data_size +0x34) and
records type-1 tasks for the renderer — class h (platform equivalent of the
RSP), unvalidated, **idle**: no ported function reaches it, because the audio
thread 0x8008AA40 → 0x80013DEC, the scheduler and the DL builders are not
ported. **Music and sfx are only as complete as the MusyX engine port** (docs/063
sec. 6: 182 PASS / 96 UNTESTED, 181 static functions not decompiled). Today the
output is silence; the HUD says so (`AUDIO: MIXER LINKED, SILENT UNTIL THE
MUSYX ENGINE PORT RUNS`, debug line `AUDIO 48K TASKS 0`). The engine-sound and
voice-op STUB adapters of sec. 3 remain (they fault on snapshot voice handles).

### 0.3 HLE renderer phase-2 hookup (item 3)

Toggle: **G** in a race, or `RUSH_RENDER=hle`. Path:

```
gcb_hle_probe (main thread, every 30 frames): pick task -> rdl_run_frame, no texture decode -> FNV hash
   task = last type-1 task seen at the 0x8000DF80 hook, else the VI-displayed task in RDRAM
          (rdl_find_gfx_tasks; the one whose last colour image == VI framebuffer word 0x80030A44, docs/065 4.1)
new hash -> gcb_hle_snapshot (8 MB copy) -> background queue: gcb_hle_build (rdl_run_frame with texture
          decode + docs/062 keys, rdl_pack_frame "RDLF" blob) -> RHLEFrame(packed:)
every frame: RHLERenderer(device, .bgra8Unorm, .depth32Float, resources: Resources/).encode(frame,
          into: the MTKView's render pass, width/height = drawable; config.aspect = drawable aspect)
```

The texture decode takes 3–8 s per frame on the race snapshots (measured in
gcb, -O2 library), hence the probe/build split. **The image is frozen**: the
game's display-list builders are not ported, so on a snapshot the DL in RDRAM
is the frame the ROM built at capture time (probe hash unchanged after ticks:
`testHLEFrameFromMirror`). Labelled on screen. Geometry, cars and HUD rects of
the game frame appear (389 draws / 2,557 tris on T1, 209 / 1,083 on T2), but in
the RenderHLE build present at the time of writing the textures come out flat
and a large translucent rect covers the lower screen — both in `encode` and in
RenderHLE's own offscreen `render` of the same packed frame
(`dumps/app/hle_offscreen_t1.png`, `RUSH_HLE_DUMP=out.png`), so it is on the
renderer side, not the feed; RenderHLE was being rewritten during this pass.

### 0.4 Legacy path removed, one-lap test with AI on (item 4)

`Renderer.loadTrackData/loadTrackMesh/loadCarMesh/loadFlyPath/loadGroundPath`,
the box car, ground grid and fly-through camera are gone (docs/062 keys broke
the TEX-pointer lookup; nothing in the gamecore app used them).
`TrackMeshData`, `Game/AICar.swift` and the legacy-only files moved to
`Rush2049-Mac/Legacy/` (not read). Menus now draw over a clear frame.
`testOneLapFinish` (AI frozen) is replaced by `testOneLapFinishAIOn`.

### 0.5 One resources folder (item 5)

`Rush2049-Mac/Resources/` (README there): `textures/<KEY>.png` (1,323 keyed
PNGs, converted from the per-venue `.rgba` by `scripts/migrate_resources.py`),
`meshes/` (stand-in scene meshes + texture tables), `start/` (start-state
snapshots), `frontend/`, `ui/`, `dev/`, empty `models/` and `data/`. Located by
`Sources/Core/ResourceFolder.swift` (`$RUSH_RESOURCES`, next to the executable,
app bundle, dev tree). Package.swift has no `resources:` any more (only
Rush2049.metal is processed). No ROM step anywhere. `make_snapshots.sh` writes
`Resources/start`.

### 0.6 Upstream regression found (blocks driving; not this lane)

With the wave-1 library regenerated at 13:14–13:26 (port.py 1.4), **every car
falls through the ground**: `ported/gen/track/handbrake_apply.c` (0x800ACA9C,
quadtree lookup) now `pp_call`s 0x800AC9BC, which is not registered → loud stub
returns 0 → no collision polygons. Found by bisecting the old (09:59) vs new
wave-1 objects: replacing only `handbrake_apply.o` with the old object restores
driving. Same failure with the pass-1 gcb.c, so it is not the sim-step wiring.
Owner: ported/ (port/gatefix lane) — register 0x800AC9BC.

### 0.7 Evidence

| check | real library (as built) | diagnostic library (same, old `handbrake_apply.o`) |
|---|---|---|
| `swift test` 10 XCTests | 3 FAIL (drive on T1, one lap, steering: all from sec. 0.6), 7 pass | **10/10 pass** |
| one lap T1, car 5, test driver, **AI on** | car falls | finished, lap 1, place 6th of 6, 73.71 s, 1 guarded fault |
| `RUSH_SELFTEST=physics` | car not on road (falls) | — |
| sim step ticks (`testSimStepDrivesTicks`) | pass: 30 gcb_step = ticks +30, clock = ticks × tick_len, player +0x710 = ticks, AI +0x710 within 3 | pass |
| audio (`testAudioBridgeLinkedAndSilent`) | pass: linked, 0 tasks, silence | pass |
| HLE feed (`testHLEFrameFromMirror`) | pass: >100 draws, VI-displayed task, packed blob, hash stable | pass |

Screenshots (taken with the diagnostic library, so the cars stay on the road):

| | |
|---|---|
| ![sim step T1](061-simstep-track1.png) T1 under `race_sim_step`, AI on, test driver, stand-in scene | ![HLE T1](061-hle-track1.png) G: the game's own frame DL (frozen) via RenderHLE |
| ![HLE T2](061-hle-track2.png) G on Track 2 | ![menu](061-menu-resources.png) menus from `Resources/ui` + `frontend` |

### 0.8 ROM logic vs stand-in (pass 2)

| piece | state |
|---|---|
| per-tick sim (clock, speeds, controls, timebase, clutch, reset request, car update, AI schedule, players_race_update) | **ROM** (race_sim_step V3 + its callees' own levels) |
| car physics, AI drivers, input mapping, checkpoints/laps/places/finish | ROM functions (levels per their STATUS rows); checkpoint + 0x800E847C call site = BRIDGE |
| GO flip | BRIDGE rule |
| pad read call site, tick scheduling from wall time | HOST |
| fault guard, AI-off switch, test driver | HOST dev tools |
| audio | mixer + output real; producer hook idle; **silent** (MusyX engine not native) |
| renderer default | STAND-IN (extracted meshes + host chase camera) |
| renderer G | game DL via HLE (real path), **frozen** (DL builders not ported); textures flat in current RenderHLE |
| HUD (stand-in scene) | ROM speedo/clock/minimap bodies as before; LAP/POS layout stand-in |
| start states | STAND-IN snapshots (boot / race init not ported) |
| front-end strings/car names compiled into Swift (`romCarNames`, `romMainMenu`) | ROM-derived text in app source — to move to `Resources/frontend` |

### 0.9 API notes for other lanes (nothing was asked of them)

- **RenderHLE:** the app uses `RHLEFrame(packed:)` + `RHLERenderer(device:colorFormat:depthFormat:resources:)` + `encode(_:into:width:height:)` exactly as documented in RHLERenderer.swift. Useful additions: a letterbox option (4:3 inside a wider target without widening 3D) and an async/fast texture decode in gamecore/render (3–8 s per frame today).
- **shims lane:** real `osSpTaskStart`/`osViSwapBuffer` shims should call `gcb`'s endpoints (`gcb_audio_submit_task`; the gfx task record) — or move the 0x8000DF80 hook into the shim table.
- **port/gatefix:** sec. 0.6.

**Outcome.** `Rush2049-Mac` now runs the game on **gamecore**: the decompiled ROM
code running on gamecore's 8 MB RDRAM mirror. Every frame the app hands port-0
pad bytes to the ROM input chain, runs the ROM per-car update (physics + AI) for
every car, runs the ROM race logic, and draws what the mirror says. The old
Swift approximation physics and the pre-fix `RushPhysics` C target are gone from
the play path (RushPhysics deleted; the Swift physics is kept only as the "old"
column of the numeric check). Races start from in-race RDRAM images captured
from the real ROM. All 6 tracks, 8 battle arenas, 4 stunt arenas, OBSTACLE 1
and all 13 cars load and drive. A full race (start grid → GO → 6 checkpoints →
lap → finish place/time) completes under ROM race logic. Audio is not ported.

Evidence levels (docs/056): the integration itself is **V2** (runs, numeric
checks + XCTests on the app's own state); every ROM function it calls carries the
level from its own STATUS row (hand ports, wave-1 and wave-2 oracle PASS). The
host rules listed in sec. 6 are V1 (inferred from dumps), stated as such.

![race HUD, Track 1, AI on](061-race-hud-track1.png)

## 1. How to run

*(pass-1 record; current switches and keys: sec. P9. `RUSH_CAMDIST`, `RUSH_ORBIT`, the C key and the
stand-in scene below no longer exist.)*

```
cd Rush2049-Mac
./build.sh                       # gamecore lib + swift build (GC_BUILD_DIR, default /tmp/app061-build)
swift run                        # menus
RUSH_VENUE=track2 swift run      # straight into a venue (mesh name or index 0..18)
RUSH_VENUE=track1 RUSH_CAR=5 swift run
swift test                       # 7 XCTests on gamecore-in-the-app
RUSH_SELFTEST=physics .build/debug/Rush2049   # numeric check (sec. 4), exit 0 = pass
```

Environment switches (all optional): `RUSH_AI=0` (freeze AI cars),
`RUSH_LAPS=n` (writes the game's own laps-to-win option 0x80152734),
`RUSH_HANDPHYS=1` (gamecore/physics hand ports for pre_phase+integrate, sec. 4),
`RUSH_CAMDIST=ft` (chase distance), `RUSH_ORBIT=1`, `RUSH_AUTOGAS=1`,
`RUSH_AUTOPILOT=1` (**test driver**: host steering toward the ROM road graph,
used only for unattended runs/screenshots — the car is still ROM physics),
`RUSH_SHOT="frame:/path.png,..." RUSH_SHOT_QUIT=1` (in-app screenshots: Metal
drawable + overlay composited; how every image here was made),
`GCB_NOGUARD=1` (let a ported-code fault abort with a stack, sec. 6).

Menu flow: title (Enter) → MAIN MENU (decompiled draw, RushFrontend) → START
GAME modes (decompiled input handler 0x80399D10) → **SELECT CAR** (13 ROM cars)
→ **SELECT TRACK** (19 venues) → race. The two SELECT screens are a **debug
selector**, not the ROM ovl1 screens (labelled on screen). Esc = back.

## 2. Controls

| action | keyboard | game controller (GameController.framework) | N64 pad bit the host sets |
|---|---|---|---|
| gas | Up / W | A or right trigger | A 0x8000 |
| brake | Down / S | B or left trigger | B 0x4000 |
| steer | Left/Right, A/D (ramped 0→full in ~0.15 s) | left stick | stick X ±80 |
| gear up / down | E / Q | right / left shoulder | R 0x0010 / C-down 0x0004 |
| reverse | X | X | C-left 0x0002 |
| Z / START | Z or Space / Enter | Y / Menu | 0x2000 / 0x1000 |
| restart venue · AI on/off · camera orbit · pause · selector | R · H · C · P · Esc | — | host |

The host produces only what `osContGetReadData` would deliver; the ROM decides
the rest: remap table 0x8011FAD4, `pad_read` 0x800E73D8, `pad_process`
0x800E7134, `process_inputs` 0x800C997C, `car_controls` 0x800E681C →
`car_pedals`/`car_steer` (gamecore/input, validated 547/547 frames). The
gas/brake/gear masks are the player's config in the snapshot (PlayerRec +0x18..).

## 3. Integration pattern

```
gamecore/ (compiled in place, never copied)
  Makefile               -> libgamecore.a          hand ports: core, physics, race, hud, input, track, ...
  ported/Makefile        -> libgamecore_ported.a   wave 1: 928 matched fns + pp runtime + LOUD stub fallback
  wave2/{vehicle,world,loop,ui}/Makefile           wave-2 oracle-PASS ports (49+46+56+32)
Rush2049-Mac/scripts/build_gamecore.sh             merges them -> Rush2049-Mac/.gamecore/libgamecore_app.a
                                                   (drops wave-2 runtime copies, recompiles each wave-2
                                                    registry renamed; refuses duplicate global symbols)
Rush2049-Mac/Sources/GameCoreBridge/ (SwiftPM C target, gcb.h/gcb.c)
                                                   includes ../gamecore headers by path, links the lib
                                                   (Package.swift unsafeFlags -I/-L from #filePath)
Swift: Game/GameCore.swift (session), Game/Game.swift (frame), Rendering/SceneAssets.swift,
       Input/PadInput.swift, UI/MenuOverlay.swift (HUD), Game/SelfTest.swift
```

Dispatch: wave-1 table is the runtime's `pp_registry`; `gcb_init` puts wave-2
tables + host adapters in the runtime's hand table (searched first); 1,128
entries total. Unported callees are loud stubs (`STUB: ... pp_call unported
callee`), never ROM code. Adapters in gcb.c:

| address | adapter | why |
|---|---|---|
| 0x80008730 / 0x800088F0 | `gc_rom_sinf/cosf` (gamecore/physics) | libultra; ROM-oracle bit-exact, 75,023 inputs |
| 0x800E32CC / 0x800D0424 | `car_pre_phase` / `car_integrate` hand ports when `GCB_STEP_HANDPHYS`, else the wave-1 port | docs/041 "replace RushPhysics with gamecore/physics"; marshalled via physics_host.c; 0x800E2F00/0x800E31D4 forwarded through the physics seam to wave-1 |
| 0x800AD4C8 | `trk_edge_near` (gamecore/track, PAIR) | wave-2 point-over-poly calls it; without it wheels miss edge polys |
| 0x800B9338 | wave-1 port + watchdog (fault past 20,000 calls/update) | AI look-ahead loop spins forever on unseen route states |
| 0x800E0050, 0x80091E5C/F34/CA4 | **STUB (audio)** | engine sound + sound-voice table ops; voice handles in a snapshot refer to a sound system that is not running and fault on 0x2 |

Snapshots (`scripts/make_snapshots.sh`, 31 MB gz): de-swapped with gamecore's
loader + boot-word check. Track 1 = `car_00..12_race` (docs/050 start grid,
pre-GO; car 1..12 stored as XOR vs car 0); Tracks 2/3/5/6 and Battles 1–8 =
docs/050 in-race dumps (t≈13 s); Track 4 = `/tmp/m64ctl/rdram_T4` (t=11.4 s);
Stunt 1–4, Obstacle 1 = docs/053 dumps (t≈0.5 s). Car choice therefore applies
on Track 1 only; other venues run the car captured there (shown in the debug
line; ROCKET ZX in all of them).

Assets: venue `<name>_mesh.json` + `<name>_textures.json` and `car_NN_*`
(docs/050/053) via `SceneAssets.swift`; per-texture wrap from the manifest's
cms/cmt (0 wrap, 1 mirror, 2 clamp). The corrected T1/T4 sets staged in
`assets/tracks/track{1,4}` were installed into Resources (T4 had no textures
before). Car poses come from the mirror: body axis k in world = row k of the
3×3 at car+0x2EC (checked on T2/T3 dumps), ROM (x, y-up, z) → app (x, z, y).

## 4. Numeric checks (step 1 acceptance)

`RUSH_SELFTEST=physics` — Track 1 start grid, car 0, full gas, 300 frames:

| t (s) | OLD-SWIFT dist (ft) | OLD-DECOMP dist (ft) | ROM speed (ft/s) | ROM dist (ft) | hand == wave-1 |
|---|---|---|---|---|---|
| 1.0 | 0.0 | 8.5 | 39.7 | 18.5 | yes |
| 2.0 | 0.0 | 31.1 | 79.4 | 79.5 | yes |
| 3.0 | 0.0 | 66.3 | 107.9 | 173.3 | yes |
| 4.0 | 0.0 | 112.5 | 128.5 | 291.9 | yes |
| 5.0 | 0.0 | 168.5 | 146.9 | 429.6 | yes |

- OLD-DECOMP = `decomp_trajectory.json`, the pre-fix RushPhysics harness path the
  old app replayed (docs/028). The ROM run covers 2.5× the distance in 5 s: the
  pre-fix chain had the docs/041 3.2 engine/pre-phase errors and stubbed
  wheel/contact passes; the ROM run has none of those stubs (sec. 3).
- OLD-SWIFT = the old `Physics.swift` from the same pose: it does not move off
  the line here (its old ground clamp came from the renderer's T1 ground path,
  not reproduced). Kept as a column, not fixed: it is not the game.
- **gamecore/physics hand ports vs wave-1 ports:** byte-identical position and
  speed on all 300 frames (and in `testHandPhysicsMatchesPortedPhysics`, T3,
  steering). gamecore/physics fixtures: `gamecore/physics/test.sh` PASS
  (3,359 fixture checks + 15,042 ROM-oracle checks).
- Speed sanity: the T1 lap below takes 77.1 s for 12,847 ft (avg 167 ft/s,
  114 MPH; ROM speedo showed 186 MPH on the main straight).

XCTests (`swift test`, 7 pass): all 19 snapshots load with the right track ids;
T1 XOR variants give car body 1..12; player drives west along the T1 straight,
stays on the road, frame counter == clock×60; steering via the ROM input chain
turns the car; hand == wave-1 physics; clock +1.000 s per 60 steps, HUD text
and 64×64 minimap produced; **one-lap finish** (car 5, test driver): finished=1,
lap=1, place 1st, finish time 77.11 s.

## 5. What is ROM logic vs stand-in

*(pass-1 record. Since batch 12 the host HUD rows below are gone: the HUD is the game's own, in its frame
DL drawn by the live renderer; sec. P9.)*

| piece | source | state |
|---|---|---|
| car physics (pre-phase, phases A–G, integrator, engine, wheels, track collision) | wave-1/2 ports under 0x800E56F8 → 0x800E3724; hand pre_phase/integrate optional | ROM |
| AI drivers (think, throttle, route look-ahead) | wave-2 0x800E4B58 etc. | ROM, **experimental** (see 7) |
| input mapping | gamecore/input hand ports | ROM; keyboard→pad and stick ramp = host |
| race clock, checkpoints, laps, splits, finish place, ranks | gamecore/race `race_clock_tick`, `race_check_checkpoints` (+0x800D24C8, 0x800D1CE0, 0x800D1AB0), wave-1 `players_race_update` 0x800D5050, wave-2 records 0x800E847C | ROM |
| auto clutch | wave-1 0x800E5C9C | ROM (call site = host, sec. 6) |
| HUD speedo digits + MPH, race clock | gamecore/hud 0x800EF8F4 / 0x8010761C through a recording text sink, drawn with the ROM font | ROM positions/strings; font for ids 1/4 (LCD digit font not extracted) and colours = host |
| minimap | gamecore/hud 0x80109468 on the game's own MAP element, side-effect free | ROM raster; car dots = host |
| LAP / POS block, results screen | values from ROM records (place, finish time, laps); layout host | stand-in layout |
| countdown (3-2-1), respawn, camera, sky, props, particles, audio, battle weapons HUD, stunt scoring HUD | — | **not wired / not ported** |
| car/track select screens | debug selector | stand-in |

## 6. Host rules (the unported sim step 0x800E6AF8) — V1, from dumps

The ROM's sim step (thread 0x800E7808 → 0x800E6AF8) is not ported. gcb_step
does its job with these rules, each from RDRAM evidence:

1. Order: input chain → for each car (player first) `0x800E56F8(slot)` →
   `players_race_update` → `0x800E847C` → `race_clock_tick` → `race_check_checkpoints`.
2. `in_modeltime` (+0x718) seeded to 1/60 before 0x800E56F8, which scales it by
   the car's time factor (+0x400·+0x7F0·(1+k·+0x624)). Without it AI dt grew
   ×1.024/frame and AI cars blew up.
3. Frame counter +0x710 (`MODELDAT.frame`; car_integrate reads `& 1023`, the
   ported 3430/3724 hold the car while < 0): −1 before GO, then +1/frame;
   equals clock×60 in 4 in-race dumps. GO = race clock ≥ 0, which also flips
   game state 0x801174B4 0x200000 → 0x400000 (pre-GO vs in-race dumps).
4. `lasttime` +0x714 = race clock after each car step (equals clock in dumps;
   `battle_mode_setup` dead-reckons +0x794 — the position race logic reads —
   from it; without it checkpoints never fired and the car was ~2× slower).
5. Auto clutch 0x800E5C9C called for human cars before their update.
6. Fault guard: a ported function that dereferences a bad N64 pointer
   longjmps out; the car's 0x808-byte struct + 0x3B8 record are restored (car
   skips that frame), counted, shown in the debug line, first 20 logged.

## 7. Known issues

*(pass-1 record, mostly superseded: P5..P9 and docs/084 sec. 4 hold the current list. The chase-camera,
host-HUD and stand-in items no longer apply: there is no host camera or host HUD.)*

- **AI** drives the racing line from the grid and through the first turns, but
  some AI cars eventually tumble/leave the road, and car slot 5 hits a fault
  about once per session (guarded). Unported pieces in their path:
  respawn/reset (no car is ever respawned), 0x800DFBA0 (wave-2 VACUOUS),
  camera_play_script (VACUOUS), the countdown/sim step. H toggles AI.
- **No respawn**: a car that leaves the course (e.g. into the bay on T1/T4,
  y≈−199 floor) stays there. R restarts the venue. The test driver keeps the
  car on the road for car 5 on T1; cars 2/9 leave it near cp 4.
- Non-T1 venues start mid-session (t≈13 s; stunt/obstacle t≈0.5 s, already
  past GO) — no grid start; their car is fixed (ROCKET ZX).
- No countdown display; GO is immediate on T1 (clock −0.1 s in the dumps).
- Battle/stunt rules (weapons, stunt scoring, obstacle timing) are not driven;
  you can drive the arenas with ROM physics only.
- HUD: digits drawn in the ROM menu font over an unlit "8"; the LCD-style HUD
  font is not extracted. Clock is ROM position (241,142 in 320×240).
- Audio is not ported (labelled on screen); engine sound/voice functions are
  stubbed (sec. 3).
- The chase camera can sit inside walls in narrow arenas (Obstacle 1: use
  `RUSH_CAMDIST=9`). Sky and shared props (docs/050 open items) are absent.
- The old Swift physics/AI files remain in `Sources/Physics`, `Game/AICar.swift`
  (unused except the self-test column).

## Screenshots

| | |
|---|---|
| ![T1 race HUD](061-race-hud-track1.png) T1, AI on, ROM speedo/clock/minimap | ![T1 finish line](061-finish-line-track1.png) T1 crossing the line (1 lap, car 5) |
| ![results](061-finish-results.png) ROM finish: 1st, 1:17.1 | ![T2](061-track2.png) Track 2 |
| ![T4](061-track4.png) Track 4 | ![T6](061-track6.png) Track 6 |
| ![Battle 3](061-battle3.png) Battle 3 | ![Stunt 2](061-stunt2.png) Stunt 2 |
| ![Obstacle 1](061-obstacle1.png) Obstacle 1 | |
