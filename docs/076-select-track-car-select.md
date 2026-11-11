# 076 — SELECT TRACK and car select on real C (lane fe10)

## 1. Result

From power-on, `tools/playable/run --modes` now reaches the first race frame (state 0x200000) through the game's own
SELECT TRACK and car-select code, driven only by the scripts' controller presses (A / D-pad, pads 1 and 2). No value is
injected on that path. Tables: `dumps/fe10/modes_start.txt` (start of the lane), `dumps/fe10/modes_end.txt` (end).
Section 5 summarises them.

New hand ports (overlay image A), all 1:1 from the disassembly and validated against the ROM with the oracle (sec. 3):

| address | function | file | oracle | ROM branch outcomes | mutation |
|---|---|---|---|---|---|
| 0x8038E5DC | SELECT TRACK handler (state 0x80) | `gamecore/frontend/fe10_track.c` `fe_track_screen` | 482/482 | 228/228 | 497/543 = 91.5 % (file) |
| 0x8038B940 | leave SELECT TRACK | `fe10_track.c` `fe_track_leave` | 20/20 | 26/32 (sec. 4) | (same file) |
| 0x803A1EAC | car-select handler (state 0x100) | `gamecore/frontend/fe10_car.c` `fe_car_screen` | 980/980 | 287/292 | 684/708 = 96.6 % |
| 0x803A0FD8 | car-select set-up | `gamecore/frontend/fe10_carsetup.c` `fe_car_setup` | 147/147 | 91/96 | 484/488 = 99.2 % |

The ROM paths the batch-9 audit found faked by `gamecore/race/race_menu.c` now run in these ports:
- the profile writes through 0x800CDAE0 (SELECT TRACK, game-mode jump table 0x803B93A8);
- the post-confirm 0x8038B940 call and the 20 x 0x800B4818 loop per player;
- the car-select per-player model loads (0x8008D6B0, 0x80092E2C, 0x8008E398, 0x8008AE8C, 0x8008B0D8), the
  0x800CCA04 / profile+0x4D path, the unlock fix-ups, and the ghost-list compaction / slot handling.
0x800CDAE0's own body (checksum via 0x800B466C, 0x800A2504) is a registry port; it is called, not re-ported here.

## 2. Wiring

- `gamecore/ported/hand/fe10_adapters.c`: `hand_fe10_register()` registers the four image-A ports with origin
  `'A'`. They share the overlay address range with the image-B battle HUD (docs/072 sec. 3).
  `gamecore/boot/boot_overlay.c` `boot_overlay_install()` installs origin-`'A'` entries for image A; every other
  overlay entry is installed for image B.
  - None of the four addresses is a registry or image-B entry (checked against dispatch.tsv), so builds without
    the boot layer that dispatch them by address only reach them from image-A code.
  - An earlier variant, a weak list referenced from boot_frontend.c, broke two links: `gamecore/boot/test.sh` (a
    weak undefined reference does not link on macOS) and the app's duplicate-definition guard
    (`build_gamecore.sh`).
- `gamecore/ported/hand/fe10_adapters.mk` compiles the three sources into the ported library, so the runner and the
  app both get them.
- `tools/playable/run.c` sets `race_load_spin_hook = boot_os_spin`, as gcb.c does for the app. Without it, the
  gfx-task busy-waits of ported code outside game_loop (race load 0x800A5BB8, the leave 0x8038B940) hit a fatal
  error in the runner. The discovery run of the race script died there before this change.

## 3. Validation

`GC_BUILD_DIR=... sh gamecore/frontend/test_fe10.sh` (add `FE10_MUTATION=1` for mutation) runs the following:
- `gamecore/frontend/test/oracle_fe10.c`: the boot oracle driver (REF = the ROM function in mipsi, CAND = the C
  port with every callee run as ROM code; all 8 MB of RDRAM, the return value and the stub call log are compared).
  Targets come from `test/fe10_targets.inc`, with one wrapper / table include per source file.
