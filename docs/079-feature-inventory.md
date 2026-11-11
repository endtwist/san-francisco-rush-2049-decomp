# 079 — Whole-game coverage: feature inventory and reach map

Lane cov10. Owned paths: `docs/079-*`, `tools/coverage/`, `dumps/cov10/` (local only, gitignored).
This lane writes no game code. It answers two questions nobody owned before:
what does the player see (the **feature inventory**), and which ROM functions does the real game
run for each of those features, compared with what our tests have checked (the **reach map**).
Read with docs/070 (evidence count), docs/059 (oracle gate) and docs/056 sec. 3.1 (V-levels).

## 1. Result in one paragraph

16 scripted emulator sessions (123,483 game frames, about 69 minutes of play at 30 frames/s; batch 11 added race3p, stunt4p and made race4p a real 4P track race) drive
the real ROM from power-on through 37 of the 46 inventoried features (several only partly):
1P/2P races, 3P/4P track races (menu enable poke) and 4P stunt, practice, ghost, circuit, stunt, 2P battle, pause (walk, RESTART, QUIT), results
with name entry and best laps, RACE AGAIN, attract/demo, the OPTIONS/AUDIO/VIDEO/RECORDS screens,
CHEATS (main-menu code plus five cheat codes), Controller Pak player creation (a note is written to
the pak image), no-pak and Rumble Pak boots. A counter built into a private emulator core logs every
function entry. An independent audit confirmed it exactly against an instruction-execution counter
on race1p (0 false positives).
**The real game entered 1,342 of the 2,130 inventory functions. 333 of them (25 %) are V3**, taking
the docs/070 report and the hand-port lanes' own levels together (sec. 3.3). 193 are V2, 380 V1 only,
130 VACUOUS, 8 UNTESTED and 3 KFAIL. 95 are hand ports whose lane states no level, and 3 are race-load
ports checked end to end only. 70 have no port and no evidence anywhere (UNPORTED). 127 are platform
code (shims 36, libgcc 3, libultra 88). That leaves 1,009 entered functions below V3. 116 V3
functions were never entered.
**Refresh 2026-11-11 (batch 11, tooling lane; evidence from `/tmp/tool-g1`, docs/070 batch-11 section; sessions
race3p / stunt4p added, race4p a real 4P track race, sec. 3.1.1):** entered 1,343; V3 434, V2 241, V1 307,
VACUOUS 57, UNTESTED 7, KFAIL 2, LANE 96, E2E 4, SHIM 36, NATIVE 3, PLATFORM 88, UNPORTED 68: **909 entered
functions below V3** (sec. 4 tables and the top-30 ranking are regenerated; the paragraph above and the hand-grouped
sec. 7 list are the batch-10 text).
**Refresh 2026-11-11 (batch 11, integration; evidence from `/tmp/int11-g1`):** new class **EMPTY** (verified
`jr ra; nop`, docs/056 sec. 9; counted as done with V3, never a gap) and the fe10 / fedraw group files
(`gamecore/frontend/fe10_*.c`) now read by `lane_evidence.py` (their registered ports were UNPORTED here; 0x800C0AC0 /
0x800C04CC / 0x800C00E0 now map to the one registered port fe10_attract.c). Entered 1,343: V3 434, EMPTY 3, V2 241,
V1 307, VACUOUS 54, UNTESTED 7, KFAIL 2, LANE 134, E2E 4, SHIM 36, NATIVE 3, PLATFORM 88, UNPORTED 30: **906 entered
functions below V3 / EMPTY**. Whole inventory: 550 V3 + 152 EMPTY = 702 done of 2,130. **Not player-reachable:**
race3p / race4p are flagged in `features.json` (`not_player_reachable`, sec. 3.1.1); 1 entered function
(0x800C54F0, V3) is entered only by them, so 1,342 entered functions are player-reachable and all 906 gaps are; a gap's
hottest phase is now taken from a player-reachable session when it has one (277 gaps had been attributed to race4p).
**Refresh 2026-11-11 (batch 11 audit fixes; evidence from the independent gate build `/tmp/verify11/gc`):**
`lane_evidence.py` now reads the per-row level tokens of docs/082 item 1 (sec. 1.2 and the shipped fe10_attract.c
per-function table sec. 1.3.1) and of the docs/076 sec. 11.1 fedraw table (new `level` column), and `reachmap.py`
drops a `report.py` row whose port is not the `registry_prod.c` entry of its address (tools/port/merge.py manifest)
when a hand port of the address is registered: the shipped implementation wins (0x800DFBA0 was V1 and 0x800DFB08 V3
from the non-shipped wave2/ui `unvalidated/` twins, docs/082 sec. 1.7). 28 functions change class: the raceframe six
(0x8008C884, 0x800C0AC0 / 0x800C04CC / 0x800C00E0, 0x800DFBA0, 0x800DFB08) and the 22 non-attract fedraw ports
LANE -> V3 (0x800DFBA0 V1 -> V3, 0x800DFB08 keeps V3 with the shipped source). Entered 1,343: V3 459, EMPTY 3, V2 241,
V1 306, VACUOUS 54, UNTESTED 7, KFAIL 2, LANE 110, E2E 4, SHIM 36, NATIVE 3, PLATFORM 88, UNPORTED 30: **881 entered
functions below V3 / EMPTY**. Whole inventory: 578 V3 + 152 EMPTY = 730 done of 2,130 (VACUOUS 111, LANE 136).
The fedraw V3s rest on per-file mutation (docs/076 sec. 11.1); the tables of sec. 4 / 7 below were not re-copied
(current lists: `tools/coverage/data/gaps.tsv`, `reachmap.md`).
The ranked worklist is in sec. 7. Its top three items:
- the ovl1 front end: 55 entered functions with no port, led by car select 0x8039D494 / 0x80390DCC;
- wall and track collision around the (V3) face-contact port: `track_collision_edge` 0x8009DD18,
  15.6 M calls, is VACUOUS, and 0x8009D45C / 0x800C3AD0 are V1;
- `entity_render_setup` 0x8008C884 (no port, every race frame).

**Correction (audit, this revision).** The first version of this doc read only report.py, the stale
inventory column, the shim table and one docs/072 row. That missed the lane hand ports, so 84 entered
functions had the wrong class. The worst cases:
- 0x800C5644 is the docs/067 wall face contact at V3. It is not an unported `camera_play_script`.
- The physai pipeline functions are V3, not V1.
- game_loop and pad read are boot-lane hand ports, not UNTESTED.
- The ovl2 HUD is V2/V1 battle-lane code, not unported.

## 2. Feature inventory

Source of truth: `tools/coverage/features.json` (46 records, hand-authored). Each record has an id, a
name, a category and an impact value (5 = every game, 4 = a main mode or an always-on system, 3 =
secondary mode or screen, 2 = rare path, 1 = developer only). It also has the entry path from
power-on, its sources (docs and ROM string groups from `Rush2049-Mac/Resources/data/res/000_strings_english.bin`),
the ROM functions the docs name for the feature, the session phases that implement it, and a status.
The table below is generated by `reachmap.py report`. For each anchor it gives the evidence class
(sec. 3.3) and whether a session entered it (`+`/`-`).
Anchors marked `-` that are thread entry points (0x800020F0, 0x800AC75C, 0x800E7808, 0x8008AA40)
are started by osCreateThread, so the counter cannot see them (sec. 3.2).

