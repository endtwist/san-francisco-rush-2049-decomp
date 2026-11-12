# 083 — Never-entered functions: why, and what they are

Lane "deadcode". Owned paths: `tools/coverage/deadcode/`, `docs/083-*`, `dumps/deadcode/` (local, gitignored).
No game code written. Read with docs/079 (reach map: which functions the 16 scripted sessions entered),
docs/055 (hidden menu items), docs/042 (game states), docs/074 (cartridge sections).

## 1. Result

docs/079 lists **787 inventory functions with 0 entries** in every coverage session ("~788"). A static
reference graph over all four code images explains every one of them:

| class | meaning | direct | transitive (`c*`/`d*`) | total |
|---|---|---|---|---|
| a | no reference anywhere (no jal/j, no lui-pair constant, no data word) | 349 | | 349 |
| b | referenced only by unreachable never-entered code (dead cluster) | 1 | | 1 |
| c | called by entered code; the call site is behind a condition no session met | 185 | 76 | 261 |
| d | address taken by entered code (callback / function-pointer table entry) | 20 | 19 | 39 |
| e | library (libultra, libc, libm, libgcc, inflate, MusyX SDK, GSM islands) with no path from entered code | 117 | | 117 |
| f | not dead: counter blind spot (thread entry, entrypoint, exception, `jr` target) or inventory split | 20 | | 20 |
| | **total** | | | **787** |

Headline facts:
- **231 of the 349 class-a functions are empty bodies (`jr ra; nop`, 8 bytes)**: compiled-out debug /
  hook functions with no remaining caller. Only 118 class-a functions have a body.
- **Class a is robust**: a loose scan (any `addiu/ori` low half with a matching `lui` within 64 words,
  any image) and a byte search of all four images plus the 183 inflated resource files find no
  reference to any class-a/b address (two false hits: stack adjusts, and sample data).
- **261 + 39 = 300 functions are live code behind an unscripted condition.** 146 of them are MusyX SDK
  paths (commands the game never sends, internal states); the game-side ones cluster on a handful of
  conditions (sec. 4): no Expansion Pak (23), Controller Pak events (15), RECORDS/TOTALS pages (11),
  hold START at power-on (10, the Controller Pak manager), object/weapon types not spawned (8).
- **20 functions run but the jump counter cannot see them** (class f): `main`, `idle_thread_entry`,
  `game_init`, `__scMain`, the audio / gfx / sim / pak threads, the exception handler. Among them
  `highscore_entry_anim` 0x80104A58 is entered by a `b` from opaque code 0x801046FC that is not in the
  inventory (docs/079 sec. 3.2 already suspected this split).
- **109 class a/b/e functions (14.7 KB of code, excluding empty stubs) carry a V1-V3 / LANE port** -
  effort spent on code the game never runs (sec. 5); the largest is MusyX `func_800268D0` (3,840 B, V3).
- **Spot validation (sec. 6): 6 emulator sessions; 4 predictions fully confirmed, 1 partly, 1 failed.**

## 2. Method

`tools/coverage/deadcode/graph.py` (static, 0.4 s) inflates the images with the sha-checked loader of
`tools/plan/inventory/build_inventory.py` and decodes every inventory function plus the 4 extra MusyX/GSM
functions (true extents from the docs/074 MANIFEST) and 10 **opaque code runs** between inventory
functions in the game image (e.g. 0x801046FC, 860 bytes). Edges, each with its site PC:
- `call` (jal, bgezal/bltzal), `tail` (j outside the body), `bout` (branch outside the body),
- `cptr`: lui/addiu or lui/ori pair (or lui + load/store offset) whose value is a function start,
- data words: every aligned word in the four data sections (boot 0x8002AF80-0x8002E8E0, game .data
  0x8010FD80, ovl1 0x803AF978, ovl2 0x80393B34) equal to a function start, attached to the nearest
  code-referenced label (the table holder) - directly, through a data word pointing into the table, or
  (marked `far`) within 0x4000 bytes,
- fall-through (predecessor without a final unconditional transfer).
Overlay targets 0x8038A400.. called from static/game code resolve to ovl1 or ovl2 by exact start; a call is
flagged ambiguous only when both overlays have a function at that address.

`classify.py` takes "entered" from `tools/coverage/data/levels.tsv` (plus the reach files for the extra
functions) and adds the **live blind spots**: thread entries passed to `osCreateThread` by live code
(fixpoint, so main -> idle -> game_init -> audio/gfx threads), the entrypoint (IPL3), the exception
handler, and `jr` targets loaded by live code (entrypoint -> `main`). Then, first match wins:
f (boundary / blind) -> c (direct call from live code) -> d (pointer in live code or in a table a live
function uses) -> c*/d* (reachable through never-entered functions from a c/d root; BFS, root and chain
recorded) -> e (library) -> b (refs only from unreachable code; cluster roots listed) -> a.

**Guard extraction (class c).** For each live caller the call site's guards are its
**control-dependence** branches: a CFG per function (blocks split at branch targets and after delay
slots; `jr` jump tables resolved from the data section: `lui; addu; lw lo(at)` base, entries inside the
function, bound from the preceding `sltiu`), post-dominators, then every edge A->B where the call block
post-dominates B but not A. Branch operands are described back to globals (names from
`SFRush2049-decomp/symbol_addrs.us.txt` and gamecore `#define`s; **these names are guesses and often
wrong**, e.g. `car_shadow_render` is the audio init, `hud_setup` the audio configure), call results and
switch indices. `overrides.json` holds the hand-checked meaning of the top guard groups and folds
several sites into one *condition* for the ranking (`conditions_ranked.json`).

`listing.py IMAGE:ADDR [FROM TO]` prints a capstone listing with names (used for all hand checks below).

Outputs (committed): `classify.tsv` (addr, image, name, subsystem, level, class, evidence, feature,
condition, suggested_action), `labels.tsv` (sec. 7), `conditions_ranked.json`, `overrides.json`,
`labels_manual.json`, `validation.txt`. Local: `dumps/deadcode/graph.json`, `conditions.json`, `runs/`.

## 3. Per class

### 3.1 f - not dead (20)

