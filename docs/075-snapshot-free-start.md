# 075 — Snapshot-free venue start (lane "snapfree", batch 9)

Goal (docs/056 sec. 9, STANDALONE): at run time the app needs only the compiled decomp and
`Rush2049-Mac/Resources` — no ROM, no RAM snapshots. Before this pass every venue started from an
emulator RAM image in `Resources/start` (and the menus from `snap_menu_music.gz`, the front end
from `Resources/frontend/fe_*.bin`). Now every venue, every car, the menu-music state and the
front-end state start from the game's OWN code.

## 1. Result

* **19 venues** (TRACK 1-6, BATTLE 1-8, STUNT 1-4, OBSTACLE 1) and **all 13 cars** start from a
  power-on boot of the decompiled game (gamecore/boot `boot_run`, resources folder only), the
  game's own title / main menu / players screen / SELECT MODE (C ports), the menu outputs of SELECT
  TRACK and car select written where the ROM's menus leave them (sec. 2), then the game's own state
  changes and race load (0x800CA3B4 playgame_state_change -> 0x800FBF88 ... -> first race frame,
  state 0x200000). 31/31 runs reach the first race frame (`dumps/standalone/standalone_runs.txt`),
  ~0.15 s each on the host.
* The app (`GameCore.load`, `loadMenuState`, `Frontend`, car names) has no snapshot code path;
  `Resources/start` and `Resources/frontend` are gone (moved to `dumps/standalone/fixtures/`,
  development fixtures only, sec. 7).
* Validation against the emulator's real first race frame after the same menu choices: sec. 4.
  Every structure the race start is made of (game mode, venue bytes, human count, car slots, player
  records incl. the control mapping, the per-player car tables) is byte-identical on all 31 runs;
  the remaining differences are classified per range; 5-25 KB per venue stay unattributed (listed).
* After the start the game drives like the ROM: Track 1 GO 210 ticks after the first race frame
  (emulator 231 polls), the player car's velocity / position identical to the emulator's for
  48..72 ticks after GO and within 1% afterwards (sec. 5).

## 2. The start path (gcb.c `gcb_standalone_*`, gamecore/race/race_menu.c)

HOST parts (hardware / scheduling only): the pad script (START 300 / 360, A 420, A 480 (battle:
D-right 400 = 2 players, A on pad 2 too), SELECT MODE D-down x {0 race, 4 stunt, 3 battle} + A;
four pads, no Controller Pak), the injection moments, the stop point, `fork()` (boot_run installs
blocking OS entries; the parent gets the child's mirror through a pipe), a 6-entry cache of start
states (deterministic: same request -> same bytes).

Menu outputs, in the ROM's order (`race_menu.c`; LABELLED SCAFFOLDING until the front-end lane
ports the overlay screens 0x8038E5DC / 0x803A1EAC / 0x803A0FD8, removal item sec. 6):

1. SELECT TRACK, its first frame (state 0x80): `race_menu_track_select(v)`: s8 0x801427A0,
   s8 0x8014978C = venue; u8 0x8013A074 (last race track) only in game mode 0 (the emulator's
   D-pad runs leave it untouched in STUNT and BATTLE). Then the screen's confirm statements
   0x8038E754..0x8038E760: 0x800B5FC4(), **0x800B5570(0x100)** -> the game's own state change
   into car select (this pass: before, the start jumped from 0x80 straight to 0x40000 and skipped
   the 0x100 state change).
2. Car select, its first frame (state 0x100; the handler 0x803A1EAC is an unported overlay stub):
   * `race_menu_car_setup_begin()` — the set-up 0x803A0FD8's statements on main-image state up to
     the per-player loop: resource requests 0x3E, (attract: 0x50, 0x3D; else venue < 6 ? 0x51 :
     0x50), 48 x 0x800A7D6C, 0x800C9BE0, u8 0x80146180..83 = 0, f32 0x80154188 = 90.0,
     0x800A5A40, s16 0x80151AD0 = humans (3 -> 4; mode 2: 4, not attract: 2), 0x800A6404,
     0x800BB140(1), **0x800B2928(1)** (writes the team-colour table 0x80138664 the battle confirm
     reads), 0x800B8374, 4 x 0x800B3B4C.
   * per player `race_menu_car_setup(p)`: the 13-car option loop 0x803A17B4..0x803A1ACC (rows
     0x8011103C.. via 0x800CDA60, unlock fix-ups 0x800F7604 / 0x800F75D0 / 0x800F75B0, 0x800C7578)
     and, new, 0x803A1CAC..0x803A1D50: rec+0x42 (mode 6: 6, else 0x800CDDE8(profile) stepped down by
     2 until 0x800F75EC accepts it) and that player's row of the table 0x80110E78.
   * per player `race_menu_car_confirm(p, car)` (0x803A24F0..0x803A25F0): 0x800B5FC4, car slot
     0x80153E88 + 8p: +6 = 0xA0, +1 = car, colours (mode 6: team colour, else the rows 0x80111604 /
     0x80111648 / 0x8011168C).
   * **`race_menu_car_select_end()`**: 0x800D7E88(0) (0x803A3A1C; registry label
     "drone_target_update"): the per-player control mapping, player record +0x18..+0x3C (button
     masks from 0x801118E4). Without it the gas button maps to nothing (found by the comparison).
   * **0x800B5570(0x40000)** (0x803A1F90) -> the game's own race load.