Sources for the list: the menus actually walked (shots in `dumps/cov10/runs/*/shots/`), the
English string table (mode names SINGLE RACE..BATTLE, pause items, results menus, pak messages,
cheat labels, AUDIO/VIDEO items, credits roles), the game-state machine of docs/042, the mode and
lock tables of docs/047 and docs/054, and the docs of each lane (043, 046-049, 053, 063-068, 072).

| feature | impact | entry from boot | anchors | sessions/phases | status |
|---|---|---|---|---|---|
| boot: Power-on boot, threads, scheduler, resource loader | 5 | power on | 0x800020F0 LANE-, 0x800FD464 LANE+, 0x800CA3B4 V1+, 0x800FD238 V2+, 0x800AC75C LANE-, 0x80097798 LANE+, 0x80097164 V3+, 0x800E7808 LANE- | */boot, */nopak_boot | reached |
| title: Title screen, PRESS START, legal/licence text | 5 | boot -> state 0x8 | 0x800FD024 V1+, 0x8038F454 LANE+ | attract/title | reached |
| attract_demo: Attract mode / demo races (no input at title) | 3 | title, no input ~20 s | - | attract/attract | reached |
| frontend_menus: Front end: MAIN MENU, PLAYER n, SELECT MODE, SELECT TRACK, car select | 5 | title START -> 0x10 -> 0x20 -> 0x40 -> 0x80 -> 0x100 | 0x80390418 LANE+, 0x8039842C LANE+, 0x80399D10 LANE+, 0x8038E5DC LANE+, 0x803A1EAC LANE+, 0x800A04C4 V1+, 0x803ADDA8 LANE+, 0x803A6B50 LANE+ | */frontend, */frontend2, */mode, */menu_after, */after | reached |
| race_load: Race loading (track/car resources, 0x80000 -> 0x200000) | 5 | car select A | 0x800FBF88 V3+ | */load, */restart_load | reached |
| race_1p: Single race, 1 player (6 tracks, 3 laps, drones, finish) | 5 | SELECT MODE SINGLE RACE -> track -> car | 0x800FBF88 V3+, 0x800D24C8 V3+, 0x800D1CE0 V3+, 0x800D2054 V3+, 0x800D2458 V3+, 0x800ECC18 V3+, 0x800D0424 V3+, 0x800E2AC4 V3+, 0x800E4B58 V3+ | race1p/race, race1p/finish | reached (TRACK 1 only; tracks 2-6 not yet scripted) |
| physics_ai: Car physics, collisions, drones (AI), respawn | 5 | any race | 0x800D0424 V3+, 0x800CF06C V3+, 0x800E23A4 V3+, 0x800E1C30 V3+, 0x800E1AA0 V3+, 0x800E15A0 V3+, 0x800E1540 V3+, 0x800E114C V3+, 0x800C6404 V3+, 0x800C6AA0 V3+, 0x800BCEE4 V3+, 0x800C5644 V3+, 0x800E2F00 V3+, 0x800E31D4 V3+, 0x800CED3C V3+, 0x800E4B58 V3+, 0x800E398C V3+, 0x800E451C V3+, 0x800E4300 V3+ | race1p/race, race4p/race | reached |
| track_world: Track render, streaming/culling, animated objects, water, collision | 5 | any race | 0x800A377C V1+, 0x8009C8F0 V1+, 0x80096734 V1+, 0x8009DC50 V2+, 0x8009DD18 V3+, 0x800C5644 V3+ | race1p/race | reached (TRACK 1) |
| hud_race: Race HUD: speed, place, lap, clock, minimap, splits, WRONG WAY | 5 | any race | - | race1p/race | reached |
| camera: Per-player cameras (VIEW button cycles views) | 4 | race, C-buttons / VIEW | - | race1p/race, race4p/race | partial (default view only; VIEW button not pressed in any session) |
| pause: Pause menu (CONTINUE OPTIONS CONTROLS AUDIO VIDEO RUMBLE PAK RESTART QUIT) | 4 | race START | - | */pause | reached (walk + resume; sub-screens not opened) |
| restart_quit: RESTART and QUIT from pause; RACE AGAIN from results | 4 | pause -> RESTART / QUIT | - | */pause_restart, */pause_quit, */race_again | reached |
| results_hiscore: Results, best-laps table, GAME OVER menu, high-score name entry | 4 | finish a race | 0x80101D84 V3+, 0x800D1CE0 V3+ | race1p/finish, race1p/name_entry, race1p/results, race2p/results | reached |
| multiplayer_2p: 2-player split screen (controller 2) | 4 | MAIN MENU PLAYERS 2 | - | race2p/race, race2p/finish, race2p/results | reached |
| multiplayer_4p: 3-4 player split screen (controllers 3-4) | 4 | MAIN MENU PLAYERS 3 / 4 (SELECT MODE offers STUNT and BATTLE only: table 0x803B4679; track races via the precondition poke _mp_race_enable.inc) | - | race4p/race, race3p/race, race3p/pause, stunt4p/race, stunt4p/pause | reached (4P TRACK 1, 3P TRACK 3 with the SELECT MODE enable poke; 4P STUNT 1 by input; the cov10 core stalls at the 4P track-race pause, so race4p has no pause phase) |
| controller_absent: Controller removed / not attached messages | 2 | players > attached controllers, or unplug | - | - | not-reached (needs a session with fewer pads than players) |
| practice: Practice mode | 3 | SELECT MODE PRACTICE | - | practice/race, practice/race_again | reached |
| ghost_race: Ghost race: record, play back, SAVE GHOST to Controller Pak | 3 | SELECT MODE GHOST RACE | 0x800E5D64 V3+ | ghost/race, ghost/finish, ghost/results | partial (record run + results; SAVE GHOST to pak and playback against a ghost not scripted) |
| circuit: Circuit mode (BEGINNER..EXTREME), circuit codes, circuit results | 3 | SELECT MODE CIRCUIT -> circuit select 0x4000 | 0x8039C140 UNPORTED+, 0x8039B120 LANE+ | circuit/race, circuit/finish, circuit/results | partial (BEGINNER race 1 to the finish + circuit results; later races, codes not reached) |
| stunt: Stunt mode: tricks, wings, bonus multipliers, stunt scoring | 4 | SELECT MODE STUNT | 0x800C1B60 V1+, 0x800C2004 V2+, 0x800C220C V2+, 0x800C2430 V2+, 0x800C26C4 V2+, 0x800C2BE0 V3+ | stunt/stunt, stunt/results | reached |
| obstacle: Obstacle course (OBSTACLE 1) | 3 | SELECT MODE OBSTACLE (locked until unlocked) | - | - | not-reached (OBSTACLE locked in the 1P/2P mode rows; the cheats session turns ALL TRACKS on, which acts at the next unl_recompute in the results flow (docs/054): next step = finish a race with the cheat on, then SELECT MODE) |
| battle: Battle mode (2-4P): weapons, coins, health, battle scoring | 4 | PLAYERS 2 -> SELECT MODE BATTLE -> BATTLE 1 | 0x800FA9B4 V3+, 0x8038FCE0 V1+, 0x80390F60 V2+, 0x8038AA8C V3+, 0x80392894 V2+, 0x80392FE4 V2+ | battle2p/battle, battle2p/battle_end | reached (BATTLE 1, 2P) |
| battle_scoring_variants: Battle scoring variants (POINTS / MINUTES / NEG POINTS / DEATHS options) | 3 | battle options before the match | - | - | not-reached (defaults only) |
| race_options: Race settings: laps, drones, difficulty, handicap, deaths, fog, wind, gravity | 3 | track select / OPTIONS | - | options/options | partial (main-menu OPTIONS = HUD/display items: PLAYER ARROWS, TRACK MAP, RADAR, TIME..; LAPS/BACKWARD live on SELECT TRACK and were left at defaults) |
| backward_mirror: Backward and mirror tracks | 3 | race settings BACKWARD / MIRROR | - | - | not-reached |
| ai_difficulty: AI difficulty (NORMAL / ADVANCED / EXTREME), catch-up | 3 | race settings DIFFICULTY | - | race1p/race | partial (default difficulty) |
| car_setup: Car setup: paint (COLOR 1-3, TEAM, SHEEN), tires, rims, horn, transmission, engine, frame, wings | 3 | car select -> setup | - | - | not-reached (default car taken with A) |
| options_menus: OPTIONS / CONTROLS / AUDIO / VIDEO screens (main menu and pause) | 3 | MAIN MENU OPTIONS / AUDIO / VIDEO | 0x800CE358 V1+, 0x800CF290 V3+ | options/options, options/audio, options/video | reached (main menu; pause sub-screens not opened) |
| records_stats: RECORDS / STATISTICS screens | 2 | MAIN MENU RECORDS | 0x803AC54C UNPORTED- | options/records | reached (two pages) |
| pal_50hz: PAL FREQUENCY 50/60 Hz option (TESTING 60HZ FREQUENCY...) | 2 | VIDEO -> PAL FREQUENCY | 0x80001DFC LANE+, 0x800E5D64 V3+ | options/video | partial (VIDEO screen walked with A/right; the 50 Hz switch itself is not confirmed) |
| pak_save: Controller Pak: create player note, save/load records, settings, ghosts | 4 | PLAYER n -> CREATE PLAYER / SELECT PLAYER | 0x800A2D4C UNTESTED+, 0x800A377C V1+, 0x800A1A60 VACUOUS-, 0x800A1F18 VACUOUS+, 0x800A2990 UNPORTED-, 0x800CCEFC VACUOUS+ | pakcreate/pak_manager, pakcreate/create_player, pakcreate/pause_quit, pakcreate/after | reached (CREATE PLAYER: name entry, note NRUE/5D written to the fresh pak image; then a race and quit). Loading an existing note, ghosts on pak not reached |
| pak_errors: Controller Pak error paths: none, full, damaged, wrong pak, repair | 2 | PLAYER n with no/full/corrupt pak | - | paknone/nopak_boot, paknone/pak_none, rumble/nopak_boot | partial (no pak: boot notice NO CONTROLLER PAK DETECTED / CONTINUE WITHOUT SAVING, PLAYER 1 screen; full/damaged/wrong pak not reached) |
| rumble: Rumble Pak (detect, INSERT RUMBLE PAK NOW, rumble on impacts) | 3 | rumble pak in a controller; pause RUMBLE PAK | 0x80009F20 SHIM+, 0x8000A194 SHIM+, 0x800A3A44 not-in-inventory- | rumble/pak_status, rumble/pause_rumble, rumble/race | partial (rumble pak in controller 1, race with wall impacts, pause RUMBLE PAK item; INSERT RUMBLE PAK NOW banner seen in pakcreate when the pak row was switched to controller 2) |
| unlocks: Unlocks (tracks, cars, parts, circuits), CONGRATULATIONS screen, persistence | 3 | earn coins/points/places; profile load | 0x800F2A28 V1+, 0x800F7564 V2-, 0x800F7644 V2+, 0x800F6040 not-in-inventory-, 0x800F6234 not-in-inventory- | race1p/results, circuit/results | partial (no unlock earned) |
| cheats: Cheat codes (button codes at the main menu, CHEATS screen 0x2000) | 2 | MAIN MENU code entry | 0x8038F648 LANE+, 0x8039C910 LANE+ | cheats/cheat_code, cheats/cheats_screen, cheats/race | reached (main-menu code, CHEATS screen, codes 0/3/5/15/20 set; race with CAR COLLISIONS OFF, UPSIDE-DOWN, SUPER SPEED, FOG COLOR) |
| debug_menu: Debug menu / PATH EDITOR (developer items of MAIN MENU) | 1 | MAIN MENU items 7/8 when enabled | - | - | not-reached |
| credits: Credits screen / scroll | 2 | complete circuits (route unknown) | 0x800D6698 V1+, 0x800D67C0 V1- | attract/attract | partial (the attract cycle shows the PROGRAMMERS.. credit pages over the demo races, dumps/cov10 paknone shots; the end-of-circuit credits roll is not reached) |
| sfx_engine: Engine sound pitch (per car, per player) | 4 | any race | 0x800E0050 V1+ | race1p/race, race4p/race | reached |
| sfx_positional: Positional SFX, Doppler, crash/collision sounds, horn | 4 | any race | - | race1p/race | reached |
| speech: Announcer speech samples | 3 | race start / finish / battle | - | race1p/race, race1p/finish | partial |
| music: Music per song (12 songs; menus, races, results, credits; AUDIO jukebox) | 4 | menus, races, AUDIO -> MUSIC TRACK | 0x8008AA40 V1- | attract/attract, options/audio | partial (songs of the sessions run only) |
| slowdown_timestep: Slowdown / variable time step (dt 0x8002EB94) under load | 4 | 4P split screen, busy scenes | - | race4p/race | partial (reached; frame-time behaviour not measured) |
| long_session: Long-session limits: pools, timers (clock wrap), heaps | 3 | many races in one power-on | - | race1p/race_again, practice/race_again | partial (2 races per power-on only) |
| expansion_pak: Memory Expansion Pak checks (MEMORY EXPANSION PAK ENHANCED / REQUIRES) | 2 | boot with/without 8 MB | - | - | not-reached (sessions always have 8 MB) |
| web_site: WEB SITE screen | 1 | MAIN MENU WEB SITE (when shown) | - | - | not-reached |
| languages: Language select (English, Spanish, Italian, German, Dutch, French) | 2 | OPTIONS LANGUAGE | - | - | not-reached |