| function | evidence |
|---|---|
| game 0x8008A77C `audio_queue_process` | thread entry passed to osCreateThread by car_lod_select @0x800A45F4; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| game 0x8008AA40 `dma_wait_complete` | thread entry passed to osCreateThread by car_shadow_render @0x800A5DF4; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| game 0x8008AC74 `task_complete_signal` | thread entry passed to osCreateThread by car_shadow_render @0x800A5DB8; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| game 0x800992AC `entity_ai_pathfind` | thread entry passed to osCreateThread by hud_setup @0x800C8CAC; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| game 0x800AC75C `brake_force_apply` | thread entry passed to osCreateThread by game_init @0x8000238C; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| game 0x800E7808 `render_thread_entry` | thread entry passed to osCreateThread by game_init @0x800023F8; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| game 0x80104A58 `highscore_entry_anim` | branch from opaque_801046FC 0x801046FC @0x80104A48 (source never entered) |
| static 0x80000400 `entrypoint` | entrypoint (IPL3 jumps here); the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| static 0x8000063C `__scMain` | thread entry passed to osCreateThread by osCreateScheduler @0x80000594; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| static 0x800020F0 `main` | indirect jump (jr) target loaded by entrypoint @0x8000042C; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| static 0x800021A4 `idle_thread_entry` | thread entry passed to osCreateThread by main @0x80002168; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| static 0x80002238 `game_init` | thread entry passed to osCreateThread by idle_thread_entry @0x800021F4; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| static 0x800024FC `audio_thread_entry` | thread entry passed to osCreateThread by game_init @0x80002448; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| static 0x80006BB0 `vi_manager_main` | thread entry passed to osCreateThread by osSetEventMesg @0x80006B4C; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| static 0x8000C980 `__osException` | exception handler (vector preamble copied by osInitialize); the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| static 0x8000C990 `__osExceptionPreamble` | indirect jump (jr) target loaded by __osException @0x8000C984; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| static 0x8000D2A0 `bzero_alt` | fall-through from __osExceptionPanic 0x8000D298 @0x8000D29C (source never entered) |
| static 0x8000DDA0 `osPiSetDeviceTiming` | thread entry passed to osCreateThread by osCreatePiManager @0x800082F8; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| static 0x8000DF80 `osSpTaskLoad_full` | thread entry passed to osCreateThread by osCreatePiManager @0x80008320; the jump counter cannot see thread starts (docs/079 sec. 3.2) |
| static 0x80010A40 `func_80010A40` | thread entry passed to osCreateThread by func_80010C68 @0x80010D0C; the jump counter cannot see thread starts (docs/079 sec. 3.2) |

Action: count them as entered in docs/079 (they are the "upper bound" caveat of docs/079 sec. 3.2), and
add 0x801046FC to the inventory (it is the real start of the high-score entry code; 0x80104A58 is its
tail). `bzero_alt` 0x8000D2A0 follows `__osExceptionPanic` (never returns) and is reached only by that
fall-through: libultra padding, not a real entry.

### 3.2 e - library never reachable (117)

92 MusyX SDK routines (static image 0x8000F680-0x800277D0), 13 libgcc (`__ashldi3` & co.),
10 libultra (e.g. osPfs repair paths, unused VI modes), 1 libc, and the three **GSM 06.10 asm islands**
0x800277D0 / 0x800278C4 / 0x80027B44: no code or data references them, so the game never decodes GSM
audio. These need no port; the ones that have one are listed in sec. 5.

### 3.3 a / b - dead (350)

- 231 empty functions (`jr ra; nop`): 159 game, 63 ovl1, 9 ovl2 (plus one empty libultra and one
  `return 0`). Typical of debug-print / hook functions whose bodies were compiled out; with the bodies
  gone the callers' calls were removed too, so nothing references them.
- 118 with a body: 41 tiny leaves/thunks, 8 unused variants of live functions, 69 unknown (sec. 7).
- b: one cluster, root `func_800CC848` 0x800CC848 (no reference) -> `func_800A1A60` 0x800A1A60
  (docs/048 calls it the pak-note state check).

### 3.4 d - pointers (20 direct)

