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

## 11. Lane fedraw: the UI draw callbacks and the remaining menu stubs (V3)

Every own stub that `tools/playable/run --modes` reported on the menu path is now a validated hand port. In the
modes table every menu / race script runs with **0 stubs** (`dumps/fedraw/modes_start.txt` -> `modes_end.txt`);
the attract animation task 0x800C0AC0 is ported and validated (held back in batch 10, registered in batch 11: sec. 11.3):

| mode | first own stub before (field) | after | stubs before -> after |
|---|---|---|---|
| race | 0x80394DD8 players draw (422) | 0x800C0AC0 at 690 (state 0x200000, race scene; held back) | 8 -> 1 |
| stunt | 0x80394DD8 (422) | none | 7 -> 0 |
| battle | 0x80394DD8 (422) | none | 8 -> 0 |
| obstacle | 0x803A5358 CHEATS draw (598) | 0x800C0AC0 at 1760 (state 0x200000; held back) | 9 -> 1 |
| menu_video | 0x8010F218 VIDEO callback (502) | none | 1 -> 0 |
| attract | 0x800C0AC0 attract animation task (610) | 0x800C0AC0 (ported, held back: sec. 11.3) | 1 -> 1 |
| title, title_menu, menu_options, menu_audio | none | none | 0 -> 0 |

No menu screen (title, main menu, options / audio / video, players, SELECT MODE, CHEATS, SELECT TRACK, car
select) reaches an own stub any more; the only one left on any script is the held-back 0x800C0AC0 (attract, and
the race scene of race / obstacle). Stunt / battle run 1200 frames stub-free (was 203); the race-frame stubs
0x8008C884 / 0x800DFBA0 of the start table are gone (raceframe lane, in parallel). Verdict PASS.

### 11.1 Ports

One file per group (`gamecore/frontend/fe10_<group>.c`, entries `fe10_<group>_entries` in
`hand/fe10_adapters.c`, `hand/fe10_adapters.mk`; oracle `test/fe10_{w,t}_<group>.inc`, cases
`test/gen_cases_fe10_<group>.py`). Overlay functions origin 'A', main-image functions origin 'h'.
Oracle (all differentials identical, 8 MB + return value + logged stub calls), ROM branch outcomes, mutation
(per file; survivors with reasons in `dumps/fedraw/mutation_<group>.txt`):