Not reached by any session (9): controller_absent, obstacle, battle_scoring_variants, backward_mirror,
car_setup, debug_menu, expansion_pak, web_site, languages. The status column says why for each one,
and gives the next step where one is known.

## 3. Reach map method

### 3.1 Sessions (scripted controller input)

`tools/coverage/sessions/<name>.txt` holds one script per session. `_*.inc` files are shared
fragments (`@include`), and `@chord P HOLD PRESS` is one step of a docs/054 cheat code. The
frontend `tools/coverage/emu/m64cov.c` runs a script one step per frame callback, so input is
**frame-exact and deterministic**: no wall-clock sleeps, unlike the older lane harnesses. The
input plugin `covinput.c` receives its pad words directly from the frontend. Every controller port
can be present or absent, and can hold a Controller Pak, a Rumble Pak or nothing
(`#env M64COV_PADS=1:mem,1:mem,0:none,0:none`).

Commands: `wait`, `press P HEX [frames gap]`, `hold`, `release`, `waitstate MASK [timeout]` (game
state 0x801174B4, docs/042), `waitw`, `poke*`, `phase NAME`, `shot`, `dump`, `save`/`load`,
`auto P SIGN [AHEAD]` and `quit`. `auto` is the closed-loop autopilot of the race lane (docs/066),
re-implemented in the frontend for any local player. It uses the main-road point graph 0x801407F0
and player record 0x80152818 + P*0x3B8 (basis +0x50), holds A, and steers. With it, a 1P race on
TRACK 1 finishes in about 7,000 frames, and 2P races finish too.