3. Stop: the first retrace at which 0x801174B4 holds 0x200000 (+ optional delay). At session start
   (`gcb_standalone_start`) the host RCP finishes the gfx task the boot left in flight (scheduler
   RSP queue sc+0x78) exactly as `complete_gfx_task` does after every host frame: the emulator's
   first race frame shows that task's done message (0x80156CBC) already in the main queue.

Venue -> path (`gcb_standalone_venue`): tracks and OBSTACLE 1 through SINGLE RACE (1 player; mode
5 is locked on a fresh profile, the venue index is what SELECT TRACK leaves), stunt arenas
through STUNT (mode 4), battle arenas through BATTLE (mode 6, 2 players: the mode table
0x803B4679 needs two). Car c = the car-name table index (0-12).

Loud stubs reached on the way (all front-end overlay code except the last three, which are race
frame code that the snapshot path reaches too): 0x80394DD8 / 0x800D91A0 / 0x803A9EEC (players
screen draw), 0x803A6B50, 0x8038E5DC (SELECT TRACK handler), 0x803A1EAC (car-select handler),
0x8039156C / 0x80391470 (overlay callees of 0x800B2928(1) in state 0x100); first race frame:
0x800C0AC0 (tracks / obstacle), 0x8008C884 (battle), 0x8008EA10 (STUNT 3).

## 3. Emulator captures (`tools/gate/emu/`, development only)

`m64sf.c` (+ `sfinput.c`, `build.sh`): headless mupen64plus from POWER-ON, no savestate, four pads,
no Controller Pak, a deterministic program (wait / press / tap / poke / dump / watchdump /
peek). `capture_venue.py NAME --mode race|stunt|battle --track N [--poke-track] [--car C]
[--drive N]` drives the same menu choices; a venue / car that is locked on a fresh profile is
selected by writing the screen's own index words (track: 0x803BA84C / 0x803BAC78 / 0x803BAC90 +
the bytes the screen keeps; car: the cursor 0x803B9FD0+p / 0x8013A075), the way
tools/content/capture.py does. Archive: `dumps/standalone/emu/` (`vNN_grid.bin.gz` = first race
frame of venue NN with car 0, `cNN_grid.bin.gz` = Track 1 with car NN, the programs and logs,
`drive_t1_emu.log`).

## 4. First-race-frame comparison (`tools/gate/venue_diff.py`, `venue_diff_classes.txt`)

Every differing byte range (gap 16) is put in one class; reports per run in
`dumps/standalone/diff/{vNN,cNN}.txt` (every range listed), totals in `SUMMARY.txt`, the key
structures in `KEY_STRUCTURES.txt` (all 0 except the car records: 0-84 bytes in the unused AI car
slots 6/7 and counters, 266 on OBSTACLE 1; listed in the per-run reports).