- Cases: `test/gen_cases_fe10.py`, plus `gen_cases_fe10_car.py` and `gen_cases_fe10_carsetup.py`, which it execs.
  The base states are the front-end lane's emulator dumps `gamecore/frontend/fixtures/track.bin.gz` / `car.bin.gz`
  and the m64ctl car-select dumps. Designed perturbations cover:
  - input edge / held / repeat words;
  - cursor row and row kind;
  - every option byte at its wrap edges;
  - game modes 0..7, players 0..4 (6 for the list overrun), attract, venue, entry state;
  - sound handles and fake car-object chains.
- Stubs: callees mipsi cannot run are stubbed on both sides with their arguments logged. These are osRecvMesg
  waits (the SELECT TRACK set-up 0x8038DFEC, the car set-up when called from the handler) and allocators without a
  live pool. The per-frame 0x8038C5EC is also stubbed in the row-kind cases, because it rebuilds the row-kind table.
- `test/mutate_fe10.py`: the boot lane's mutation method. Targets and functions come from each file's
  `fe10-mutate` marker. Survivor lists: `dumps/fe10/mutation_{track,car,carsetup}.txt`.

Summary of the last full run: `dumps/fe10/oracle_summary.txt`.

### Implicit interfaces and stack residue

- **0x8038A820 reads a stack slot that 0x80092360 left behind.** The alpha byte of a row colour is built in the word
  at its sp+0x4C, and on most rows only bytes 0..2 are written. Within the SELECT TRACK frame that word is the slot
  where 0x80092360 (the up / down sound) saved the handler's s0, which is the end pointer of the player-record loop.
  `fe_track_screen` writes that value to `fp - 0x14` after the sound call (`stack_residue()`). Without it, the 24
  up / down cases differ in exactly that byte.
- The car-select statics take register inputs: 0x8039E3BC (player in t4), 0x8039E200 (s1 = cursor, s2 = d),
  0x8039D6A4 (fp = player). 0x8039FF04 reads the player from the caller's sp+0 word. The oracle passes them via
  IPA maps. The ports pass them as pp_call arguments; until those statics are ported they are stubs at run time.
- 0x8008E398 is called with `"iiii"`, returning an int: the ROM keeps its return value as the object handle. The
  registry types it `'v'` (as docs/072 already notes).

## 4. Open branch outcomes

- **track_leave, 6 outcomes:** the two gfx-task spins (0x8038BA14 / BA20 / BA78 / BA84). With a task in flight, mipsi
  spins forever and the C port waits on the host hook (NULL in the oracle), so they cannot be compared there. The
  boot run exercises them.
- **car, 5 outcomes:** the player count or game mode would have to change inside one frame (re-reads after callees).
- **carsetup, 5 outcomes:** the unrolled bounds checks of the 13-car copy are always true, and a `bgez` on a value
  masked with `& 0xFF` is dead.

## 5. Modes (`tools/playable/run --resources Rush2049-Mac/Resources --modes`)

`dumps/fe10/modes_start.txt` is the table at the start of the lane; `modes_end.txt` is the table after the second
round (sec. 6). Fields of the first race frame (state 0x200000) and of racing (0x400000), from power-on:

| mode | start of lane | first round | after the second round |
|---|---|---|---|
| race | stopped at 0x80 | 0x200000 at 690, 0x400000 at 900 | same; 2400 fields, 8 stubs (UI draw callbacks + race-frame stubs) |
| stunt | stopped at 0x80 | 770 / 980, but on venue 0 (set-up stubbed) | venue 14 (the set-up's own default); 7 stubs |
| obstacle | stopped at 0x80 (script ran SINGLE RACE) | SINGLE RACE | **OBSTACLE**: game mode 5, venue 18, unlocked through the CHEATS screen (sec. 8) |
| battle | stopped at 0x80 | 750 / 960, then hung in pickup_respawn | **no hang**: 2400 fields, SUMMARY; pickup count s8 0x80399AE0 = 8 at the first race frame, as the emulator's v06 |

The battle hang (load10, docs/077 sec. 11.2: pickup count 0) was caused by the silent stubs of the menu statics. With
them ported the count goes 0 -> 8 as in the emulator. `tools/playable/known_issues.txt` lists nothing now.

**Gate (item 3 of the second round).** `tools/playable/run --modes` ends with a verdict (`tools/playable/modes_verdict.py`,
lines prefixed `# `, exit code 1 on FAIL):
- a run that ended in DIED, TIMEOUT or without a summary FAILs;
- a race-mode script (race, stunt, obstacle, battle) that never reaches 0x200000 FAILs;
- a (mode, kind) pair listed in `tools/playable/known_issues.txt` is reported KNOWN instead.

`tools/gate/no_rom.sh` step 2b runs the same verdict on its sandboxed table.

The runner has `--timeout SECONDS` (default `$PLAYABLE_TIMEOUT`, else 600; 0 = no limit). The SIGALRM handler is
async-signal-safe: it formats its PLAYABLE / TIMEOUT lines by hand into a stack buffer and uses `write(2)`.

`--dump-first STATE_HEX FILE` writes the mirror at the first retrace whose state has a bit of STATE.

Unchanged against the start: title (439 frames, 0 stubs), title_menu, the menu_* rows, and attract (296 frames).
`first_own_stub` of race / stunt / battle is still the players-screen draw 0x80394DD8 at field 422. For obstacle it is
now the CHEATS draw callback 0x803A5358 at field 598 (frames_before 291 > 203).

## 6. Second round: the statics on the path (V3)

Every static the handlers call on the SELECT TRACK / car-select path is now a validated port. The oracle runs over all
of them; the summary is in `dumps/fe10/oracle_full.txt`.

| group (file) | functions | oracle | branch outcomes | mutation |
|---|---|---|---|---|
| tracksetup (`fe10_tracksetup.c`) | 0x8038DFEC set-up, 0x8038B834 venue test, 0x8038ACB0 row test (k in a1), 0x8038C93C screen objects, 0x8038CD14 venue models | 143, 184, 229, 21, 42 / all identical | 58/60, 18/18, 38/38, 10/10, 74/96 (the 22 open: IDO div traps, guards on constants) | 1065/1120 = 95.1 % |
| trackframe (`fe10_trackframe.c`) | 0x8038C5EC per-frame, 0x8038BBB4 rows, 0x8038AE50, 0x8038B388, 0x8038AEB0 venue load, 0x8038B3EC venue anim, 0x8038A820 venue draw, 0x8038A634 light | 128, 94, 4, 5, 81, 73, 62, 55 | 35/36, 80/88, 100 %, 3/6, 48/48, 25/28, 71/72, 14/30 (open: IDO float->u32 / div guards, gfx waits) | 1150/1180 = 97.5 % |
| carfns1 (`fe10_carfns1.c`) | 0x8039D05C leave, 0x803A0498 ghost slots, 0x8039D300, 0x8039D494, 0x8039E3BC (t4), 0x8039FF04 (caller sp+3), 0x8039E200 (s1, s2), 0x8039156C, 0x80391470, 0x8039D6A4 (fp) | 20, 153, 13, 343, 20, 24, 728, 2, 2, 120 | 34/34, 239/264, 100 % ..., 74/82 (open: unrolled-loop / float->u32 arms) | `dumps/fe10/mutation_carfns1.txt` |
| carfns2 (`fe10_carfns2.c`) | 0x8039EF08 per-frame, 0x80390DCC car model, 0x80390BC0 sound alloc, 0x8039ED20, 0x8039E444 stats (s6), 0x80390A28 wheels (a0, s3), 0x80390D2C sound release | 183, 64, 14, 10, 32, 22, 9 | 115/128, 60/60, 18/18, 6/6, 54/58, 8/8, 5/8 (the resident-wait loop) | 1083/1210 = 89.5 % (0x80390D2C added after) |
| cheats (`fe10_cheats.c`) | 0x8039C910 CHEATS screen (state 0x08000000) | 408 | 58/58 | 207/211 = 98.1 % |

Every implicit input is an explicit C parameter. The oracle passes it with `argregs` / IPA maps (the t4, s1/s2, fp, s6,
a1 and caller-stack-word statics). The ROM's home-slot spills are kept.

0x80390D2C waits for a resident resource (0x800AC898) in a busy loop. On the N64, time passes there through
interrupts; the port hands time on through the same host hook as the gfx waits.

**Not ported:** the UI draw callbacks, which are reached indirectly:
- SELECT TRACK: 0x803AE63C / 0x803AE940 / 0x803AECE4;
- car select: 0x803A3DA4 / 0x803A4134 / 0x803A3A6C / 0x803A4340 / 0x803A44FC;
- CHEATS: 0x803A5358;
- earlier screens: 0x80394DD8, 0x800D91A0, 0x803A9EEC, 0x803A6B50.

They draw; the key-structure gate (sec. 7) shows no menu state they would have to leave behind.

`fe10_track.c` after the survivor round: 524/543 = 96.5 % (`dumps/fe10/mutation_track.txt`). The designed cases cover:
- stale option bytes on confirm and on the venue reload;
- the held / repeat mask neighbour bits and the d negation threshold 1/2/3 (+ its neighbour byte);
- the venue wrap with every venue accepted, and the secondary index edges;
- kind 13 with 0x3FFFF and kind 17 at 1;
- a 9 x 7 x 4 grid of visible-window cases with the row-kind rebuild stubbed;
- the venue-shown odd-address neighbours, the end calls logged;
- the leave's glyph rows with distinct words and a logged string call;
- stack residue with 0 / 2 / 3 / 4 players.

The remaining survivors, each with the reason it cannot be killed:
- the hardware-wait guard;
- the glyph-index arithmetic, which the stubbed string handle 0 cannot reach;
- the s16 player-count odd address;
- the switch clamp 21 -> 22, which is equivalent;
- the venue wrap 0x12 -> 0x13, which is equivalent: the rejected venue is stepped again to the same result;
- the option loop 0x29 -> 0x2A, an extra profile byte equal to the current one.

**Stack residue, second finding.** Two designed cases stubbed 0x8038B834 (every venue accepted). The stub drops that
callee's frame, so the slot 0x8038A820 reads its alpha byte from (`fp - 0x14`) then held an older ROM register save
(0x29, the option loop's end index). The C port cannot have that value. Those two cases are left out; with the real
callee the slot is identical.

## 7. Key-structure gate (`tools/gate/playable_keys.sh`)

For each run:
1. tools/playable boots from power-on and drives the menus with `tools/playable/keyscripts/RUN.txt`, the same choices
   as the emulator capture `dumps/load10/emu/RUN.prog`.
2. It dumps the first race frame (`--dump-first 200000`).
3. `tools/gate/key_structures.py --check tools/gate/playable_keys_known.txt` compares it with the emulator's
   `RUN_grid`.
4. The gate FAILs on any unlisted difference and on a run without a dump.

The known list holds only `car_records_6_7`: bit 0 of +0x14 of the 0x70-byte entries (and c02's +0x246..), set by the
race load. It is the same set as the app start (tools/gate/key_structures_known.txt, owner load10).

| run | menus | result |
|---|---|---|
| c02 (SINGLE RACE, venue 0, car 2) | no car change | **match**: all 14 gated structures equal except the known car_records_6_7. mode+venue, humans, carslots, playerrecs, table_E78, load_globals, slots, slots+0x10, slot_dirs, venue record / pointers, ghost tables and car_records_0_5 are all 0. Before the second round: carslots 6, slots 13, slots+0x10 20, slot_dirs 33, car_records_0_5 153, option bytes 0x80146115+. |
| v00 (venue 0, car 0) / v14 (STUNT venue 14, car 0) | two D-right on car select | 0x80390D2C registered: **DIES** at the car change (field 675 / 755), `pp_fault bad address 0x16` in the render walk. Not registered (current, sec. 10): reaches the race; differs only in slots+0x10 (6 bytes) and the known car_records_6_7. |

The v00 / v14 deaths are blocked outside this lane. On a car change, 0x80390D2C releases the previous car's sound
record: resource slot release 0x80096130, and 0x800FE4AC frees the car's model block. The next scene walk dies.
- The same death happens with every fe10 group run as ROM code: `FE10_SKIP=core,tracksetup,trackframe,carfns1,carfns2
  tools/playable/run --discover`, where all menu code is the ROM's own. The cause is therefore in the C render / object
  path, not the menu ports.
- Before 0x80390D2C was ported, its silent stub skipped the release: v00 / v14 reached the race, with only
  slots+0x10 (6 bytes) and car_records_6_7 differing.
- Repro: `GC_BUILD_DIR=/tmp/x tools/gate/playable_keys.sh v00`.

## 8. OBSTACLE from power-on (`tools/playable/scripts/obstacle.txt`)

OBSTACLE (mode 5) is locked on a fresh profile. The script unlocks it the way a player does:
1. the CHEATS-menu code on the main menu (code record 21);
2. D-down x5, A: the CHEATS screen (state 0x08000000; its handler 0x8039C910 is now ported);
3. down to item 15 (ALL TRACKS), its code, D-right = ON;
4. B back to the main menu, D-up x5 to PLAYERS;
5. SELECT MODE D-down x5, A, A, A.

The steps come from the CHEATS screen's own code records (ovl_a data 0x803B3460) through
`tools/playable/gen_cheat_script.py 15 5`, the path the emulator captures take (tools/gate/emu/capture_load10.py).
The first race frame has game mode 5, venue 18.

## 9. The app's standalone start without scaffolding; race_menu.c deleted

`gamecore/race/race_menu.c` (the labelled scaffolding that wrote SELECT TRACK / car-select outputs) is deleted, together
with its line in `hand/snapfree_adapters.mk`. The coordinator found that with the real car-select ports registered, the
scaffolding's injection hung the app's standalone start (first_frame_keys v00 / v01 / v02).

`Rush2049-Mac/Sources/GameCoreBridge/gcb.c` `gcb_standalone_*` now drives every menu with pad presses only (`sa_build`),
exactly the path of the emulator captures (tools/gate/emu/capture_load10.py):
- START x2;
- when the venue or car is locked on a fresh profile: the CHEATS-menu code, then CHEATS item 14 / 15 ON. The code steps
  come from the CHEATS screen's own records, read from the mirror at field 400;
- PLAYERS (battle: 2 players; pad 2 confirms too);
- SELECT MODE: D-down x 0 / 3 / 4 / 5;
- SELECT TRACK: D-right x the venue offset, A;
- car select: D-right x the car's place in the screen's own order, A.

Other details:
- OBSTACLE has its own path: `GCB_SA_OBSTACLE` in gcb.h; `gcb_standalone_venue(18, ..)` uses it.
- The development pokes are written at the first car-select frame.
- The header comments of gcb.h / GameCore.swift are updated.

Result (`tools/gate/first_frame_keys.sh --runs c02`):
- c02 matches the emulator in every gated structure except the known car_records_6_7. Its slots+0x10 entry in
  `tools/gate/key_structures_known.txt` is removed: the menus now leave that word as the ROM does.
- Every run with a car change (v00..v18 use car 0, two D-right) dies in the render walk described in sec. 7. That is the
  same downstream fault as tools/playable's v00 / v14.

## 10. Remaining

- **0x80390D2C is ported and validated but not registered.** The function is fe_car_snd_release, kept in
  `fe10_carfns2_pending[]`.
  - Registered, it releases the previous car's model resource on a car change, exactly as the ROM does.
  - The next render walk then faults. `pp_particle_system` (gen/track/scene_walk.c) computes
    `set = *(0x801161F4 + (model >> 10) * 8) + (model & 1023) * 88`. For objects 46 / 53 (models 0x5000 / 0x5400,
    resource slots 20 / 21 of resource 0x5A) the slot directory is 0 after the release, and their flags 0x42E1C lack
    the hide bit 0x80000000. So set = 0, and the load from 0x16 faults.
  - The ROM's own menu code run in mipsi gives the same death (`FE10_SKIP=... tools/playable/run --discover`). The
    defect is therefore downstream, in a C object / render port that keeps those objects shown.
  - While the address stays a LOUD stub, every pad-driven car change reaches the race. The known slots+0x10 bytes of
    v00 / v14 (`tools/gate/playable_keys_known.txt`) are the only cost: the old car's slot keeps its +0x10 word.
  - Owner: render / object ports. Repro: register `&e_sndrel`, then
    `GC_BUILD_DIR=/tmp/x tools/gate/playable_keys.sh v00`.
- **The UI draw callbacks** (sec. 6).