Every session starts from power-on with a wiped save directory, so each Controller Pak image is
fresh. A `phase NAME` step writes the call counters of the phase that is ending to
`dumps/cov10/runs/<session>/<phase>.cov`. `trace.log` records every game-state change and every
step, including any `waitstate` TIMEOUT. A timeout does not stop the run: the reach of the run is
still valid, only the label of that phase is less precise. Shots go to `.../shots/*.png`. Run
time is 1-3 minutes per session, about 100 game frames/s. The 14 batch-10 sessions run in about 5 minutes
with 6 in parallel.

| session | frames | what it does (see the script header) |
|---|---|---|
| attract | 6,842 | power-on, title left alone: demo races and credit pages |
| race1p | 12,178 | SINGLE RACE T1 to the finish, pause walk, ENTER YOUR NAME, BEST LAPS, GAME OVER, LAP TIMES, RACE AGAIN, pause QUIT (YES) |
| practice | 6,404 | PRACTICE T1, pause RESTART (YES), pause QUIT |
| ghost | 8,472 | GHOST RACE T1 to the finish, results |
| circuit | 8,495 | CIRCUIT -> circuit select -> BEGINNER race 1 to the finish, circuit results |
| stunt | 11,289 | STUNT 1 with gas, steering sweeps and wings until the time limit (2,184 points, tricks), GAME OVER |
| battle2p | 15,430 | PLAYERS 2, BATTLE, BATTLE 1, both players drive and fire, pause walk, QUIT |
| race2p | 7,171 | 2P split-screen T1, both on the autopilot to the finish, results |
| race4p | 4,024+ | 4P SINGLE RACE TRACK 1 (venue 0 checked) through the SELECT MODE enable poke `_mp_race_enable.inc` (batch 11; the shipped menu has no 3P / 4P track race, sec. 3.1.1), autopilot x4; the cov10 core stalls at the 4P track-race pause (2 of 2 runs), so the table has boot / frontend / load / race only |
| race3p | 9,003 | 3P SINGLE RACE TRACK 3 (venue 2 checked) through the same poke, autopilot x3, pause walk, QUIT (3P QUIT goes straight to 0x02000000: 2 TIMEOUTs on the GAME OVER steps) |
| stunt4p | 6,876 | the batch-10 race4p script unchanged: PLAYERS 4 + A lands on STUNT 1 (venue 14 checked), four-way split screen, autopilot x4, pause walk, QUIT |
| options | 3,688 | MAIN MENU RECORDS (2 pages), OPTIONS, AUDIO (MUSIC TRACK jukebox), VIDEO |
| cheats | 6,883 | main-menu code -> CHEATS item; codes CAR COLLISIONS, TRACK ORIENTATION, SUPER SPEED, ALL TRACKS, FOG COLOR; race (upside-down track) |
| pakcreate | 11,771 | PLAYER 1 -> CREATE PLAYER -> name entry; note `NRUE`/`5D` written to the fresh pak; race; QUIT |
| paknone | 1,467 | no pak: NO CONTROLLER PAK DETECTED / CONTINUE WITHOUT SAVING, PLAYER 1 screen |
| rumble | 3,490 | Rumble Pak in controller 1: boot notice, race with wall hits, pause RUMBLE PAK item |

#### 3.1.1 3P / 4P: the shipped menu has no track race (batch 11)

SELECT MODE asks `fe_mode_enabled` 0x80399394 = s8 `0x803B4679[players * 7 + mode]`; with 3 or 4 players only STUNT (4)
and BATTLE (6) are 1, so PLAYERS 3 / 4 + A lands on STUNT and SELECT TRACK on STUNT 1 (venue 14). The batch-10
race4p row ("4P split-screen T1") was in fact a 4P stunt; it is kept as `stunt4p`. `race4p` / `race3p` reach a track
through a precondition poke of the two SINGLE RACE enable bytes (0x803B468E, 0x803B4695; menu data, never compared:
docs/080 sec. 8.2), and every 3P / 4P script checks the venue byte s8 0x8014978C in its race phase (`waitw`).
**These two sessions are not player-reachable** (the shipped game never offers a 3P / 4P SINGLE RACE): `features.json`
lists them under `not_player_reachable`, feature `multiplayer_4p` says so in its status, and `reachmap.py` reports the
entered functions they add on their own separately (the "only in not-player-reachable sessions" row of sec. 4: 1
function, 0x800C54F0, V3), marks every gap with a `reachable` column (gaps.tsv; the "player-reachable" column of the
top-gap table) and attributes a gap to a player-reachable phase first. `stunt4p` (4P STUNT 1 by input) is reachable.

### 3.2 Counting function entries: an instrumented core, not breakpoints or PC sampling

The counter is compiled into a private copy of `harness/m64core-dbg`
(`tools/coverage/emu/patch_core.py` + `covhook.c`). The `DECLARE_JUMP` macro of the pure and cached
interpreters calls `cov_hit()` on every **taken** jump:
- jumps with a link register (JAL, JALR, BxxAL) count their target as a CALL;
- a plain J counts its target as a JUMP; it is kept only when the target is a function start (a
  tail call).

Counts go into a 1 M-entry array over 0x80000000-0x80400000, and `m64cov` dumps and resets the
array at each `phase`. The run uses the cached interpreter (`R4300Emulator = 1`), because the arm64
new dynarec is not instrumented.

Why not the two suggested methods:
- **Exec breakpoints on about 2,130 entries.** The stock debugger checks the breakpoint list on
  every instruction, so each instruction would cost thousands of compares. Also, a breakpoint only
  says "hit", not how many times.
- **PC sampling.** Sampling is statistical. It misses short and rare functions, and rare paths are
  exactly what this lane is looking for.

Hooking the jump instruction is **exact** (every call, with a count), costs almost nothing (about
100 frames/s, roughly 3x real time), and has no sampling error.

Overlays: ovl1 (menus) and ovl2 (race and battle HUD) share vram 0x8038A400. For targets in that
window, the counter also records the RDRAM word at 0x8038A400 at call time (a signature). `reachmap.py
build` assigns each signature to the overlay whose function starts it hits. In practice there are
two signatures in every session: 0x3C0E803C = ovl1 and 0x03E00008 = ovl2.

Mapping and limits:
- Targets map to `tools/plan/inventory/functions.csv` and to 4 extra MusyX-override functions that
  the evidence report knows but that lie past the last inventory row
  (`tools/coverage/data/extra_functions.csv`; 0x8002C5E0 alone takes 0.2-0.9 M calls per session).