| function | evidence |
|---|---|
| game 0x8008A6A4 `func_8008A6A4` | address constant in track_process_main 0x800A2D4C @0x800A2EE4 ; address constant in track_process_main 0x800A2D4C @0x800A31A4 ; address constant in track_render |
| game 0x8008AD6C `func_8008AD6C` | address constant in entity_render_mode 0x800965BC @0x80096658 |
| game 0x800949D4 `func_800949D4` | address constant in func_800C813C 0x800C813C @0x800C8340 ; address constant in func_800CC040 0x800CC040 @0x800CC2A8 ; address constant in func_800CD104 0x800CD1 |
| game 0x80094C28 `audio_volume_pan` | address constant in func_800C813C 0x800C813C @0x800C8320 ; address constant in func_800CC040 0x800CC040 @0x800CC298 ; address constant in func_800CD104 0x800CD1 |
| game 0x800DE20C `save_settings` | address constant in func_8039A2A0 0x8039A2A0 @0x8039A304 |
| game 0x800FECA4 `game_timer_display` | data word @0x80110600 label 0x801105E4+0x1C (game), table used by drone_pathfind_main 0x800D71D0 |
| game 0x800FF724 `game_results_input` | data word @0x80112AD4 label 0x80112AB8+0x1C (game), table used by func_800D91A0 0x800D91A0 ; data word @0x80112AF8 label 0x80112AB8+0x40 (game), table used by f |
| game 0x80100564 `func_80100564` | data word @0x80113614 far label 0x80112AB8+0xB5C (game), table used by func_800D91A0 0x800D91A0 ; data word @0x80113908 label 0x8011361C+0x2EC (game), table use |
| game 0x80100D30 `callback_init` | data word @0x801146E0 label 0x801146C4+0x1C (game), table used by game_loop 0x800FD464 |
| game 0x8010C588 `func_8010C588` | data word @0x80117520 label 0x80117518+0x8 (game), table used by race_setup_2 0x800BEAA0 |
| game 0x8010C7CC `func_8010C7CC` | data word @0x80117524 label 0x80117518+0xC (game), table used by race_setup_2 0x800BEAA0 |
| game 0x8010C7F4 `func_8010C7F4` | data word @0x80118BB8 far label 0x80117530+0x1688 (game), table used by audio_channel_setup 0x80094888 ; data word @0x80118BB8 far label 0x80117530+0x1688 (game |
| game 0x8010C974 `func_8010C974` | data word @0x80118BBC far label 0x80117530+0x168C (game), table used by audio_channel_setup 0x80094888 ; data word @0x80118BBC far label 0x80117530+0x168C (game |
| game 0x8010D9CC `func_8010D9CC` | data word @0x801177A8 label 0x80117530+0x278 (game), table used by audio_channel_setup 0x80094888 ; data word @0x801177A8 label 0x80117530+0x278 (game), table u |
| game 0x8010DAF8 `func_8010DAF8` | data word @0x80117928 label 0x80117530+0x3F8 (game), table used by audio_channel_setup 0x80094888 ; data word @0x80117928 label 0x80117530+0x3F8 (game), table u |
| game 0x8010DBB8 `func_8010DBB8` | data word @0x801180D8 far label 0x80117530+0xBA8 (game), table used by audio_channel_setup 0x80094888 ; data word @0x801180D8 far label 0x80117530+0xBA8 (game), |
| game 0x8010DF90 `func_8010DF90` | data word @0x80117538 label 0x80117530+0x8 (game), table used by audio_channel_setup 0x80094888 ; data word @0x80117538 label 0x80117530+0x8 (game), table used  |
| game 0x8010FC70 `func_8010FC70` | data word @0x8011EAB8 label 0x8011EAAC+0xC (game), table used by car_shadow_render 0x800A5D34 |
| game 0x8010FCC0 `synced_model_render` | data word @0x8011EAC8 label 0x8011EAAC+0x1C (game), table used by car_shadow_render 0x800A5D34 |
| static 0x8000D298 `__osExceptionPanic` | address constant in osCreateThread 0x80006F30 @0x80006FC4 |

`__osExceptionPanic` is the return address `osCreateThread` gives every thread (runs only if a thread
function returns). The 0x80117530.. descriptor table (stride 0x30, 232 callback words, 225 of them
entered) holds per-object-type init/update callbacks; the 7 never-entered entries belong to object or
weapon types no session spawned (the contact-mine handler 0x8010C7F4 of docs/047 among them).

## 4. Unscripted conditions, ranked by functions they unlock

"unlocks" = never-entered functions whose only path from live code goes through the condition
(roots + transitive). Sites = guarded call sites folded into the condition. 98 conditions in all
(`conditions_ranked.json`); the long tail is 1-2 functions each.

| # | unlocks | feature | condition (sites) |
|---|---|---|---|
| 1 | 51 | music | MusyX-internal state never reached (library) (35) |
| 2 | 48 | music | MusyX command never issued by the game (dispatcher 0x80023E9C, jump table 0x8002D964) (37) |
| 3 | 23 | expansion_pak | no Expansion Pak (4 MB boot) (2) |
| 4 | 15 | pak_errors | Controller Pak event callback (pak inserted/removed/error during the pak manager poll) (1) |
| 5 | 11 | records_stats | RECORDS -> TOTALS: STATS row values other than the default (10) |
| 6 | 10 | pak_save | hold START (A/START bit) at power-on -> game state 0x04000000 (1) |
| 7 | 8 | battle | object/weapon types never spawned (object descriptor table 0x80117530.., stride 0x30, init/update callbacks) (6) |
| 8 | 7 | unknown | printf %f of NaN / inf / huge values (libc) (4) |
| 9 | 6 | unlocks | unlock earned (CONGRATULATIONS screens) (3) |
| 10 | 5 | ghost_race | ghost playback (race against a recorded ghost) (1) |
| 11 | 5 | race_1p | switch on 0x80140B20 value 1/4 (track/venue index - guess) (5) |
| 12 | 4 | circuit | circuit select: flag at +0x3414 of the selected circuit row set (1) |
| 13 | 3 | car_setup | scroll cars on car select (validated) (1) |
| 14 | 3 | music | func_800C813C: selected through function pointer held by func_800C813C (2) |
| 15 | 3 | pak_errors | track_process_main: NOT(u32 sp+0x110 != u8 u32 u32 (t6 + t7)+0x8+0x0+0x11) @0x800A3078 (1) |
| 16 | 3 | camera | Z trigger during a race (prediction FAILED, sec. 6) (1) |
| 17 | 3 | debug_menu | hidden MAIN MENU item 9 EXIT GAME (enable-table byte 0x803B65ED = 0) (1) |
| 18 | 3 | results_hiscore | core state 0x400 handler 0x800D91A0 table entries (results/continue flow variants) (2) |
| 19 | 2 | physics_ai | transmission_ratio_get: NOT(s16 sp+0xA6 != -2) @0x800AC110 (1) |
| 20 | 2 | unknown | func_8039338C: (0x80146154[OPT+0x4C] != 0x80146160[OPT+0x58]) @0x80393A50 AND/OR (u32 0x80146154[OPT+0x4C] == 0) @0 (1) |
| 21 | 2 | obstacle | game mode 5 = OBSTACLE (verified, batch 12: docs/083 sec. 7.2) (2) |
| 22 | 2 | car_setup | race_setup_2: selected through table entry held by race_setup_2 (2) |
| 23 | 2 | track_world | car_shadow_render: selected through table entry held by car_shadow_render (2) |
| 24 | 2 | frontend_menus | func_8039842C: switch on u32 u32 sp+0x74+0x0 (cases < 7): case 4 of jump table 0x803B94EC (1) |
| 25 | 2 | unknown | reset button (PRE-NMI) (1) |
| 26 | 2 | boot | __scExec: NOT(u32 sp+0x28 == u32 sp+0x24) @0x80000F24 (1) |
| 27 | 2 | boot | func_8009F058: NOT(u32 s0+0x8 == 0) @0x8009F408 (1) |
| 28 | 2 | boot | osCreateThread: selected through function pointer held by osCreateThread (1) |
| 29 | 1 | unknown | track_process_main: selected through function pointer held by track_process_main (1) |
| 30 | 1 | unknown | entity_render_mode: selected through function pointer held by entity_render_mode (1) |

Notes on the top rows:
- **1-2, 8 (106 functions) are library internals**: MusyX commands the game never issues (dispatcher
  0x80023E9C switches on the command byte at 0x80056228 & 0x7F; 48 functions behind 37 cases) and MusyX
  state the game never drives; libc `%f` formatting of NaN/inf. No session can or should reach them;
  treat as class e for porting.
- **3 No Expansion Pak (validated).** `playgame_state_change` 0x800CA3B4 calls the audio configure
  0x800C8B8C with (8, 8, 0) instead of (16, 16, 5) when s8 0x80156994 (Expansion Pak flag, docs/054/077)
  is 0; the different parameters make it shut audio down (0x800C8918) and re-run the MusyX init
  0x800A5D34 on its "already initialised" branch (byte 0x8011EAA4).
- **4 Controller Pak event callback.** State 2 (0x8039A2A0) registers 0x800DE20C at 0x80144008; the pak
  manager 0x800A377C calls it by `jalr` with events 0xA-0xD on its osPfsInitPak / osMotor paths
  (pak inserted, removed, error). No session changed a pak during play. 15 functions.
- **6 Hold START at power-on (validated)**: state 2 sees bit 0 of a controller's held word
  (0x80156978 + 4i) on its first pass and sets state 0x04000000, the CONTROLLER PAK manager screen
  0x803990D0 (10 functions).
- **5 RECORDS -> TOTALS** switch 0x803AD57C (13 page drawers): cycling the STATS row reaches cases 0, 1, 4
  (validated); cases 5, 7-12 need another selector (gate not established).
- **9 unlocks**, **10 ghost playback**, **12 circuit row flag**: real but unscripted progression paths.
- **16 Z trigger** in race: the inner guard is `pad & 0x2000`, but holding Z in a 1P race did not
  reach it (sec. 6): an outer guard (pad pointer / stack flag 0x1A0) is not met. Left as a hypothesis.
- **17 EXIT GAME**: hidden MAIN MENU item 9 (docs/055).

**Recommended sessions / designed cases** (in value order for the port; all are short):
1. `noexp`: boot with `DisableExtraMem = True` to the main menu and through one race (23 functions; also
   the 4 MB race-load path, not measured here). Add to the docs/079 set.
2. `bootstart`: hold START from power-on into the Controller Pak manager; walk its rows (10).
3. Pak hot-plug: needs a frontend command to insert/remove a pak mid-session (m64cov has no such step yet);
   it would drive the event callback (15) and the osPfs repair paths (class c libultra).
4. RECORDS: walk TRACK x STATS combinations on TOTALS (remaining 8 page drawers).
5. Car select: scroll cars (validated, 3) and open the car setup screens (feature car_setup, docs/079).
6. Ghost: a second GHOST RACE in one power-on (playback against the recorded ghost; 5).
7. Unlock: finish a race with an unlock pending (cheats ALL TRACKS, docs/054) to reach CONGRATULATIONS (6).
8. Battle on other arenas / weapons and OBSTACLE mode (object descriptor callbacks, mode-5 paths).
9. RESET button (PRE-NMI, 2): needs an m64cov `reset` step.
Designed cases (oracle, docs/059) are the better tool for the 106 library-internal functions and for the
"no guard description" switch cases whose selector is internal state.

## 5. Ports spent on dead code

109 functions of class a, b or e (not counting empty stubs) have a V1, V2, V3 or LANE port: 54 V3, 38 V2,
16 V1, 1 LANE; 14,708 bytes of ROM code. Largest:

| function | bytes | level | class |
|---|---|---|---|
| static 0x800268D0 `func_800268D0` | 3840 | V3 | e |
| static 0x8001BE14 `func_8001BE14` | 904 | V1 | e |
| static 0x80026640 `func_80026640` | 656 | V3 | e |
| static 0x80027B44 `func_80027B44` | 652 | V3 | e |
| static 0x80026360 `func_80026360` | 504 | V3 | e |
| game 0x800EE8B4 `world_effect_update` | 456 | V1 | a |
| game 0x800B23E0 `func_800B23E0` | 268 | V1 | a |
| static 0x800277D0 `func_800277D0` | 236 | V3 | e |
| static 0x80026558 `func_80026558` | 232 | V2 | e |
| game 0x800FE848 `game_timer_resume` | 220 | V2 | a |
| game 0x800FE924 `stat_lap_complete` | 220 | V2 | a |
| game 0x800E7C2C `func_800E7C2C` | 216 | V1 | a |
| static 0x80010714 `func_80010714` | 204 | V1 | e |
| static 0x80025EB0 `func_80025EB0` | 196 | V1 | e |
| static 0x8001F898 `func_8001F898` | 188 | V1 | e |
| static 0x800278C4 `func_800278C4` | 180 | V2 | e |
| game 0x800ECB68 `world_bounds_check` | 176 | V1 | a |
| game 0x800FE7A4 `game_timer_pause` | 164 | V3 | a |
| game 0x800E79F8 `func_800E79F8` | 160 | V2 | a |
| game 0x800D52D4 `object_activate` | 152 | V1 | a |
| game 0x800FE520 `game_timer_reset` | 144 | V3 | a |
| game 0x800C3614 `effect_system_init` | 140 | V3 | a |
| game 0x80091F34 `entity_hierarchy_update` | 136 | V3 | a |
| game 0x800F68A4 `func_800F68A4` | 132 | V3 | a |
| game 0x800A0F6C `MP_TargetSpeed` | 112 | V2 | a |

Recommendation: stop work on these. Keep the ports (they pass), but take them out of the coverage
denominators and do not schedule further levels for them; for future lanes, check `classify.tsv` before
porting a never-entered function. The MusyX ones (class e) and the GSM islands are the largest block.

## 6. Spot validation (class-c predictions)

`tools/coverage/deadcode/validate.py` runs a session from `tools/coverage/deadcode/sessions/` on the
docs/079 counting emulator (through `tools/harvest/slot.sh`, `timeout 900`), `#cfg` lines patch the
session's private mupen64plus.cfg, and it prints the entry count of each predicted function.
Raw output: `tools/coverage/deadcode/validation.txt`; runs in `dumps/deadcode/runs/`.

| session | condition driven | predicted functions | result |
|---|---|---|---|
| noexp | boot with `DisableExtraMem = True`, title, main menu | 0x800C8918 audio shutdown, 0x80020274, 0x800202C4 (MusyX re-init path of 0x800A5D34) | **PASS** 2 / 4 / 4 entries |
| bootstart | hold START from power-on | 0x803990D0 (state 0x04000000) | **PASS** 599 entries; the screen is CONTROLLER PAK / CONTROLLER 1 (NO RUSH 2049 NOTE) / 2-4 NOT CONNECTED |
| carscroll | car select, RIGHT x3, LEFT x2, RIGHT | 0x80390D2C (release previous car model) | **PASS** 12 entries |
| records + records2 | RECORDS -> A on TOTALS -> RIGHT on TRACK; DOWN, RIGHT x14 on STATS | page drawers of switch 0x803AD57C | **PARTIAL**: cases 0, 1, 4 entered (578 / 594 / 220); cases 8, 10, 12 not (STATS cycles through only a few values; the selector for the others is not the STATS row alone) |
| zrace | 1P race, hold A+Z 300 frames | steering_sensitivity 0x800AD128 (guard pad & 0x2000 @0x800AE228) | **FAIL**: 0 entries; outer guards of that block were not met |

So the guard extraction and the hand reading of the top conditions held for the three cases with a
clear trigger, the switch analysis was right about *which* switch but not about the selector, and one
button-guard prediction was wrong. Treat the `condition` column as a lead, not as proof.

## 7. What the dead code is

`tools/coverage/deadcode/label.py` gives every never-entered function a theme and a purpose label with
evidence (`labels.tsv`: strings referenced, named globals touched, callers/callees, body shape, opcode
4-gram similarity to an entered function, docs lines mentioning the address). `label_source = manual`
rows were checked by hand with `listing.py`; `rule` rows are heuristics - **every rule label is a guess**
(the inventory names it repeats are themselves mostly guesses). rushtherock was used for names only
(e.g. it confirms `InitMaxPath` / `MP_TargetSpeed` / `assign_default_paths` are maxpath.c names - and the
N64 bodies at those addresses are overlay loaders, so those names are wrong here, docs/067 sec. 8).

| theme | functions |
|---|---|
| library code (MusyX SDK 205 incl. the 3 GSM islands, libultra 35, libgcc 14, libm 5, inflate 3, libc 2, scheduler 1); 116 unreachable (e), 149 only on unexercised internal paths (c/d) | 265 |
| stubs (compiled-out bodies: 231 empty, 1 `return 0`, ovl2 entry stub) | 233 |
| rare path of a live feature | 138 |
| unknown | 70 |
| small unused helpers (thunks, 3-8 instruction leaves) | 41 |
| not dead (blind spot / split) | 20 |
| unused variants of live functions | 13 |
| unscripted modes/options (no Expansion Pak, OBSTACLE mode-5 paths) | 4 |
| debug/developer menus (EXIT GAME) | 3 |
| test or diagnostic code | 0 |
| cut features or modes with code | 0 found |

No test/diagnostic routine and no cut game mode with surviving code was found. No referenced string in
any never-entered function is a debug or test message. The developer content is what docs/055 found:
menu entries with no code behind them (DEBUG -> state 0x10000000 with no handler, WEB SITE and PATH EDITOR
empty jump-table cases), the EXIT GAME case below, and the build stamp (live, C-buttons at MIDWAY). The
231 empty functions are the most likely remains of developer code (print / profiling hooks), but with
the bodies gone there is nothing to re-enable.

### 7.1 Theme tables

#### debug/developer menus or overlays (3)

| function | class | label | source |
|---|---|---|---|
| game 0x800C878C `object_type7_create` | c | EXIT GAME action: sound-thread command (docs/055: commands 1 = stop music and 7 = stop voices; which of the two functions sends which is not checked) | manual |
| game 0x800C87F4 `object_type1_create` | c | EXIT GAME action: the other sound-thread command (see 0x800C878C) | manual |
| game 0x800EE7AC `func_800EE7AC` | c | EXIT GAME hook: empty function (jr ra) called last by the EXIT GAME case | manual |

#### unscripted modes/options (live, never played) (4)

| function | class | label | source |
|---|---|---|---|
| game 0x800A4B6C `wheel_params_set` | c* | expansion_pak path: audio voice parameters differ from the current ones (only the no-Expansion-Pak 8-voice con | rule |
| game 0x800A4C54 `init_wait_completion` | c* | expansion_pak path: audio voice parameters differ from the current ones (only the no-Expansion-Pak 8-voice con | rule |
| game 0x800D2A74 `difficulty_select` | c | obstacle path: switch on game mode 0x8014A110 (docs/042) case 5 [game mode 5 = OBSTACLE (verified, batch  | rule |
| game 0x800F4B8C `graphics_chunk_b` | c | obstacle path: switch on game mode 0x8014A110 (docs/042) case 5 [game mode 5 = OBSTACLE (verified, batch  | rule |

#### unused variants of live functions (13)

| function | class | label | source |
|---|---|---|---|
| game 0x800A0F6C `MP_TargetSpeed` | a | overlay entry/release helper: osRecvMesg, call 0x8038A400 (overlay entry) with a1=0x8038A400, osJamMesg, clear an 0x8012xxxx loaded flag; twin of 0x80 | manual |
| game 0x800A12CC `assign_default_paths` | a | overlay entry/release helper, twin of 0x800A0F6C for the other overlay flag (name assign_default_paths does not fit the body) | manual |
| game 0x800A133C `sync_maxpath_to_checkpoint` | a | overlay loader variant: identical code to InitMaxPath 0x800A1244 (live ovl1 loader, docs/067 sec. 8) with other fixed load/bss addresses (0x803C....) | manual |
| game 0x800CDCAC `menu_option_toggle` | c | variant of func_800CC8C8 0x800CC8C8 (opcode 4-gram Jaccard 1.00) | rule |
| game 0x800E79F8 `func_800E79F8` | a | variant of audio_output_setup 0x800BAF98 (opcode 4-gram Jaccard 0.72) | rule |
| game 0x800F7564 `func_800F7564` | c | variant of func_800F7644 0x800F7644 (opcode 4-gram Jaccard 0.65) | rule |
| game 0x800F7E70 `audio_update_c` | a | battle score reset, main-image copy (docs/068 lists it as battle score reset; the race uses another path) | manual |
| game 0x800FE848 `game_timer_resume` | a | variant of client_sync 0x80091E5C (opcode 4-gram Jaccard 0.86) | rule |
| game 0x800FE924 `stat_lap_complete` | a | variant of client_sync 0x80091E5C (opcode 4-gram Jaccard 0.86) | rule |
| game 0x800FEC60 `resource_type_select_simple` | c | variant of audio_distance_atten 0x800B5F4C (opcode 4-gram Jaccard 1.00) | rule |
| game 0x8010C588 `func_8010C588` | d | variant of func_8010C448 0x8010C448 (opcode 4-gram Jaccard 1.00) | rule |
| game 0x8010FCC0 `synced_model_render` | d | variant of audio_effect_process 0x800960D4 (opcode 4-gram Jaccard 1.00) | rule |
| ovl1 0x8038FF90 `func_8038FF90` | a | cheat_seq_select: the cheat menu inlines this code instead of calling it (docs/055) | manual |

#### stubs (compiled-out bodies) (233)

| label | class | functions |
|---|---|---|
| empty | a | 230 |
| returns a constant | a | 1 |
| battle-HUD overlay entry stub | c | 1 |
| empty | e | 1 |

#### small unused helpers (41)

| function | class | label | source |
|---|---|---|---|
| game 0x8008AA20 `controller_rumble_thunk` | a | thunk (one call); touches - | rule |
| game 0x8008AE10 `func_8008AE10` | a | tiny leaf (7 instr); touches - | rule |
| game 0x8008AE2C `func_8008AE2C` | a | tiny leaf (7 instr); touches - | rule |
| game 0x8008AE48 `func_8008AE48` | a | tiny leaf (7 instr); touches - | rule |
| game 0x8008D084 `func_8008D084` | a | tiny leaf (5 instr); touches - | rule |
| game 0x8008D098 `func_8008D098` | a | tiny leaf (6 instr); touches - | rule |
| game 0x8008D0B0 `func_8008D0B0` | a | tiny leaf (4 instr); touches - | rule |
| game 0x8008E098 `func_8008E098` | a | tiny leaf (8 instr); touches - | rule |
| game 0x8008FFB8 `func_8008FFB8` | a | tiny leaf (6 instr); touches IN_A_CUR+0x130,FREELIST | rule |
| game 0x80095CE8 `func_80095CE8` | a | tiny leaf (3 instr); touches CLOCK | rule |
| game 0x80098554 `resource_process_thunk` | a | thunk (one call); touches - | rule |
| game 0x800986B0 `pointer_offset8_call` | a | thunk (one call); touches - | rule |
| game 0x80098860 `func_80098860` | a | tiny leaf (3 instr); touches - | rule |
| game 0x8009C5BC `camera_update_c` | a | thunk (one call); touches - | rule |
| game 0x8009D444 `func_8009D444` | a | tiny leaf (5 instr); touches - | rule |
| game 0x800A14FC `func_800A14FC` | a | tiny leaf (4 instr); touches CB_FRAME+0x3C | rule |
| game 0x800A370C `func_800A370C` | a | tiny leaf (4 instr); touches - | rule |
| game 0x800A44D0 `func_800A44D0` | a | tiny leaf (3 instr); touches G_TICKS+0x14 | rule |
| game 0x800A44DC `func_800A44DC` | a | tiny leaf (3 instr); touches CB_FRAME+0x38 | rule |
| game 0x800A44E8 `func_800A44E8` | a | tiny leaf (8 instr); touches - | rule |
| game 0x800A48BC `func_800A48BC` | a | tiny leaf (3 instr); touches A_GFX2IDX+0x10 | rule |
| game 0x800A4B48 `resource_update_global` | a | thunk (one call); touches - | rule |
| game 0x800A4CA8 `func_800A4CA8` | a | tiny leaf (4 instr); touches gRenderDataPtr+0x88 | rule |
| game 0x800A54FC `func_800A54FC` | a | tiny leaf (7 instr); touches gRenderDataPtr,IN_A_FSTICK+0x98 | rule |
| game 0x800A5560 `func_800A5560` | a | tiny leaf (7 instr); touches G_VISITED+0x40 | rule |
| game 0x800A6078 `func_800A6078` | a | tiny leaf (7 instr); touches STRTAB+0x2C | rule |
| game 0x800A78B0 `func_800A78B0` | a | tiny leaf (3 instr); touches - | rule |
| game 0x800A79DC `func_800A79DC` | a | tiny leaf (6 instr); touches - | rule |
| game 0x800A7DF0 `object_process_thunk` | a | thunk (one call); touches - | rule |
| game 0x800AB528 `func_800AB528` | a | tiny leaf (5 instr); touches TRK_G_POLYS+0x20,TRK_SCENE_BOXES | rule |
| game 0x800AC820 `resource_slot_get` | a | thunk (one call); touches - | rule |
| game 0x800B3D0C `func_800B3D0C` | a | tiny leaf (3 instr); touches IN_A_STICKB+0x10 | rule |
| game 0x800B8810 `func_800B8810` | a | tiny leaf (4 instr); touches G_LAST_HIT+0xC8 | rule |
| game 0x800BDEB0 `func_800BDEB0` | a | tiny leaf (3 instr); touches IN_A_OR_ENABLE+0xC | rule |
| game 0x800BEA58 `func_800BEA58` | a | tiny leaf (5 instr); touches - | rule |
| game 0x800BFD68 `select_screen_update` | a | thunk (one call); touches - | rule |
| game 0x800C8774 `func_800C8774` | a | tiny leaf (4 instr); touches - | rule |
| game 0x800D0A1C `func_800D0A1C` | a | tiny leaf (6 instr); touches - | rule |
| game 0x800EE88C `collision_check_thunk` | a | thunk (one call); touches - | rule |
| game 0x800FAF50 `func_800FAF50` | a | tiny leaf (7 instr); touches G_LAPS,G_OVER_B | rule |
| game 0x800FE790 `func_800FE790` | a | tiny leaf (3 instr); touches - | rule |

#### library code the game never calls (265)

| label | class | functions |
|---|---|---|
| MusyX SDK routine | e | 92 |
| MusyX SDK routine | c | 70 |
| MusyX SDK routine | c* | 43 |
| libultra library | c | 17 |
| libgcc library | e | 13 |
| libultra library | e | 10 |
| libultra library | c* | 5 |
| libm library | c | 3 |
| libm library | c* | 2 |
| inflate library | c* | 2 |
| libultra library | d* | 2 |
| boot_sched library | c | 1 |
| libc library | c | 1 |
| inflate library | c | 1 |
| libc library | e | 1 |
| libultra library | d | 1 |

#### rare path of a live feature (138)

| label | class | functions |
|---|---|---|
| unknown | c | 15 |
| hand-labelled | c | 15 |
| pak_errors | d* | 13 |
| physics_ai | c | 10 |
| pak_save | c* | 9 |
| frontend_menus | c | 8 |
| track_world | c | 7 |
| battle | d | 6 |
| race_1p | c | 5 |
| unlocks | c | 5 |
| battle | c | 4 |
| unknown | d | 3 |
| car_setup | c | 3 |
| ai_difficulty | c | 3 |
| ghost_race | c* | 3 |
| circuit | c* | 3 |

#### not dead (counter blind spot / split) (20)

| function | class | label | source |
|---|---|---|---|
| game 0x8008A77C `audio_queue_process` | f | runs: counter blind spot (runs at boot) | rule |
| game 0x8008AA40 `dma_wait_complete` | f | runs: counter blind spot (runs at boot) | rule |
| game 0x8008AC74 `task_complete_signal` | f | runs: counter blind spot (runs at boot) | rule |
| game 0x800992AC `entity_ai_pathfind` | f | runs: counter blind spot (runs at boot) | rule |
| game 0x800AC75C `brake_force_apply` | f | runs: counter blind spot (runs at boot) | rule |
| game 0x800E7808 `render_thread_entry` | f | runs: counter blind spot (runs at boot) | rule |
| game 0x80104A58 `highscore_entry_anim` | f | runs: inventory split: not a separate entry | rule |
| static 0x80000400 `entrypoint` | f | runs: counter blind spot (runs at boot) | rule |
| static 0x8000063C `__scMain` | f | runs: counter blind spot (runs at boot) | rule |
| static 0x800020F0 `main` | f | runs: counter blind spot (runs at boot) | rule |
| static 0x800021A4 `idle_thread_entry` | f | runs: counter blind spot (runs at boot) | rule |
| static 0x80002238 `game_init` | f | runs: counter blind spot (runs at boot) | rule |
| static 0x800024FC `audio_thread_entry` | f | runs: counter blind spot (runs at boot) | rule |
| static 0x80006BB0 `vi_manager_main` | f | runs: counter blind spot (runs at boot) | rule |
| static 0x8000C980 `__osException` | f | runs: counter blind spot (runs at boot) | rule |
| static 0x8000C990 `__osExceptionPreamble` | f | runs: counter blind spot (runs at boot) | rule |
| static 0x8000D2A0 `bzero_alt` | f | runs: inventory split: not a separate entry | rule |
| static 0x8000DDA0 `osPiSetDeviceTiming` | f | runs: counter blind spot (runs at boot) | rule |
| static 0x8000DF80 `osSpTaskLoad_full` | f | runs: counter blind spot (runs at boot) | rule |
| static 0x80010A40 `func_80010A40` | f | runs: counter blind spot (runs at boot) | rule |

#### unknown (70)

| function | class | label | source |
|---|---|---|---|
| game 0x8008A6D0 `sync_release_video` | a | unknown (audio, 44 bytes; callees osJamMesg) | rule |
| game 0x8008AE64 `func_8008AE64` | a | unknown (unknown, 40 bytes; callees -) | rule |
| game 0x8008B2B4 `func_8008B2B4` | a | unknown (unknown, 48 bytes; callees -) | rule |
| game 0x8008B3F4 `func_8008B3F4` | a | unknown (unknown, 48 bytes; callees -) | rule |
| game 0x80091F34 `entity_hierarchy_update` | a | unknown (race, 136 bytes; callees entity_transform_calc,osJamMesg,osRecvMesg) | rule |
| game 0x80092BF4 `func_80092BF4` | a | unknown (unknown, 100 bytes; callees -) | rule |
| game 0x80094E88 `Input_InitPadHandlers` | a | unknown (input, 64 bytes; callees -) | rule |
| game 0x80095154 `sound_volume_helper` | a | unknown (audio, 68 bytes; callees Input_ApplyPadConfig) | rule |
| game 0x80095198 `func_80095198` | a | unknown (audio, 72 bytes; callees -) | rule |
| game 0x800985F4 `param_reshuffle_wrapper` | a | unknown (game_loop, 44 bytes; callees camera_update_a) | rule |
| game 0x800986DC `func_800986DC` | a | unknown (unknown, 52 bytes; callees -) | rule |
| game 0x800A13C4 `func_800A13C4` | a | unknown (unknown, 36 bytes; callees -) | rule |
| game 0x800A1A60 `func_800A1A60` | b | unknown (modes, 340 bytes; callees func_800A1910,osCreateMesgQueue,osJamMesg) | rule |
| game 0x800A2CE4 `set_catchup` | a | unknown (render, 40 bytes; callees drone_set_catchup) | rule |
| game 0x800A3598 `func_800A3598` | a | unknown (unknown, 36 bytes; callees -) | rule |
| game 0x800A46CC `func_800A46CC` | a | unknown (unknown, 112 bytes; callees -) | rule |
| game 0x800A5518 `func_800A5518` | a | unknown (unknown, 36 bytes; callees -) | rule |
| game 0x800A553C `func_800A553C` | a | unknown (unknown, 36 bytes; callees -) | rule |
| game 0x800A73FC `func_800A73FC` | a | unknown (unknown, 44 bytes; callees -) | rule |
| game 0x800A7830 `func_800A7830` | a | unknown (unknown, 44 bytes; callees -) | rule |
| game 0x800A785C `func_800A785C` | a | unknown (unknown, 40 bytes; callees -) | rule |
| game 0x800A7884 `func_800A7884` | a | unknown (unknown, 44 bytes; callees -) | rule |
| game 0x800AC668 `wheel_torque_apply` | a | unknown (physics, 140 bytes; callees differential_output,entity_name_copy,func_800A473C) | rule |
| game 0x800AC6F4 `fp_call_wrapper` | a | unknown (game_loop, 104 bytes; callees func_80096CA8) | rule |
| game 0x800B0618 `func_800B0618` | a | unknown (audio, 84 bytes; callees entity_transform_apply,func_800B0580) | rule |
| game 0x800B23E0 `func_800B23E0` | a | unknown (audio, 268 bytes; callees -) | rule |
| game 0x800B3F28 `object_type_byte3_get` | a | unknown (objects, 40 bytes; callees sound_update_channel) | rule |
| game 0x800B70EC `func_800B70EC` | a | unknown (unknown, 60 bytes; callees -) | rule |
| game 0x800B7128 `object_bytes23_sum` | a | unknown (objects, 72 bytes; callees sound_update_channel) | rule |
| game 0x800B930C `func_800B930C` | a | unknown (physics, 44 bytes; callees -) | rule |
| game 0x800BAF64 `mode_flags_clear` | a | unknown (game_loop, 44 bytes; callees audio_dsp_process) | rule |
| game 0x800BC1E8 `player_flag_clear_process` | a | unknown (battle, 52 bytes; callees func_800BB9B0) | rule |
| game 0x800BE4B4 `camera_cinematic_mode` | a | unknown (camera, 60 bytes; callees dispatch_handler,state_utility) | rule |
| game 0x800BEA6C `func_800BEA6C` | a | unknown (unknown, 52 bytes; callees -) | rule |
| game 0x800C3614 `effect_system_init` | a | unknown (effects, 140 bytes; callees memset) | rule |
| game 0x800C93AC `speed_mode1_wrapper` | a | unknown (game_loop, 88 bytes; callees speed_set) | rule |
| game 0x800CB718 `func_800CB718` | a | unknown (unknown, 48 bytes; callees -) | rule |
| game 0x800CB9A0 `menu_render_list` | a | unknown (frontend, 48 bytes; callees AdjustSpeed) | rule |
| game 0x800CC848 `func_800CC848` | a | unknown (frontend, 128 bytes; callees func_800A1A60) | rule |
| game 0x800D0380 `func_800D0380` | a | unknown (unknown, 44 bytes; callees -) | rule |
| game 0x800D03AC `func_800D03AC` | a | unknown (unknown, 48 bytes; callees -) | rule |
| game 0x800D50E4 `func_800D50E4` | a | unknown (race, 40 bytes; callees -) | rule |
| game 0x800D52D4 `object_activate` | a | unknown (objects, 152 bytes; callees func_80091FBC,func_8009211C,func_800D52CC) | rule |
| game 0x800D54E0 `player_conditional_check` | a | unknown (unknown, 68 bytes; callees player_conditional_call,results_screen_update,scheduler_recv) | rule |
| game 0x800D588C `player_state_clear` | a | unknown (game_loop, 56 bytes; callees sound_stop) | rule |
| game 0x800D6290 `physics_init_mode0` | a | unknown (physics, 92 bytes; callees func_800D6160) | rule |
| game 0x800D62EC `physics_init_mode1` | a | unknown (physics, 92 bytes; callees func_800D6160) | rule |
| game 0x800D6348 `func_800D6348` | a | unknown (unknown, 104 bytes; callees func_80091B00,osJamMesg,osRecvMesg) | rule |
| game 0x800D63B8 `object_action_clear` | a | unknown (objects, 52 bytes; callees func_8009211C) | rule |
| game 0x800DB758 `continue_prompt` | a | unknown (game_loop, 92 bytes; callees speed_set) | rule |
| game 0x800DB7B4 `object_type7_create_alt` | a | unknown (objects, 104 bytes; callees func_80091B00,osJamMesg,osRecvMesg) | rule |
| game 0x800E2A3C `replay_update_dual` | a | unknown (modes, 40 bytes; callees func_800E1C30,func_800E23A4) | rule |
| game 0x800E2CC0 `func_800E2CC0` | a | unknown (physics, 88 bytes; callees -) | rule |
| game 0x800E7914 `object_counter_decrement` | a | unknown (objects, 108 bytes; callees func_80095EF4,func_80095F8C,osJamMesg) | rule |
| game 0x800E7980 `object_counter_increment` | a | unknown (objects, 112 bytes; callees func_80095EF4,func_80095F8C,osJamMesg) | rule |
| game 0x800E7A98 `func_800E7A98` | a | unknown (unknown, 172 bytes; callees audio_reverb_update,osJamMesg,osRecvMesg) | rule |
| game 0x800E7C2C `func_800E7C2C` | a | unknown (audio, 216 bytes; callees audio_helper,func_800E7B44,osJamMesg) | rule |
| game 0x800ECB68 `world_bounds_check` | a | unknown (game_loop, 176 bytes; callees -) | rule |
| game 0x800EE7BC `sync_init_conditional` | a | unknown (game_loop, 100 bytes; callees osCreateMesgQueue,osJamMesg) | rule |
| game 0x800EE8B4 `world_effect_update` | a | unreferenced update routine reading osTvType (0x80000300) and calling get_tv_offset: TV-standard (NTSC/PAL/MPAL) dependent screen/effect setup - guess | manual |
| ... | | 10 more in labels.tsv | |

### 7.2 Top 10 most interesting

Ordered by what they would add to the port. "INTERESTING" rows in `labels.tsv` carry the same notes.

| # | what | functions | gate | what it does / would do | confidence |
|---|---|---|---|---|---|
| 1 | **Controller Pak manager** | 0x803990D0 + 9 (state 0x04000000) | button combo: hold START (A/START bit) on any controller at power-on; state 2 0x8039A2A0 checks it once | CONTROLLER PAK screen listing the four controllers' pak state (NO RUSH 2049 NOTE / NOT CONNECTED); standard N64 note manager | validated (screenshot) |
| 2 | **Low-memory (no Expansion Pak) mode** | 0x800C8918, 0x800A4C54, 0x800A4B6C + 20 MusyX re-init | Expansion Pak flag s8 0x80156994 == 0 (hardware) | audio reconfigured to 8 voices (instead of 16) via shutdown + MusyX re-init; docs/054: TRACK 6 unlock also needs the pak | validated (entries) |
| 3 | **EXIT GAME** (hidden MAIN MENU item 9) | 0x800C87F4, 0x800C878C, 0x800EE7AC | build-constant enable table 0x803B65E4 byte 9 = 0 (docs/055); forcing it on needs a RAM patch | stops music and all voices, calls an empty hook, rebuilds the menu: an arcade/PC "exit" with nothing to exit to on N64. A native port could wire the empty hook to "quit to desktop" | high (docs/055 + listing) |
| 4 | **Pak hot-plug handling** | 0x800DE20C + 14 | pak inserted / removed / error while the pak manager thread polls (events 0xA-0xD via the callback at 0x80144008) | the game's reaction to pak changes during play (messages, re-scan) - exact screens not established | medium (listing) |
| 5 | **Extra RECORDS/TOTALS pages** | 0x803AC54C, 0x803ABEC8, 0x803AB848, 0x803AB5FC, 0x803AAF0C (cases 8-12) + 0x803ACA94, 0x803AC7F4 | selector of switch 0x803AD57C (index at 0x803BA880+8) for values the STATS row did not offer | statistics pages no session displayed; content unknown | low (guess) |
| 6 | **Game mode 5 paths** | 0x800D2A74, 0x800F4B8C | game mode 0x8014A110 == 5 = **OBSTACLE (verified, batch 12)**: `tools/playable/run` with each SELECT MODE item, 0x8014A110 read in the race (RDRAM at the first race-state 0x400000 field, `--dump-first 400000`, and at the end of the run): SINGLE RACE 0, PRACTICE 1, GHOST RACE 2, CIRCUIT 3 (read at the circuit screen 0x4000 the item leads to), STUNT 4, OBSTACLE 5, BATTLE 6 — the mode value is the SELECT MODE item index. The coverage sessions (emulator counter) still have no OBSTACLE race, so the two functions stay "never entered" | per-mode lighting / display setup | mapping verified; the paths' purpose not |
| 7 | **Object / weapon types never spawned** | 0x8010C7F4 (contact mine, docs/047), 0x8010C974, 0x8010DBB8, 0x8010DF90, ... | object descriptor table 0x80117530 (stride 0x30) entries for types no session spawned | battle weapons / track objects of arenas and tracks not scripted | medium |
| 8 | **Unused overlay loader / entry helpers** | 0x800A133C, 0x800A0F6C, 0x800A12CC | no reference | 0x800A133C is byte-for-byte the live ovl1 loader 0x800A1244 with other fixed load and bss addresses (0x803C....); 0x800A0F6C / 0x800A12CC call the overlay entry 0x8038A400 under two loaded flags. Leftovers of an earlier overlay layout - guess | medium (listing) |
| 9 | **Main-image battle score reset** | 0x800F7E70 | no reference | docs/068 battle score reset in the main image; the shipped flow does not call it | medium |
| 10 | **231 empty functions** | sec. 3.3 | none (no callers) | remains of compiled-out developer hooks; nothing to re-enable | high that they are empty; purpose a guess |

Not in the list because no code exists (docs/055): DEBUG (state 0x10000000 has no handler), PATH EDITOR
and WEB SITE (empty jump-table cases). The build stamp (hold the four C buttons on the MIDWAY screen) is
live code (0x803A6A28 is entered every boot) and already documented in docs/055.

## 8. Commands

```
python3 tools/coverage/deadcode/graph.py        # static graph -> dumps/deadcode/graph.json (ROM needed)
python3 tools/coverage/deadcode/classify.py     # -> classify.tsv, conditions_ranked.json (+ dumps/deadcode/conditions.json)
python3 tools/coverage/deadcode/label.py        # -> labels.tsv
python3 tools/coverage/deadcode/listing.py game:0x800CA3B4 0x800CA7A0 0x800CA820   # listing helper
python3 tools/coverage/deadcode/validate.py [noexp bootstart carscroll records records2 zrace]
                                                # needs the docs/079 emulator (/tmp/m64-cov10); slot.sh + timeout
```

Limits: guards are control dependence inside the caller only (the caller's own entry condition is not
followed); loops and the inventory's names can make a guard text misleading; data-table holders are the
nearest code-referenced label, which can be the wrong table for packed data (`far` marks the weak cases);
indirect calls through pointers built at run time are not visible (none found for class a: see sec. 1).