| class | bytes (T1) | explanation |
|---|---|---|
| CODE:boot / gamecode / ovl_a / ovl_b | 776 K | the mirror holds no code (docs/074: code is not shipped; the ported C runs instead) |
| RCP_ZBUFFER, RCP_FRAMEBUFFERS, RCP_RDP_FIFO, RCP_RSP_STACK_YIELD | 141 K | RSP / RDP output (the HLE renderer does not write RDRAM) |
| RCP_GFX_POOLS, FRAME_STATIC_DLS | 22 K | the per-frame gfx pools (0x800586D0..0x8007BA50) and static DLs: rebuilt every frame |
| HOST_INFLATE_WINDOWS | 8 K | the ROM inflate's cartridge windows 0x80084A50 / 0x80085A50; the host serves PI reads from named files |
| HEAP_FREE_FILL | 0-126 K | ROM heap blocks freed with the fill word 0x7FFF0BAD (dead memory) that the standalone start never allocated (the car-select screen's per-frame model loads, unported) |
| OS_THREADS_QUEUES | ~11 K | thread contexts, N64 stacks, queues, VI/PI managers: N64 threads run as host threads |
| AUDIO_ENGINE, AUDIO_BUFFERS, AUDIO_HEAP_STATE | 5-90 K | MusyX state / sample buffers: time-dependent (the ROM reaches the first race frame at field ~1000 after a human-speed menu run, the standalone start at 552) |
| LOW_VECTORS | 542 | exception / IPL code at 0x80000000.. (code) |
| MENU_OBJECT_FLAGS | 0.1-4 K | **real, not fixed**: 0x44-byte object records with flag 0x80 set by the SELECT TRACK screen; the ROM's car-select overlay code clears them, the scaffolding does not (sec. 6) |
| UNEXPLAINED | 4.8-25 K | not attributed range by range (listed). Probable sources, not verified per range: the per-frame code of the two skipped screens (0x8038E5DC, 0x803A1EAC, 0x803A0498, 0x8039D300 ...), time (frame counters, RNG, animation timers: 552 vs ~1000 fields, 9 vs 84 fields of load), heap layout (allocation order / sizes) |

Real differences found by the comparison and FIXED this pass: the control mapping (player record
+0x18..; 0x800D7E88(0) missing: the car did not accelerate), the battle team colours (car slot
+2..4; 0x800B2928(1) ran after the confirm), u8 0x8013A074 written in stunt / battle, BATTLE
rec+0x42 / table 0x80110E78 (0x803A1CAC..), the skipped 0x100 state change, the gfx task in flight
at the stop point.

## 5. After the start

* `tools/gate/standalone_drive.sh --venue 0` (the app's library: start + gcb_step, A held) vs the
  emulator (`capture_venue.py d00 ... --drive 700`): GO at 210 ticks vs 231 polls (host loads take
  9 fields, the ROM's 84); after GO vx / x identical at GO+48..72, within ~1% at GO+216
  (`dumps/standalone/drive_t1_*.{txt,log}`).
* `RUSH_SELFTEST=walls` references re-derived from the new start and ROM-checked:
  `tools/gate/walls_rom.sh` with `ROM=800C5644:iii,800CF69C,800E543C:ii` (ROM code in mipsi; code
  bytes copied from the archived emulator capture of the same venue) gives the same trajectories
  as the production ports at every 20th tick (`dumps/standalone/walls_{port,rom}.txt`).
* framesync: the emulator after the race load shows field deltas 2, 2, 5, 2.. and one done toggle
  per frame; the standalone start's first frame has delta 1 (the boot's own phase at the stop),
  then 2. The self-test now checks the delta and the toggle from the second frame on.
* Self-test adaptations (start = first race frame, pre-GO, not mid-race): physics 480 ticks
  (GO ~3.5 s in), interp ticks to GO before recording, walls new ROM-checked references.
  swift tests: tick to GO where the test needs a moving car; steering measured as a heading change
  (with a no-stick control); HLE captured frame >= 50 draws (76 on Track 2's first race frame).

## 6. Remaining

* **Menu code (front-end lane, docs/072 sec. 5)**: SELECT TRACK handler 0x8038E5DC, car-select
  handler 0x803A1EAC and set-up 0x803A0FD8 (overlay parts), 0x803A0498, 0x8039D300, 0x8039E3BC,
  0x8039156C, 0x80391470, players-screen draw 0x80394DD8 / 0x800D91A0 / 0x803A9EEC, 0x803A6B50.
  Until they run as C, `race_menu.c` is the labelled stand-in; delete it then (removal item).
* MENU_OBJECT_FLAGS (sec. 4) and the UNEXPLAINED residue: need those screens' per-frame code.
* The ghost-list compaction of the car-select final frame (0x803A39E0..; game mode 2 only) is not
  in the scaffolding.
* Race-frame stubs reached at the first race frame (other lanes): 0x800C0AC0, 0x8008C884, 0x8008EA10.
* `Rush2049-Mac/scripts/check_audio.sh` step 2 compares with a native proof that starts from the
  emulator's field 2400 (audio lane: a proof from the game's own main-menu state is needed).
* `tools/audio/app/sweep.sh` (audio lane) still points at `Resources/start`: use
  `dumps/standalone/fixtures/start`.
* **The race-load hand ports of `gamecore/race/race_load.c`** (0x800A5BB8, 0x800BB9B0, 0x800F6AB8,
  0x8009508C, 0x8008AD48, 0x80096130; written by the interrupted first run of this lane) are
  validated end-to-end only (31/31 starts reach the first race frame, the key structures equal the
  emulator's, sec. 4) — NOT yet by the mipsi ROM-vs-C oracle (real states, designed perturbations,
  branch coverage, mutation kill). Open item for the next pass.
* The registry types the comparators 0x8009508C / 0x8008AD48 'v' (wrong: the ROM returns strcmp's
  v0). The hand entries keep 'v' (regcheck requires the shadowed signature) and still return v0 in
  PPRet.i; owner of tools/port: change the registry entries to 'i'.
* 0x800B5FC4 (the confirm sound) is called with a0 = 3, the game encoding of an A press (the
  confirm's own test is a0 & 3); the exact pressed word of a real press is not reproduced.

## 7. Files

App: `Sources/Game/GameCore.swift` (Venue.index, `load` / `loadMenuState` via
`gcb_standalone_start`, car names via `gcb_resource_ram_read`), `Sources/UI/Frontend.swift` (slices
of the SELECT MODE state via `gcb_standalone_read`, strings via `fe_str`),
`Sources/GameCoreBridge/gcb.c` / `include/gcb.h` (standalone start, stop modes MAINMENU 410 /
MODESELECT 530 / GRID, cache, `gcb_standalone_read`, in-flight task, `GCB_SA_TRACE=1`),
`Sources/Game/SelfTest.swift`, `Tests/Rush2049Tests/GameCoreTests.swift`, `Resources/README.md`.
The snapshot loaders `gcb_load_snapshot*` stay in gcb.c for development tools on fixtures only.
gamecore: `race/race_menu.c`, `race/race_load.c`, `ported/hand/snapfree_adapters.{c,mk}`.
Tools: `tools/gate/standalone{,_app,_drive}.{c,sh}`, `venue_diff.py`, `venue_diff_classes.txt`,
`rdram_diff.py`, `mipsi_trace.c`, `walls_rom.{c,sh}` (new start), `main_thread_oracle.sh`
(fixtures), `emu/`. Fixtures: `dumps/standalone/fixtures/{start,frontend}` (the old snapshots,
`scripts/make_snapshots.sh` writes there now).

## 8. Commands

```
GC_BUILD_DIR=/tmp/snapfree-build9 tools/gate/standalone_app.sh --venue V [--car C] [--fork] [--dump F]
GC_BUILD_DIR=/tmp/snapfree-build9 tools/gate/standalone_drive.sh --venue 0 --ticks 700
python3 tools/gate/emu/capture_venue.py vNN --mode race|stunt|battle --track V --poke-track --car C
python3 tools/gate/venue_diff.py dumps/standalone/emu/vNN_grid.bin.gz OURS.bin --venue V [--list ALL]
GC_BUILD_DIR=/tmp/snapfree-build9 [ROM=800C5644:iii,800CF69C,800E543C:ii] tools/gate/walls_rom.sh
```
## 9. Gates (final tree, all run in this pass; outputs `dumps/standalone/gates/gate{1..4}_final.txt`)

| gate | command | result |
|---|---|---|
| 1 | `cd gamecore && GC_BUILD_DIR=/tmp/snapfree-gate sh run_all.sh` | PASS: 21 pass, 0 fail, 1 skip (ai: no test.sh). The first run failed `ported` (regcheck: comparator ret 'i' vs registry 'v', 0x800B5FC4 called without its argument); fixed, rerun clean |
| 2 | `GC_BUILD_DIR=/tmp/snapfree-build9 tools/playable/run --resources Rush2049-Mac/Resources --modes` | no regression vs `dumps/standalone/modes_table_start.txt`: title 439 frames / 0 own stubs; race / stunt / battle / obstacle reach 0x80; attract 292 -> 296 frames (0x800F6AB8 now ported, next stub 0x800AD4C8) |
| 3 | `GC_BUILD_DIR=/tmp/snapfree-gate-app sh tools/gate/app_selftest.sh` | ALL PASS (swift test 12/12, physics, walls, interp, framesync, hleinterp, audio, main_thread_oracle, blend mid) |
| 4 | `GC_BUILD_DIR=/tmp/snapfree-gate-app tools/gate/no_rom.sh --strict` | PASS; every app self-test PASSES with `Resources/start` hidden (none BLOCKED; the folder no longer exists, so the canary is vacuous for it) |