- **Not seen: entries that are not jumps.**
  - A function reached by a branch or by falling through from the code before it. Example:
    0x80104A58 (`highscore_entry_anim`) is reached by a `b` from 0x80104A50, so it shows 0 entries
    although the name-entry screen ran. This is most likely a bad function split in the inventory.
  - Functions entered only through `eret` or a thread start (osCreateThread entry points: boot_main,
    loader, sim, audio, gfx threads) and the exception vector (0x800001D0 is the only unmapped call
    target).
  - The audit puts these misses at about 1.5 % of entered functions. Their reach rows read 0, so treat
    "never entered" as an upper bound.
- Interior call targets (calls into the middle of a function body) are counted separately in the
  reach tsv files and are not counted as entries.

### 3.3 Evidence classes and level sources (join with docs/070 and the lanes)

Each inventory function's class is the **strongest** of two claims. `data/levels.tsv` records the
class and its source for every function; `gaps.tsv` has a `level_source` column.

1. **The docs/070 report row.** `tools/coverage/data/evidence.tsv` is the per-function output of
   `tools/port/report.py --tsv`, built from the same build dir and with the same totals as docs/070:
   1,604 ported, 652 V2+, 421 V3. Refresh it with `reachmap.py evidence`.
2. **The lane claim, from `tools/coverage/lane_evidence.py`**, written to `data/lane_evidence.tsv`
   (210 addresses). Machine-readable sources come first:
   - every port registered in the production adapter registries `gamecore/ported/hand/*_adapters.c`
     is LANE. Ports in `snapfree_`/`load10_adapters.c` are race-load ports checked end to end only,
     so they are E2E;
   - per-function level rows in gamecore/race/STATUS.md, docs/066, docs/067 and docs/077 sec. 10
     (0x800C5644);
   - battle, by the docs/068 sec. 8 rule: gamecore/battle/STATUS.md rows are V2, the mutation table
     rows with at least 80 % kills are V3, and the "below 80 %" rows are V1;
   - the docs/072 boot-lane file table and the docs/054 unlocks table are LANE (no level stated).

Precedence: V3 > V2 > V1 > LANE > VACUOUS > E2E > KFAIL > UNTESTED > FAIL. So a lane V3 beats a
weaker generated-twin row, and a measured V1 beats a lane port with no stated level. Only when
neither source has the function do the fallbacks apply: the docs/060 shim table (SHIM), libgcc
(NATIVE), the docs/072 inflate endpoints and the old inventory `gamecore_state` (LANE), libultra
(PLATFORM), and otherwise UNPORTED.

Names follow the lanes where they registered one. For example, 0x800C5644 is `phys_face_contact`,
not the inventory's `camera_play_script`. 0x80390F60 is the pickup respawn and armour flash pass,
not a HUD draw (docs/047:208). 0x80392FE4 is the health-bar HUD callback (docs/068). 0x800AEB54 is
`race_frame_human_visibility`, not a camera function.

| class | meaning |
|---|---|
| V3 / V2 / V1 | docs/056 sec. 3.1 levels, from the report or from a lane |
| VACUOUS / UNTESTED / KFAIL / FAIL | report row without a level, and no stronger lane claim |
| LANE | hand port registered or validated in a lane without a stated level |
| E2E | race-load hand port checked end to end only (snapfree / load10) |
| SHIM / NATIVE / PLATFORM | docs/060 shim / libgcc helper / libultra (docs/056 sec. 9) |
| UNPORTED | no evidence anywhere |

A **gap** is a function the real game entered whose class is not V3. Gaps are ranked by
`score = impact x severity(class) x (1 + log10(1 + calls))`, with severity UNPORTED/FAIL 6,
UNTESTED/KFAIL 5, VACUOUS/E2E 4, V1/LANE/PLATFORM 3, SHIM 2, V2/NATIVE 1. The impact is that of the
feature of the function's **hottest phase**: the phase of at least 300 frames with the most calls
per frame, mapped to the first feature whose `reach` lists that phase.

## 4. Results

Class columns: V3 / V2 / V1 / VACUOUS / UNTESTED / KFAIL / FAIL / LANE / E2E / SHIM / NATIVE / PLATFORM / UNPORTED (sec. 3.3).

**Entered by the real game in these sessions: 1343 of 2130 inventory functions.**

| set | functions | V3 | V2 | V1 | VACUOUS | UNTESTED | KFAIL | FAIL | LANE | E2E | SHIM | NATIVE | PLATFORM | UNPORTED |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| entered (all sessions) | 1343 | 434 | 241 | 307 | 57 | 7 | 2 | 0 | 96 | 4 | 36 | 3 | 88 | 68 |
| never entered | 787 | 116 | 69 | 63 | 205 | 127 | 10 | 0 | 23 | 0 | 6 | 14 | 37 | 117 |
| whole inventory | 2130 | 550 | 310 | 370 | 262 | 134 | 12 | 0 | 119 | 4 | 42 | 17 | 125 | 185 |