| group | function | role | oracle | branch outcomes | mutation (file) | level |
|---|---|---|---|---|---|---|
| trackdraw | 0x803AE63C | SELECT TRACK venue box | 894/894 | 38/38 | 502/507 = 99.0 % | V3 (file mutation >= 80 %) |
| | 0x803AE940 | arrows | 686/686 | 39/42 | | V3 (file mutation >= 80 %) |
| | 0x803AECE4 | row texts | 261/261 | 52/54 | | V3 (file mutation >= 80 %) |
| cardraw | 0x803A3DA4 | car-select stat bars | 669/669 | 30/30 | 675/708 = 95.3 % | V3 (file mutation >= 80 %) |
| | 0x803A4134 | list cells | 548/548 | 20/20 | | V3 (file mutation >= 80 %) |
| | 0x803A3A6C | stat-bar colour | 429/429 | 24/24 | | V3 (file mutation >= 80 %) |
| | 0x803A4340 | one-player labels | 176/176 | 14/16 | | V3 (file mutation >= 80 %) |
| | 0x803A44FC | names / stat rows / ghost list / waiting text | 251/251 | 62/68 | | V3 (file mutation >= 80 %) |
| plydraw | 0x80394DD8 | players-screen draw (player in the caller's sp+0 word) | 242/242 | 176/184 | 473/517 = 91.5 % | V3 (file mutation >= 80 %) |
| menudraw | 0x803A5358 | CHEATS draw | 58/58 | 28/28 | 1173/1218 = 96.3 % | V3 (file mutation >= 80 %) |
| | 0x803A6B50 | SELECT MODE draw | 56/56 | 22/22 | | V3 (file mutation >= 80 %) |
| | 0x803A9EEC | players-screen panels | 31/31 | 22/22 | | V3 (file mutation >= 80 %) |
| | 0x803A7B58 (s2) | player panel | 241/241 | 141/146 | | V3 (file mutation >= 80 %) |
| | 0x803A87D4 (s3) | wait panel | 66/66 | 20/20 | | V3 (file mutation >= 80 %) |
| | 0x803A8B74 (sp+0) | name entry | 54/54 | 24/28 | | V3 (file mutation >= 80 %) |
| | 0x803A9088 (s2) | car / ghost panel | 220/220 | 115/118 | | V3 (file mutation >= 80 %) |
| mainui | 0x800D91A0 | name-entry board frame | 677/677 | 214/216 | 418/443 = 94.4 % | V3 (file mutation >= 80 %) |
| | 0x800D816C (t2) | board | 148/148 | 91/100 | | V3 (file mutation >= 80 %) |
| | 0x800D8C58 (sp+0) | board set-up | 9/9 | 20/20 | | V3 (file mutation >= 80 %) |
| | 0x800D7D40 (s4) | clear | 9/9 | 4/4 | | V3 (file mutation >= 80 %) |
| | 0x800D7DC4 | close | 7/7 | 4/4 | | V3 (file mutation >= 80 %) |
| video | 0x8010F218 | VIDEO blit callback | 68/68 | 22/22 | 408/436 = 93.6 % | V3 (file mutation >= 80 %) |
| | 0x8010EA08 | screen-adjust view | 120/120 | 42/46 | | V3 (file mutation >= 80 %) |
| attract | 0x800C0AC0 | keyframe animation task (task, flag) | 842/842 | 129/130 | 778/827 = 94.1 % | (sec. 11.1.1) |
| | 0x800C00E0 (s1) | rotation step | 730/730 | 18/18 | | (sec. 11.1.1) |
| | 0x800C04CC (a3) | position step | 684/684 (50 INVALID: designed trunc.w.s overflows) | 29/30 | | (sec. 11.1.1) |

The `level` column is what `tools/coverage/lane_evidence.py` reads. The non-attract groups' V3 rests on the
per-file kill rate (every function of the file under one rate), not on a per-function measurement.

#### 11.1.1 attract (0x800C0AC0 / 0x800C04CC / 0x800C00E0): per-function mutation (batch 11 audit)

`mutate_fe10.py` measures the whole file. Per function, on the raceframe case set (docs/082 sec. 1.3.1,
`gamecore/race/rftest/mutate_rf.py`, all sites, PPArg counts of `CV(...)` not counted):

| addr | function | killed / counted | level |
|---|---|---|---|
| 0x800C0AC0 | fe_attract_anim (+ helpers) | 485/548 = 88.5 % | V3 |
| 0x800C04CC | att_pos | 198/227 = 87.2 % | V3 |
| 0x800C00E0 | att_rot | 82/99 = 82.8 % (79.6 % with the count mutants counted) | V3 (margin) |

Whole file on the fe10 case set, re-measured after the batch-11 comment edit changed the file's hash
(`dumps/fedraw/mutation_attract.txt`): 778/827 = 94.1 % (9 equivalent), the same as before the edit.

Open branch outcomes are dead arms (IDO float->u32 trap retries, sign tests after unsigned loads, divide traps on
constants, loop guards); each port's header / mutation file names them. Full run summary:
`dumps/fedraw/oracle_full.txt`.

Base states: the load10 emulator dumps, `gamecore/frontend/fixtures/*`, m64ctl dumps; new emulator captures from
power-on with pad input only for VIDEO and attract (`dumps/fedraw/emu_{video,attract}_*.bin.gz` + `.prog`), and
two states with the name-entry board built by the ROM's own 0x800D8C58 in mipsi (`dumps/fedraw/mainui_mkbuilt.c`).
Display-list cursor 0x80149438 is 0 in every between-frame capture: the draw cases point it at a free page.

Findings:
- `slot_state_setup` 0x800B4200 takes its font in s2 (set in the jal delay slot): IPA map `800B4200=s2`.
- 0x800D8078 (registered, wave2/vehicle) is on the name-entry path; its port is provisional.
- 0x800B4360 (sprintf, generated port, known VARARGS KFAIL) is called by these draws; with 2..n int words it works.
- `test/oracle_fe10.c` decoded branch coverage from the last case's snapshot, which may hold the other overlay
  image ("branches 0"); it now decodes from each target's own first dump.

#### 11.1.2 SELECT TRACK / car select / CHEATS groups per function (batch 12, docs/087)

Per-function measurement (`test/mutate_fe10.py --file F --targets T --funcs BODY,HELPERS --per 60 --seed 7`: only that
function's body and its own static helpers mutated, only its oracle target run). Oracle / outcomes / dumps over the
batch-12 case set (the sec. 6 cases + the second base states c05 / v06 of `dumps/load10/emu`), `dumps/fe12/fe10_oracle_full.txt`.
Level: V3 = oracle identical, outcomes >= 80 %, >= 2 dumps, mutation >= 80 %; V2 without the mutation; else V1.

| addr | function (target) | oracle | branch outcomes | dumps | mutation (function) | level |
|---|---|---|---|---|---|---|
| 0x8038A634 | fe_track_light (`tf_light`) | 63/63 | 14/14 = 100.0 % (of 30; 16 HWONLY) | 3 | 60/60 = 100.0 % | V3 (16 HWONLY excluded) |
| 0x8038A820 | fe_track_venue_draw (`tf_venue_draw`) | 70/70 | 71/72 = 98.6 % | 3 | 59/60 = 98.3 % | V3 |
| 0x8038ACB0 | fe_track_row_ok (`tracksetup_row_ok`) | 237/237 | 38/38 = 100.0 % | 3 | 60/60 = 100.0 % | V3 |
| 0x8038AE50 | fe_track_snd_stop (`tf_snd_stop`) | 12/12 | 4/4 = 100.0 % | 3 | 12/12 = 100.0 % | V3 |
| 0x8038AEB0 | fe_track_venue_load (`tf_venue_load`) | 89/89 | 48/48 = 100.0 % | 3 | 60/60 = 100.0 % | V3 |
| 0x8038B388 | fe_track_snd_release (`tf_snd_release`) | 17/17 | 6/6 = 100.0 % | 3 | 10/11 = 90.9 % | V3 |
| 0x8038B3EC | fe_track_venue_anim (`tf_venue_anim`) | 81/81 | 25/28 = 89.3 % | 3 | 57/59 = 96.6 % | V3 |
| 0x8038B834 | fe_track_venue_ok (`tracksetup_venue_ok`) | 192/192 | 18/18 = 100.0 % | 3 | 20/21 = 95.2 % | V3 |
| 0x8038B940 | fe_track_leave (`track_leave`) | 30/30 | 26/32 = 81.2 % | 3 | 58/60 = 96.7 % | V3 |
| 0x8038BBB4 | fe_track_rows (`tf_rows`) | 102/102 | 80/88 = 90.9 % | 3 | 57/60 = 95.0 % | V3 |
| 0x8038C5EC | fe_track_frame (`tf_frame`) | 136/136 | 35/36 = 97.2 % | 3 | 60/60 = 100.0 % | V3 |
| 0x8038C93C | fe_track_screen_objects (`tracksetup_objects`) | 29/29 | 10/10 = 100.0 % | 3 | 60/60 = 100.0 % | V3 |
| 0x8038CD14 | fe_track_venue_models (`tracksetup_models`) | 46/46 | 74/95 = 77.9 % (of 96; 1 HWONLY) | 2 | 56/60 = 93.3 % | V1 (1 HWONLY excluded) |
| 0x8038DFEC | fe_track_setup (`tracksetup`) | 151/151 | 58/60 = 96.7 % | 3 | 58/60 = 96.7 % | V3 |
| 0x8038E5DC | fe_track_screen (`track`) | 672/672 | 228/228 = 100.0 % | 3 | 56/59 = 94.9 % | V3 |
| 0x80390A28 | fe_car_wheels (`carwheels`) | 30/30 | 8/8 = 100.0 % | 3 | 46/46 = 100.0 % | V3 |
| 0x80390BC0 | fe_car_snd_alloc (`carsnd`) | 22/22 | 18/18 = 100.0 % | 3 | 59/60 = 98.3 % | V3 |
| 0x80390D2C | fe_car_snd_release (`carsndrel`) | 17/17 | 5/8 = 62.5 % | 3 | 20/22 = 90.9 % | V1 |
| 0x80390DCC | fe_car_model (`carmodel`) | 72/72 | 60/60 = 100.0 % | 3 | 58/60 = 96.7 % | V3 |
| 0x80391470 | fe_car_80391470 (`car_1470`) | 6/6 | 2/2 = 100.0 % | 3 | 59/59 = 100.0 % | V3 |
| 0x8039156C | fe_car_8039156C (`car_156c`) | 6/6 | 4/4 = 100.0 % | 3 | 25/25 = 100.0 % | V3 |
| 0x8039C910 | fe_cheats_screen (`cheats`) | 408/408 | 58/58 = 100.0 % | 3 | 54/55 = 98.2 % | V3 |
| 0x8039D05C | fe_car_leave (`car_leave`) | 28/28 | 34/34 = 100.0 % | 3 | 55/60 = 91.7 % | V3 |
| 0x8039D300 | fe_car_8039D300 (`car_d300`) | 21/21 | 2/2 = 100.0 % | 3 | 60/60 = 100.0 % | V3 |
| 0x8039D494 | fe_car_8039D494 (`car_d494`) | 351/351 | 70/70 = 100.0 % | 3 | 59/60 = 98.3 % | V3 |
| 0x8039D6A4 | fe_car_8039D6A4 (`car_d6a4`) | 128/128 | 74/82 = 90.2 % | 3 | 52/60 = 86.7 % | V3 |
| 0x8039E200 | fe_car_8039E200 (`car_e200`) | 736/736 | 52/52 = 100.0 % | 3 | 55/58 = 94.8 % | V3 |
| 0x8039E3BC | fe_car_8039E3BC (`car_e3bc`) | 28/28 | 4/4 = 100.0 % | 3 | 18/18 = 100.0 % | V3 |
| 0x8039E444 | fe_car_stats (`carstats`) | 40/40 | 54/58 = 93.1 % | 3 | 42/56 = 75.0 % | V2 |
| 0x8039ED20 | fe_car_tint (`cartint`) | 18/18 | 6/6 = 100.0 % | 3 | 20/26 = 76.9 % | V2 |
| 0x8039EF08 | fe_car_frame (`carfrm`) | 191/191 | 115/128 = 89.8 % | 4 | 51/60 = 85.0 % | V3 |
| 0x8039FF04 | fe_car_8039FF04 (`car_ff04`) | 32/32 | 24/24 = 100.0 % | 3 | 57/60 = 95.0 % | V3 |
| 0x803A0498 | fe_car_803A0498 (`car_ghosts`) | 161/161 | 239/264 = 90.5 % | 3 | 52/59 = 88.1 % | V3 |
| 0x803A0FD8 | fe_car_setup (`carsetup`) | 155/155 | 91/96 = 94.8 % | 5 | 60/60 = 100.0 % | V3 |
| 0x803A1EAC | fe_car_screen (`car`) | 988/988 | 287/292 = 98.3 % | 3 | 55/58 = 94.8 % | V3 |

### 11.2 sbs D5 (race1p frame 327, byte 0x802F114F): stack residue on the SELECT TRACK set-up frame

The alpha byte 0x8038A820 copies from its sp+0x4C word (sec. 3, `stack_residue()`) is the game thread's word
0x80031C4C (emulator write watch, `tools/sbs/sbs.sh watch OUT 80031C4C 80031C50 324 327`; fe_track_screen's
ROM sp is 0x80031C60, from the saved ra 0x800FD320 of SELECT MODE at 0x80031C94). Its last writers before the
venue draw:
- **set-up frame (326):** 0x800B37E8 (sound_control, called last by the set-up 0x8038DFEC) spills its a1 = 0
  into the set-up's home slot sp+4. Fixed: `fe_track_setup` mirrors that spill (`pp_st_u32(fp + 4, 0)`). The
  first divergence moves 327 -> 328.
- **steady frames (327..):** the previous frame's 0x800A04C4 (Input_ProcessGameplayPad, frame 0x100, called by
  game_loop 0x800FD464) saves the game thread's s3 (always 0) at its sp+0x5C = game_loop sp - 0xA4. In the C
  shadow stack this slot is game_loop fp - 0x8C, because the generated dispatcher 0x800FD238 keeps no 0x18 ROM
  frame. The mirror belongs to `gamecore/boot/boot_spine.c` (boot lane, not this lane's file):
  `dumps/fedraw/boot_spine_residue.patch`. With it (tested in a copy of the tree) the first divergence moves to
  frame **379**: 0x80156BB8 (the loader queue's validCount: 1 in the ROM, 0 here) at the SELECT TRACK -> car
  select load request, a thread-timing difference outside the front end. The gate cannot pass anyway while the
  KNOWN timeline split D7 (rng_seed at frame 529) stands.

  **Batch 11:** the patch is applied in `gamecore/boot/boot_spine.c` (both pad-update call sites of game_loop; the
  ROM prologue of 0x800A04C4 is `addiu sp, sp, -0x100` with the callee-saved spills at sp+0x5C..0x74, checked in the
  ROM bytes). `tools/sbs/gate.sh`: frames 0..378 compared clean, first unexpected difference at frame **379**
  (16 KB block 0x80154000: the loader-queue validCount 0x80156BB8), timeline KNOWN D7 at 529; verdict still FAIL.

### 11.3 0x800C0AC0 registered (batch 11 integration)

Held back during batch 10 (below, kept for the record); registered in batch 11 as the one port of 0x800C0AC0 /
0x800C04CC / 0x800C00E0 (the raceframe duplicate was dropped, docs/082 sec. 1.4). What it exposed, settled:
- **walls obstacle1.** `tools/gate/walls_rom.sh` with `ROM=800C5644:iii,800CF69C,800E543C:ii,800C0AC0:ii` (face
  contact, reset check, car reset AND the animation task as the ROM's own code in mipsi) gives the same trajectory as
  the ports at every 20th tick in all five venues (`dumps/int11/walls_rom.txt` == `walls_port.txt`; 28 350 ROM calls
  of 0x800C0AC0). New reference obstacle1 tick 880 = (1.6136, -1.6979, 23.0457) in `SelfTest.swift`; the other four
  venues are unchanged.
- **first race frame (+29 bytes in car_records_6_7 of c02 / v00).** Snapshot timing, not a call-count difference.
  The emulator's `NAME_grid` is taken at the first controller poll with state 0x200000: the sim thread (RUNNING)
  reads the pads at a retrace while the game thread (OSThread 0x800344E0, RUNNABLE) is preempted mid-frame. Its saved
  context unwinds (ROM prologues) to string_copy_format <- 0x8010E0FC <- PhysicsObjectList_Update 0x800B0868+0x44 (the
  task-function jalr) <- game_loop+0x258 in both v00 and c02: the object walk of the first race frame is under way and
  has not reached the 21 animation tasks (all at time 0). Our run (traced: every 0x800C0AC0 call with state and frame
  counter) makes no call during the load (state 0x80000) and the first walk in the first frame with state 0x200000,
  21 calls once per frame, the same order as the ROM's list; `tools/playable` dumps at the retrace after that frame,
  so 15 of the 21 tasks show one step (time 0.0333). The 29 bytes are those entities' matrix / position (E+0x14..+0x42)
  and E+0x64. Entered with this justification in `tools/gate/playable_keys_known.txt` (and the first_frame_keys sets).

#### 11.3.1 Batch-10 note (held back)

`fe10_attract.c` keeps its three entries in `fe10_attract_pending[]` (`fe10_attract_entries` is empty), as
0x80390D2C was held in sec. 10. With them registered (run of this lane, all ports in):
- `tools/playable/run --modes`: every script 0 stubs, attract included (attract 1800 fields, no death).
- `tools/gate/playable_keys.sh`: c02 / v00 car_records_6_7 +29 bytes. These are the race scene's animated objects
  (entities 0x8014DFA0.., tasks with function 0x800C0AC0 in the list 0x801391F0, identical in both): at the first
  race frame ours have taken one animation step (S+4 time = 0.0333) where the emulator's are still at time 0.
  The port matches the ROM on all 570 race-grid tasks of the load10 captures (`/tmp`-only case file, made from
  every `*_grid` / `*_load_09` dump's task list), so the extra step is a call-count / sampling difference at the
  race start, not the port.
- `RUSH_SELFTEST=walls` (app_selftest, no_rom): obstacle1 at tick 880 is (1.61, -1.70, 23.05) instead of the
  reference (1313.32, 0.52, 48.34); every other venue unchanged. That reference (docs/075 sec. 5) was derived
  with 0x800C0AC0 a silent stub (only the physics functions were swapped for ROM code), i.e. with obstacle 1's
  moving obstacles frozen.
Bisected with `FE10_SKIP=<group>` (only `attract` restores both). To register: move the entries, then re-derive
the walls reference with the obstacles animated (emulator drive of venue 18) and settle the first-race-frame step
with the load10 / timing owners.