Per feature (functions entered in the feature's session phases; "unique" = not entered by boot/title/front-end):

| feature | impact | entered | V3 | V2 | V1 | VACUOUS | UNTESTED | KFAIL | FAIL | LANE | E2E | SHIM | NATIVE | PLATFORM | UNPORTED | unique | unique below V3 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| boot | 5 | 569 | 146 | 87 | 130 | 37 | 2 | 0 | 0 | 45 | 2 | 33 | 2 | 82 | 3 | 0 | 0 |
| title | 5 | 594 | 249 | 93 | 118 | 28 | 1 | 0 | 0 | 34 | 3 | 25 | 3 | 38 | 2 | 0 | 0 |
| attract_demo | 3 | 699 | 291 | 119 | 139 | 33 | 1 | 0 | 0 | 40 | 4 | 27 | 3 | 39 | 3 | 34 | 18 |
| frontend_menus | 5 | 1034 | 362 | 178 | 223 | 53 | 2 | 2 | 0 | 78 | 4 | 29 | 3 | 52 | 48 | 69 | 46 |
| race_load | 5 | 778 | 305 | 142 | 185 | 34 | 1 | 2 | 0 | 37 | 3 | 26 | 3 | 38 | 2 | 59 | 42 |
| race_1p | 5 | 704 | 261 | 116 | 191 | 36 | 1 | 2 | 0 | 27 | 2 | 24 | 3 | 38 | 3 | 77 | 56 |
| physics_ai | 5 | 715 | 269 | 118 | 191 | 36 | 1 | 2 | 0 | 28 | 2 | 24 | 3 | 38 | 3 | 80 | 56 |
| track_world | 5 | 703 | 261 | 115 | 191 | 36 | 1 | 2 | 0 | 27 | 2 | 24 | 3 | 38 | 3 | 77 | 56 |
| hud_race | 5 | 703 | 261 | 115 | 191 | 36 | 1 | 2 | 0 | 27 | 2 | 24 | 3 | 38 | 3 | 77 | 56 |
| camera | 4 | 715 | 269 | 118 | 191 | 36 | 1 | 2 | 0 | 28 | 2 | 24 | 3 | 38 | 3 | 80 | 56 |
| pause | 4 | 625 | 227 | 116 | 159 | 28 | 1 | 2 | 0 | 23 | 2 | 25 | 3 | 37 | 2 | 64 | 48 |
| restart_quit | 4 | 932 | 339 | 171 | 233 | 45 | 3 | 2 | 0 | 50 | 4 | 27 | 3 | 47 | 8 | 117 | 88 |
| results_hiscore | 4 | 722 | 277 | 121 | 192 | 37 | 0 | 1 | 0 | 20 | 3 | 26 | 3 | 38 | 4 | 56 | 43 |
| multiplayer_2p | 4 | 733 | 272 | 121 | 200 | 36 | 1 | 2 | 0 | 28 | 2 | 25 | 3 | 38 | 5 | 91 | 66 |
| multiplayer_4p | 4 | 657 | 253 | 117 | 163 | 29 | 1 | 2 | 0 | 23 | 2 | 24 | 3 | 38 | 2 | 85 | 55 |
| practice | 3 | 570 | 218 | 92 | 145 | 28 | 0 | 1 | 0 | 20 | 2 | 21 | 3 | 38 | 2 | 47 | 32 |
| ghost_race | 3 | 737 | 279 | 116 | 202 | 35 | 3 | 2 | 0 | 27 | 2 | 25 | 3 | 38 | 5 | 113 | 73 |
| circuit | 3 | 736 | 271 | 122 | 204 | 36 | 1 | 2 | 0 | 27 | 2 | 25 | 3 | 38 | 5 | 101 | 73 |
| stunt | 4 | 665 | 248 | 113 | 173 | 35 | 1 | 1 | 0 | 22 | 2 | 24 | 3 | 38 | 5 | 64 | 40 |
| battle | 4 | 507 | 178 | 92 | 125 | 26 | 0 | 1 | 0 | 17 | 2 | 23 | 3 | 38 | 2 | 35 | 26 |
| race_options | 3 | 409 | 125 | 66 | 93 | 26 | 0 | 1 | 0 | 36 | 0 | 22 | 0 | 38 | 2 | 7 | 6 |
| ai_difficulty | 3 | 703 | 261 | 115 | 191 | 36 | 1 | 2 | 0 | 27 | 2 | 24 | 3 | 38 | 3 | 77 | 56 |
| options_menus | 3 | 491 | 145 | 76 | 127 | 33 | 1 | 1 | 0 | 39 | 0 | 24 | 0 | 41 | 4 | 32 | 23 |
| records_stats | 2 | 387 | 115 | 63 | 87 | 27 | 0 | 1 | 0 | 23 | 0 | 21 | 0 | 37 | 13 | 11 | 11 |
| pal_50hz | 2 | 384 | 114 | 62 | 91 | 26 | 0 | 1 | 0 | 24 | 0 | 23 | 0 | 39 | 4 | 8 | 6 |
| pak_save | 4 | 820 | 266 | 132 | 197 | 45 | 5 | 2 | 0 | 61 | 2 | 28 | 3 | 56 | 23 | 84 | 69 |
| pak_errors | 2 | 612 | 183 | 93 | 126 | 42 | 1 | 1 | 0 | 61 | 2 | 28 | 0 | 40 | 35 | 0 | 0 |
| rumble | 3 | 873 | 308 | 138 | 196 | 44 | 3 | 2 | 0 | 64 | 4 | 30 | 3 | 45 | 36 | 60 | 45 |
| unlocks | 3 | 719 | 275 | 120 | 192 | 37 | 0 | 1 | 0 | 20 | 3 | 26 | 3 | 38 | 4 | 56 | 43 |
| cheats | 2 | 681 | 262 | 118 | 157 | 30 | 0 | 2 | 0 | 42 | 2 | 23 | 3 | 39 | 3 | 57 | 39 |
| credits | 2 | 699 | 291 | 119 | 139 | 33 | 1 | 0 | 0 | 40 | 4 | 27 | 3 | 39 | 3 | 34 | 18 |
| sfx_engine | 4 | 715 | 269 | 118 | 191 | 36 | 1 | 2 | 0 | 28 | 2 | 24 | 3 | 38 | 3 | 80 | 56 |
| sfx_positional | 4 | 703 | 261 | 115 | 191 | 36 | 1 | 2 | 0 | 27 | 2 | 24 | 3 | 38 | 3 | 77 | 56 |
| speech | 3 | 704 | 261 | 116 | 191 | 36 | 1 | 2 | 0 | 27 | 2 | 24 | 3 | 38 | 3 | 77 | 56 |
| music | 4 | 807 | 320 | 141 | 179 | 41 | 1 | 1 | 0 | 48 | 4 | 27 | 3 | 39 | 3 | 50 | 28 |
| slowdown_timestep | 4 | 592 | 230 | 96 | 148 | 28 | 0 | 2 | 0 | 21 | 2 | 22 | 3 | 38 | 2 | 58 | 37 |
| long_session | 3 | 581 | 224 | 94 | 148 | 28 | 0 | 2 | 0 | 20 | 2 | 21 | 3 | 37 | 2 | 51 | 36 |


Top 30 of the raw function ranking (score = feature impact x class severity x (1 + log10(1 + calls)); names follow the lanes where registered):

| # | score | feature | class | function | subsystem | calls | hottest phase (calls/frame) |
|---|---|---|---|---|---|---|---|
| 1 | 208.8 | physics_ai | UNPORTED | static 0x8000E3C0 `sqrtf` | libm | 913182 | race4p/race |
| 2 | 195.4 | physics_ai | UNPORTED | static 0x8000D2B0 `bcopy` | libc | 326636 | race4p/race |
| 3 | 188.5 | frontend_menus | UNPORTED | ovl1 0x8039D494 `func_8039D494` | frontend | 192546 | race4p/frontend |
| 4 | 181.0 | frontend_menus | UNPORTED | ovl1 0x80390DCC `func_80390DCC` | frontend | 107744 | race4p/frontend |
| 5 | 160.4 | frontend_menus | UNPORTED | ovl1 0x803A4134 `func_803A4134` | frontend | 22192 | pakcreate/mode |
| 6 | 159.3 | frontend_menus | UNPORTED | ovl1 0x803A3DA4 `func_803A3DA4` | frontend | 20352 | race4p/frontend |
| 7 | 155.5 | frontend_menus | UNPORTED | ovl1 0x803A3A6C `func_803A3A6C` | frontend | 15264 | race4p/frontend |
| 8 | 151.4 | physics_ai | KFAIL | game 0x800BE9E8 `music_tempo_adjust` | audio | 113768 | race4p/race |
| 9 | 148.9 | physics_ai | E2E | game 0x800AD4C8 `race_frame_edge_near` | track | 2779782 | race4p/race |
| 10 | 147.3 | physics_ai | VACUOUS | static 0x80020FDC `func_80020FDC` | audio | 2319139 | race4p/race |
| 11 | 147.3 | physics_ai | VACUOUS | static 0x80019AD4 `func_80019AD4` | audio | 2313026 | race4p/race |
| 12 | 147.3 | physics_ai | VACUOUS | static 0x800214E8 `func_800214E8` | audio | 2313026 | race4p/race |
| 13 | 147.3 | physics_ai | VACUOUS | static 0x80021508 `func_80021508` | audio | 2313026 | race4p/race |
| 14 | 147.3 | physics_ai | VACUOUS | static 0x80021528 `func_80021528` | audio | 2313026 | race4p/race |
| 15 | 145.8 | frontend_menus | UNPORTED | game 0x80100E58 `func_80100E58` | unknown | 7218 | pakcreate/after |
| 16 | 141.1 | frontend_menus | UNPORTED | ovl1 0x8039D6A4 `func_8039D6A4` | frontend | 5055 | race4p/frontend |
| 17 | 139.4 | frontend_menus | UNPORTED | ovl1 0x8039D300 `func_8039D300` | frontend | 4441 | race4p/frontend |
| 18 | 138.5 | physics_ai | VACUOUS | static 0x800214C8 `func_800214C8` | audio | 838208 | race4p/race |
| 19 | 136.6 | frontend_menus | UNPORTED | ovl1 0x8039EF08 `func_8039EF08` | frontend | 3560 | pakcreate/mode |
| 20 | 135.2 | title | VACUOUS | game 0x8010C02C `func_8010C02C` | unknown | 577192 | attract/title |
| 21 | 133.3 | frontend_menus | UNPORTED | ovl1 0x8039E444 `func_8039E444` | frontend | 2768 | pakcreate/mode |
| 22 | 133.3 | frontend_menus | UNPORTED | ovl1 0x8039ED20 `func_8039ED20` | frontend | 2768 | pakcreate/mode |
| 23 | 128.6 | restart_quit | VACUOUS | game 0x80096288 `func_80096288` | audio | 10919901 | race3p/pause_quit |
| 24 | 128.2 | stunt | KFAIL | game 0x800B4360 `fcvt_wrapper` | unknown | 256346 | stunt/results |
| 25 | 126.8 | physics_ai | VACUOUS | static 0x8001D928 `func_8001D928` | audio | 218433 | race4p/race |
| 26 | 126.8 | physics_ai | VACUOUS | static 0x8001DC08 `func_8001DC08` | audio | 218433 | race4p/race |
| 27 | 126.8 | physics_ai | VACUOUS | static 0x8001DDE0 `func_8001DDE0` | audio | 218433 | race4p/race |
| 28 | 126.8 | physics_ai | VACUOUS | static 0x800118C0 `func_800118C0` | audio | 218417 | race4p/race |
| 29 | 126.8 | physics_ai | VACUOUS | static 0x80011CD8 `func_80011CD8` | audio | 218417 | race4p/race |
| 30 | 126.8 | physics_ai | VACUOUS | static 0x8001C3CC `func_8001C3CC` | audio | 218417 | race4p/race |

The full ranked list (909 gaps as of 2026-11-11; 1,009 in batch 10, with every phase that enters each function) is in
`tools/coverage/data/gaps.tsv`. Machine-readable data: `tools/coverage/data/reachmap.json`. Per-session
function counts by phase: `tools/coverage/data/reach/<session>.tsv`.

## 5. What the map shows (findings)

1. **Mode-specific code is small. The shared core is large and mostly below V3.** Beyond what boot,
   title, the front end, loading and a 1P race already enter, each mode adds only a few functions:
   battle 9, stunt 9, 4P 4, 2P 1, ghost 28, circuit 11, options screens 34, Controller Pak creation
   19. The risk is in the race core that every mode runs: 1,009 entered functions are below V3.
2. **The most-called functions are among the least validated.** The MusyX voice engine runs every
   frame. 26 audio functions with more than 1 M calls are VACUOUS or V1: 0x80021150 and 0x80020A04
   (16.9 M each), 0x8001E688 (9.8 M), and a block of about 15 near 2.0 M. 205 entered audio
   functions are below V3. This is the "sound pool" class.
3. **Walls.** The face-contact test itself, 0x800C5644 (2.4 M calls), is V3 (docs/067/077). The code
   around it is not: `track_collision_edge` 0x8009DD18 (15.6 M) and the track collision anchor
   0x8009DC50 are VACUOUS, and 0x8009D45C (7.7 M) and 0x800C3AD0 (5.6 M) are V1.
4. **ovl2 is resident during the title, races and battle** (docs/047). Its HUD functions run in every
   race and in the stunt HUD: health bar 0x80392FE4, icons 0x80391B00 / 0x80391650 / 0x80391864,
   score and stunt text 0x80392894. They are battle-lane V2, because mutation has not been run on
   them (docs/068 sec. 8). Six battle functions are V1: 0x8038CB20, 0x8038DA78, 0x8038DDDC,
   0x8038E114, 0x8038F568 and 0x8038FCE0.
5. **The front-end overlay is the largest unported block the game actually runs.** 55 ovl1
   functions are entered and have no port. They include car select model and paint (0x8039D494,
   0x80390DCC; the docs/054 BATTLE PAINT SHOP and FRAME SCALE readers), 0x803A4134, 0x803A3DA4,
   0x803A3A6C and circuit select 0x8039C140. Another 41 entered ovl1 functions are lane hand ports
   (docs/072 boot front end, docs/054 unlocks, fe10) without a stated level.
6. **Hot entry points with no stated level.** `game_loop` 0x800FD464, pad read 0x800E73D8 and
   resource request 0x80097798 are boot-lane hand ports (docs/072), validated by whole-run flows.
   Their report rows are UNTESTED, because mipsi cannot run them. Three KFAILs sit on hot paths:
   sprintf `fcvt_wrapper` 0x800B4360 (220 k calls, every HUD number), `entity_spawn_init`
   0x8008EA10 (race restart) and `music_tempo_adjust` 0x800BE9E8.
7. **Flows found while scripting** (now in the session scripts):
   - Booting without a Controller Pak stops on "NO CONTROLLER PAK DETECTED ... CONTINUE WITHOUT
     SAVING" (game state 0x40000000) until A is pressed.
   - Pause -> QUIT asks "ARE YOU SURE? YES NO" with NO preselected. It then goes through the results
     flow (0x2000000), BEST AVERAGES and the GAME OVER menu (0x800000).
   - The credit pages are part of the attract cycle.
   - Stunt ends in state 0x800000.
   - RIGHT on the PLAYER n CONTROLLER PAK row switches the pak to another controller.
   - OBSTACLE and BATTLE are not in the 1P mode cycle.
8. **116 V3 functions were never entered.** They are validated on captured or designed states that
   62 minutes of scripted play did not produce. These are candidates for checking that the
   captured contexts are realistic (docs/059).
9. **788 inventory functions were never entered** (upper bound, sec. 3.2). This includes 209
   VACUOUS and 127 UNTESTED. They need the missing features (obstacle, car setup, backward/mirror,
   pak errors, languages, boot without the Expansion Pak, ...) or they are dead code.

## 6. Commands (clean checkout)

```
# report only: committed data, no ROM, no emulator (this is the lane's gate)
sh tools/coverage/run_all.sh
#   -> tools/coverage/data/{reachmap.md, reachmap.json, gaps.tsv}; prints "OK cov10: ..."

# full capture: build the private emulator, run all 16 sessions, rebuild reach/*.tsv, report
#   needs harness/m64core-dbg (local only), Homebrew mupen64plus 2.6.0, the ROM (repo root or $RUSH_ROM)
sh tools/coverage/run_all.sh --capture          # prints SKIP for the capture step when those are missing
COV_JOBS=4 sh tools/coverage/run_all.sh --capture

# pieces
sh tools/coverage/emu/build.sh                   # -> $M64COV_DIR (default /tmp/m64-cov10): core + m64cov + covinput
python3 tools/coverage/run_sessions.py race1p battle2p --jobs 2   # some sessions -> dumps/cov10/runs/<s>/
python3 tools/coverage/reachmap.py build [SESSION ...]            # .cov -> tools/coverage/data/reach/<s>.tsv
GC_BUILD_DIR=/tmp/ported-build6 python3 tools/coverage/reachmap.py evidence   # refresh evidence.tsv
python3 tools/coverage/lane_evidence.py         # lane levels -> tools/coverage/data/lane_evidence.tsv (report reads the sources live)
python3 tools/coverage/reachmap.py report [--top N]   # also writes data/levels.tsv (class + level source per function)
```

Checked from a copy of the tracked and new files only (no `harness/`, no `dumps/`, no ROM):
the report step prints OK, and `--capture` prints SKIP and still reports. `dumps/cov10/` keeps the
local evidence: per-session `.cov` counters, `trace.log`, `script.expanded.txt`, shots and the pak
images (`pakcreate` holds the created note). Screenshots and pak images stay out of the public repo
(.gitignore).

## 7. Ranked worklist: top gaps by player impact

Grouped where one fix covers many functions. Sorted by impact on the player, then call volume.
Classes, sources and counts come from `gaps.tsv` and `levels.tsv` (after the lane join of sec. 3.3).

| # | gap | functions (class) | calls in the sessions | player impact |
|---|---|---|---|---|
| 1 | ovl1 front end: car select model/paint 0x8039D494, 0x80390DCC, 0x803A4134, 0x803A3DA4, 0x803A3A6C, 0x8039D6A4, 0x8039D300, 0x8039EF08, circuit select 0x8039C140 | 55 entered ovl1 functions UNPORTED | up to 152 k each | every game goes through them |
| 2 | walls / track collision around the V3 face contact: `track_collision_edge` 0x8009DD18, 0x8009DC50, 0x8009D45C, 0x800C3AD0 | VACUOUS x2, V1 x2 | 15.6 M, 4.5 k, 7.7 M, 5.6 M | wall contact, every car, every frame |
| 3 | `entity_render_setup` 0x8008C884 | UNPORTED | 50 k | every race and battle frame |
| 4 | MusyX voice engine, per frame: 0x80021150, 0x80020A04, 0x8001E688, 0x80020FDC, 0x80019AD4, 0x8001A5D8, the 0x800214xx block, 0x8001EAA0 / 0x8001EDF4 | 26 functions >1 M calls, VACUOUS/V1 (205 audio gaps) | 1.9-16.9 M each | all sound, engine pitch, Doppler |
| 5 | libm/libc neither shimmed nor ported: `sqrtf` 0x8000E3C0, `bcopy` 0x8000D2B0 | 2 UNPORTED | 761 k / 297 k | physics, camera, copies |
| 6 | hot KFAILs: sprintf `fcvt_wrapper` 0x800B4360, `entity_spawn_init` 0x8008EA10, `music_tempo_adjust` 0x800BE9E8 | 3 KFAIL | 220 k / 75 k / 75 k | HUD numbers, restart, music |
| 7 | hot V1-only render/track/sound: `particle_system` 0x8009C8F0, 0x80087110, 0x8008705C, `sound_update_channel` 0x800B3D18 | 4 V1 | 5.4-11.1 M | every frame |
| 8 | input -> physics VACUOUS: `input_status_update` 0x80094DB0, `steering_apply` 0x8010C6C8, 0x800D1248, `physics_velocity_integrate_b` 0x8008B964, 0x800D52CC | 5 VACUOUS | 141 k-1.5 M | driving feel |
| 9 | race load and name lookup: `race_load_cmp_name` 0x8009508C and bsearch `entity_name_copy` 0x80092C58 (VACUOUS); `race_load_venue` 0x800BB9B0, `race_load_ghosts` 0x800F6AB8 and `race_frame_human_visibility` 0x800AEB54 checked end to end only (E2E) | 2 VACUOUS, 3 E2E | 2.0 M, 799 k, 54 k | every race start and every race frame |
| 10 | Controller Pak save path: pak_create 0x800A2D4C, pak flush 0x800A1F18, 0x800CD104 (UNTESTED); records write-back on quit/results 0x80100E58, 0x80102F30 (UNPORTED); osPfs (PLATFORM) | 19 functions only this path enters (23 UNPORTED in the pak_save feature) | 1-14 k | saving players, records, ghosts |
| 11 | main loop and input entry with no stated level: `game_loop` 0x800FD464, pad read 0x800E73D8, resource request 0x80097798 | 3 LANE (docs/072) | 97 k / 198 k / 1.4 k | every frame; needs whole-frame differentials and a stated level |
| 12 | ovl2 HUD (race, stunt, battle): health bar 0x80392FE4, icons 0x80391B00 / 0x80391650 / 0x80391864, score/stunt text 0x80392894 at V2 (mutation not run); battle V1 worklist 0x8038CB20, 0x8038DA78, 0x8038DDDC, 0x8038E114, 0x8038F568, 0x8038FCE0 | 28 V2, 6 V1 | 7-28 k | every race HUD, battle |
| 13 | stunt scoring: `stunt_award` 0x800C1B60 and detectors 0x800C220C, 0x800C2430 | 3 V1 (stunt_frame 0x800C2BE0 is lane V3 but not dispatched, docs/066 sec. 12) | per trick | stunt score |
| 14 | ghost race path (replay_step 0x800E5D64 is lane V3) | 113 ghost-phase functions outside the base set, 86 of them below V3 | | ghost record and playback |
| 15 | OPTIONS/AUDIO/VIDEO/RECORDS screens | 32 functions outside the base set, 27 of them below V3 | | settings, jukebox, PAL |

Features no session reaches yet, in impact order. Each needs a session before its functions can be
ranked: battle scoring variants, obstacle (finish a race with ALL TRACKS on, then SELECT MODE),
backward/mirror, car setup (paint, tires, tuning), languages, controller-removed messages, pak
full/damaged/wrong-pak, Expansion-Pak-less boot, debug menu / path editor.

## 8. Remaining

- **More sessions:** tracks 2-6, STUNT 2-4, battle arenas 2-8, obstacle, car setup, race
  settings (LAPS, BACKWARD, MIRROR, DIFFICULTY), ghost save to pak and ghost playback, the second
  circuit race and circuit codes, and every pause sub-screen. Also long sessions (many races per
  power-on, for the pool, timer and heap limits) and PAL 50 Hz actually switched. Each one is a
  script in `tools/coverage/sessions/`.
- **Battle drive:** the scripted drivers mostly push against the arena walls, so weapon pickups and
  kills (battle scoring) are thin. The autopilot needs a battle-arena path, for example the DC/arcade
  arena paths of docs/069.
- **Thread entry points** are invisible to the jump counter. An eret hook in the same core would add
  them.
- **Frame-time behaviour** (slowdown_timestep) is reached by race4p / stunt4p but not measured. The next step
  is to log dt 0x8002EB94 per frame in `m64cov`.
