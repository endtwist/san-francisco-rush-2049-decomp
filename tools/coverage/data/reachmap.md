Feature inventory (tools/coverage/features.json; anchors = doc-named ROM functions: class, `+` entered / `-` not entered in any session):

| feature | impact | entry from boot | anchors | sessions/phases | status |
|---|---|---|---|---|---|
| boot: Power-on boot, threads, scheduler, resource loader | 5 | power on | 0x800020F0 V3+, 0x800FD464 V3+, 0x800CA3B4 V1+, 0x800FD238 NOMUT+, 0x800AC75C V3+, 0x80097798 V3+, 0x80097164 V3+, 0x800E7808 V3+ | */boot, */nopak_boot | reached |
| title: Title screen, PRESS START, legal/licence text | 5 | boot -> state 0x8 | 0x800FD024 V1+, 0x8038F454 V3+ | attract/title | reached |
| attract_demo: Attract mode / demo races (no input at title) | 3 | title, no input ~20 s | - | attract/attract | reached |
| frontend_menus: Front end: MAIN MENU, PLAYER n, SELECT MODE, SELECT TRACK, car select | 5 | title START -> 0x10 -> 0x20 -> 0x40 -> 0x80 -> 0x100 | 0x80390418 V3+, 0x8039842C V3+, 0x80399D10 V3+, 0x8038E5DC V3+, 0x803A1EAC V3+, 0x800A04C4 V1+, 0x803ADDA8 V3+, 0x803A6B50 V3+ | */frontend, */frontend2, */mode, */menu_after, */after | reached |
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
| multiplayer_4p: 3-4 player split screen (controllers 3-4) | 4 | MAIN MENU PLAYERS 3 / 4 (SELECT MODE offers STUNT and BATTLE only: table 0x803B4679; track races via the precondition poke _mp_race_enable.inc) | - | race4p/race, race3p/race, race3p/pause, stunt4p/race, stunt4p/pause | reached; NOT player-reachable for the track races: 4P TRACK 1 / 3P TRACK 3 need the SELECT MODE enable poke 0x803B468E / 0x803B4695 (the shipped menu offers no 3P / 4P SINGLE RACE, docs/080 sec. 8.2); 4P STUNT 1 by input is player-reachable (stunt4p); the cov10 core stalls at the 4P track-race pause, so race4p has no pause phase |
| controller_absent: Controller removed / not attached messages | 2 | players > attached controllers, or unplug | - | pakhotplug/unplug | not-reached (needs a session with fewer pads than players) |
| practice: Practice mode | 3 | SELECT MODE PRACTICE | - | practice/race, practice/race_again | reached |
| ghost_race: Ghost race: record, play back, SAVE GHOST to Controller Pak | 3 | SELECT MODE GHOST RACE | 0x800E5D64 V3+ | ghost/race, ghost/finish, ghost/results, ghost2/race2, ghost2/finish2, ghost2/results2 | partial (record run + results; SAVE GHOST to pak and playback against a ghost not scripted) |
| circuit: Circuit mode (BEGINNER..EXTREME), circuit codes, circuit results | 3 | SELECT MODE CIRCUIT -> circuit select 0x4000 | 0x8039C140 UNPORTED+, 0x8039B120 UNPORTED+ | circuit/race, circuit/finish, circuit/results | partial (BEGINNER race 1 to the finish + circuit results; later races, codes not reached) |
| stunt: Stunt mode: tricks, wings, bonus multipliers, stunt scoring | 4 | SELECT MODE STUNT | 0x800C1B60 V1+, 0x800C2004 V3+, 0x800C220C V3+, 0x800C2430 V2+, 0x800C26C4 V2+, 0x800C2BE0 V3+ | stunt/stunt, stunt/results | reached |
| obstacle: Obstacle course (OBSTACLE 1) | 3 | SELECT MODE OBSTACLE (locked until unlocked) | - | - | not-reached (OBSTACLE locked in the 1P/2P mode rows; the cheats session turns ALL TRACKS on, which acts at the next unl_recompute in the results flow (docs/054): next step = finish a race with the cheat on, then SELECT MODE) |
| battle: Battle mode (2-4P): weapons, coins, health, battle scoring | 4 | PLAYERS 2 -> SELECT MODE BATTLE -> BATTLE 1 | 0x800FA9B4 V3+, 0x8038FCE0 V3+, 0x80390F60 V3+, 0x8038AA8C V3+, 0x80392894 V3+, 0x80392FE4 V3+ | battle2p/battle, battle2p/battle_end | reached (BATTLE 1, 2P) |
| battle_scoring_variants: Battle scoring variants (POINTS / MINUTES / NEG POINTS / DEATHS options) | 3 | battle options before the match | - | - | not-reached (defaults only) |
| race_options: Race settings: laps, drones, difficulty, handicap, deaths, fog, wind, gravity | 3 | track select / OPTIONS | - | options/options | partial (main-menu OPTIONS = HUD/display items: PLAYER ARROWS, TRACK MAP, RADAR, TIME..; LAPS/BACKWARD live on SELECT TRACK and were left at defaults) |
| backward_mirror: Backward and mirror tracks | 3 | race settings BACKWARD / MIRROR | - | - | not-reached |
| ai_difficulty: AI difficulty (NORMAL / ADVANCED / EXTREME), catch-up | 3 | race settings DIFFICULTY | - | race1p/race | partial (default difficulty) |
| car_setup: Car setup: paint (COLOR 1-3, TEAM, SHEEN), tires, rims, horn, transmission, engine, frame, wings | 3 | car select -> setup | - | - | not-reached (default car taken with A) |
| options_menus: OPTIONS / CONTROLS / AUDIO / VIDEO screens (main menu and pause) | 3 | MAIN MENU OPTIONS / AUDIO / VIDEO | 0x800CE358 V1+, 0x800CF290 V3+ | options/options, options/audio, options/video | reached (main menu; pause sub-screens not opened) |
| records_stats: RECORDS / STATISTICS screens | 2 | MAIN MENU RECORDS | 0x803AC54C UNPORTED- | options/records, totals/totals | reached (two pages) |
| pal_50hz: PAL FREQUENCY 50/60 Hz option (TESTING 60HZ FREQUENCY...) | 2 | VIDEO -> PAL FREQUENCY | 0x80001DFC V3+, 0x800E5D64 V3+ | options/video | partial (VIDEO screen walked with A/right; the 50 Hz switch itself is not confirmed) |
| pak_save: Controller Pak: create player note, save/load records, settings, ghosts | 4 | PLAYER n -> CREATE PLAYER / SELECT PLAYER | 0x800A2D4C UNTESTED+, 0x800A377C V1+, 0x800A1A60 VACUOUS-, 0x800A1F18 VACUOUS+, 0x800A2990 UNPORTED-, 0x800CCEFC VACUOUS+ | pakcreate/pak_manager, pakcreate/create_player, pakcreate/pause_quit, pakcreate/after, bootstart/pakmgr, bootstart/pakmgr_exit | reached (CREATE PLAYER: name entry, note NRUE/5D written to the fresh pak image; then a race and quit). Loading an existing note, ghosts on pak not reached |
| pak_errors: Controller Pak error paths: none, full, damaged, wrong pak, repair | 2 | PLAYER n with no/full/corrupt pak | - | paknone/nopak_boot, paknone/pak_none, rumble/nopak_boot, pakhotplug/hotplug_menu, pakhotplug/hotplug_player | partial (no pak: boot notice NO CONTROLLER PAK DETECTED / CONTINUE WITHOUT SAVING, PLAYER 1 screen; full/damaged/wrong pak not reached) |
| rumble: Rumble Pak (detect, INSERT RUMBLE PAK NOW, rumble on impacts) | 3 | rumble pak in a controller; pause RUMBLE PAK | 0x80009F20 NOMUT+, 0x8000A194 NOMUT+, 0x800A3A44 not-in-inventory- | rumble/pak_status, rumble/pause_rumble, rumble/race | partial (rumble pak in controller 1, race with wall impacts, pause RUMBLE PAK item; INSERT RUMBLE PAK NOW banner seen in pakcreate when the pak row was switched to controller 2) |
| unlocks: Unlocks (tracks, cars, parts, circuits), CONGRATULATIONS screen, persistence | 3 | earn coins/points/places; profile load | 0x800F2A28 V1+, 0x800F7564 V2-, 0x800F7644 V2+, 0x800F6040 not-in-inventory-, 0x800F6234 not-in-inventory- | race1p/results, circuit/results, unlock/results | partial (no unlock earned) |
| cheats: Cheat codes (button codes at the main menu, CHEATS screen 0x2000) | 2 | MAIN MENU code entry | 0x8038F648 V3+, 0x8039C910 V3+ | cheats/cheat_code, cheats/cheats_screen, cheats/race | reached (main-menu code, CHEATS screen, codes 0/3/5/15/20 set; race with CAR COLLISIONS OFF, UPSIDE-DOWN, SUPER SPEED, FOG COLOR) |
| debug_menu: Debug menu / PATH EDITOR (developer items of MAIN MENU) | 1 | MAIN MENU items 7/8 when enabled | - | - | not-reached |
| credits: Credits screen / scroll | 2 | complete circuits (route unknown) | 0x800D6698 V1+, 0x800D67C0 V1- | attract/attract | partial (the attract cycle shows the PROGRAMMERS.. credit pages over the demo races, dumps/cov10 paknone shots; the end-of-circuit credits roll is not reached) |
| sfx_engine: Engine sound pitch (per car, per player) | 4 | any race | 0x800E0050 V1+ | race1p/race, race4p/race | reached |
| sfx_positional: Positional SFX, Doppler, crash/collision sounds, horn | 4 | any race | - | race1p/race | reached |
| speech: Announcer speech samples | 3 | race start / finish / battle | - | race1p/race, race1p/finish | partial |
| music: Music per song (12 songs; menus, races, results, credits; AUDIO jukebox) | 4 | menus, races, AUDIO -> MUSIC TRACK | 0x8008AA40 V1+ | attract/attract, options/audio | partial (songs of the sessions run only) |
| slowdown_timestep: Slowdown / variable time step (dt 0x8002EB94) under load | 4 | 4P split screen, busy scenes | - | race4p/race | partial (reached; frame-time behaviour not measured) |
| long_session: Long-session limits: pools, timers (clock wrap), heaps | 3 | many races in one power-on | - | race1p/race_again, practice/race_again | partial (2 races per power-on only) |
| expansion_pak: Memory Expansion Pak checks (MEMORY EXPANSION PAK ENHANCED / REQUIRES) | 2 | boot with/without 8 MB | - | noexp | not-reached (sessions always have 8 MB) |
| web_site: WEB SITE screen | 1 | MAIN MENU WEB SITE (when shown) | - | - | not-reached |
| languages: Language select (English, Spanish, Italian, German, Dutch, French) | 2 | OPTIONS LANGUAGE | - | - | not-reached |
| reset_button: RESET button during play (PRE-NMI) and power cycle | 2 | RESET on the console (m64cov `reset` step) | - | resetbtn/reset_race, resetbtn/reset_boot, resetbtn/reset_menu, resetbtn/reset_hard | (batch 12: see docs/085) |

Columns: V3 / EMPTY / NOMUT / NOOUT / REPLACED / V2 / V1 / VACUOUS / UNTESTED / KFAIL / FAIL / LANE / E2E / SHIM / NATIVE / PLATFORM / UNPORTED (docs/079 sec. 3.3); DEAD = docs/083 class a/b/e (no reference anywhere, only from dead code, library with no path): out of every denominator (docs/085).

| session | phases |
|---|---|
| attract | attract, boot, title |
| battle2p | battle, battle_end, boot, frontend, load, pause, pause_quit |
| bootstart | boot, frontend, pakmgr, pakmgr_exit |
| cheats | boot, cheat_code, cheats_screen, frontend, frontend2, load, pause_quit, race |
| circuit | boot, finish, frontend, load, race, results |
| ghost | boot, finish, frontend, load, race, results |
| ghost2 | boot, finish, finish2, frontend, load, name_entry, race, race2, restart_load, results, results2 |
| noexp | after, boot, frontend, load, pause_quit, race |
| options | audio, boot, frontend, options, records, video |
| pakcreate | after, boot, create_player, frontend, load, mode, pak_manager, pause_quit, race |
| pakhotplug | after, boot, frontend, frontend2, hotplug_menu, hotplug_player, load, pause_quit, race, unplug |
| pakhotplug2 | boot, frontend, load, pakmgr, race, race_pause |
| paknone | boot, frontend, nopak_boot, pak_none |
| practice | boot, frontend, load, pause_quit, pause_restart, race, race_again, restart_load |
| race1p | boot, finish, frontend, load, menu_after, name_entry, pause, pause_quit, race, race_again, restart_load, results |
| race2p | boot, finish, frontend, load, race, results |
| race3p | boot, frontend, load, pause, pause_quit, race |
| race4p | boot, frontend, load, race |
| resetbtn | boot, frontend, load, race, reset_boot, reset_hard, reset_menu, reset_race |
| rumble | boot, frontend, load, nopak_boot, pak_status, pause_rumble, race |
| stunt | boot, frontend, load, pause, results, stunt |
| stunt4p | boot, frontend, load, pause, pause_quit, race |
| totals | boot, frontend, totals |
| unlock | boot, cheat_code, cheats_screen, finish, frontend, frontend2, load, name_entry, race, results |

**Entered by the real game in these sessions: 1418 of 1664 live inventory functions** (1398 by the jump counter + 20 counter blind spots, docs/083 class f; 468 dead functions are out of the denominator).

| set | functions | V3 | EMPTY | NOMUT | NOOUT | REPLACED | V2 | V1 | VACUOUS | UNTESTED | KFAIL | FAIL | LANE | E2E | SHIM | NATIVE | PLATFORM | UNPORTED | DEAD |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| entered (all sessions + blind spots) | 1418 | 802 | 5 | 104 | 2 | 79 | 114 | 202 | 28 | 18 | 0 | 0 | 0 | 0 | 0 | 0 | 20 | 44 | 0 |
| of which only in not-player-reachable sessions (race3p/race4p: precondition poke, docs/080 sec. 8.2) | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| never entered, live | 246 | 70 | 2 | 8 | 0 | 17 | 16 | 36 | 13 | 49 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 27 | 0 |
| dead (evidence class of the dead functions; not counted) | 468 | 57 | 147 | 29 | 0 | 15 | 11 | 11 | 36 | 65 | 10 | 0 | 9 | 0 | 0 | 0 | 8 | 70 | 468 |
| whole inventory, live | 1664 | 872 | 7 | 112 | 2 | 96 | 130 | 238 | 41 | 67 | 0 | 0 | 0 | 0 | 0 | 0 | 28 | 71 | 468 |

HWONLY (docs/056 sec. 9, tools/port/data/hwonly.tsv): V3 872 (16 HWONLY excluded); 40 live functions have 368 branch outcomes excluded from their denominator (divide-check outcomes proven never to run, and the arms behind them; DMA-busy / PI-SI error status).

Live inventory: done (V3 + EMPTY + NOMUT + NOOUT + REPLACED, docs/056 sec. 9) 1089 of 1664; EMPTY live 7, EMPTY dead 147 (not counted). Thin V3 (report only): 136. Shadowed-registry attribution: 59 addresses, running code weaker than the batch-11 count at 0 (data/attribution.tsv).

Per feature (functions entered in the feature's session phases; "unique" = not entered by boot/title/front-end):

| feature | impact | entered | V3 | EMPTY | NOMUT | NOOUT | REPLACED | V2 | V1 | VACUOUS | UNTESTED | KFAIL | FAIL | LANE | E2E | SHIM | NATIVE | PLATFORM | UNPORTED | unique | unique below V3 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| boot | 5 | 611 | 287 | 3 | 81 | 0 | 73 | 35 | 80 | 18 | 11 | 0 | 0 | 0 | 0 | 0 | 0 | 15 | 8 | 0 | 0 |
| title | 5 | 594 | 366 | 1 | 43 | 0 | 42 | 52 | 72 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 8 | 0 | 0 |
| attract_demo | 3 | 699 | 434 | 1 | 51 | 0 | 43 | 61 | 84 | 12 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 10 | 32 | 10 |
| frontend_menus | 5 | 1139 | 675 | 5 | 89 | 2 | 48 | 94 | 151 | 25 | 11 | 0 | 0 | 0 | 0 | 0 | 0 | 10 | 29 | 94 | 39 |
| race_load | 5 | 857 | 527 | 3 | 59 | 1 | 43 | 79 | 120 | 13 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 9 | 74 | 24 |
| race_1p | 5 | 705 | 421 | 3 | 51 | 1 | 41 | 67 | 110 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 75 | 31 |
| physics_ai | 5 | 716 | 433 | 3 | 50 | 1 | 41 | 67 | 110 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 78 | 31 |
| track_world | 5 | 704 | 421 | 3 | 50 | 1 | 41 | 67 | 110 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 75 | 31 |
| hud_race | 5 | 704 | 421 | 3 | 50 | 1 | 41 | 67 | 110 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 75 | 31 |
| camera | 4 | 716 | 433 | 3 | 50 | 1 | 41 | 67 | 110 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 78 | 31 |
| pause | 4 | 625 | 372 | 3 | 50 | 1 | 39 | 64 | 89 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 60 | 21 |
| restart_quit | 4 | 944 | 565 | 3 | 66 | 2 | 46 | 83 | 144 | 15 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 7 | 11 | 120 | 51 |
| results_hiscore | 4 | 723 | 432 | 3 | 53 | 1 | 40 | 69 | 113 | 10 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 54 | 25 |
| multiplayer_2p | 4 | 734 | 441 | 3 | 53 | 1 | 41 | 68 | 116 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 89 | 37 |
| multiplayer_4p | 4 | 657 | 392 | 3 | 50 | 1 | 40 | 66 | 97 | 6 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 81 | 28 |
| controller_absent | 2 | 473 | 270 | 1 | 41 | 0 | 41 | 44 | 58 | 3 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 14 | 0 | 2 | 0 |
| practice | 3 | 570 | 333 | 3 | 41 | 1 | 40 | 60 | 85 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 44 | 16 |
| ghost_race | 3 | 744 | 447 | 3 | 53 | 1 | 41 | 67 | 118 | 9 | 3 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 114 | 45 |
| circuit | 3 | 737 | 439 | 3 | 52 | 1 | 41 | 72 | 118 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 99 | 42 |
| stunt | 4 | 665 | 400 | 2 | 54 | 1 | 41 | 60 | 95 | 9 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 61 | 18 |
| battle | 4 | 507 | 298 | 2 | 45 | 1 | 40 | 47 | 67 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 32 | 5 |
| race_options | 3 | 409 | 225 | 1 | 50 | 1 | 38 | 27 | 51 | 6 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 8 | 7 | 6 |
| ai_difficulty | 3 | 704 | 421 | 3 | 50 | 1 | 41 | 67 | 110 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 75 | 31 |
| options_menus | 3 | 491 | 270 | 1 | 56 | 1 | 42 | 33 | 69 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 8 | 32 | 20 |
| records_stats | 2 | 437 | 236 | 1 | 51 | 1 | 39 | 27 | 49 | 7 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 24 | 12 | 9 |
| pal_50hz | 2 | 384 | 212 | 1 | 50 | 1 | 38 | 26 | 48 | 6 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 8 | 4 |
| pak_save | 4 | 1003 | 586 | 3 | 75 | 2 | 50 | 88 | 140 | 17 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 19 | 19 | 97 | 50 |
| pak_errors | 2 | 652 | 381 | 1 | 64 | 1 | 46 | 45 | 72 | 17 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 15 | 8 | 1 | 0 |
| rumble | 3 | 873 | 532 | 3 | 65 | 2 | 44 | 77 | 117 | 15 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 7 | 9 | 57 | 22 |
| unlocks | 3 | 719 | 429 | 3 | 52 | 1 | 40 | 69 | 113 | 10 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 53 | 25 |
| cheats | 2 | 681 | 411 | 3 | 55 | 2 | 42 | 63 | 89 | 6 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 8 | 54 | 17 |
| credits | 2 | 699 | 434 | 1 | 51 | 0 | 43 | 61 | 84 | 12 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 10 | 32 | 10 |
| sfx_engine | 4 | 716 | 433 | 3 | 50 | 1 | 41 | 67 | 110 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 78 | 31 |
| sfx_positional | 4 | 704 | 421 | 3 | 50 | 1 | 41 | 67 | 110 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 75 | 31 |
| speech | 3 | 705 | 421 | 3 | 51 | 1 | 41 | 67 | 110 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 75 | 31 |
| music | 4 | 807 | 499 | 1 | 64 | 1 | 43 | 68 | 104 | 14 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 10 | 48 | 20 |
| slowdown_timestep | 4 | 592 | 351 | 3 | 42 | 1 | 40 | 60 | 88 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 55 | 19 |
| long_session | 3 | 581 | 344 | 3 | 41 | 1 | 39 | 59 | 87 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 48 | 18 |
| expansion_pak | 2 | 1126 | 642 | 3 | 98 | 2 | 75 | 90 | 159 | 23 | 11 | 0 | 0 | 0 | 0 | 0 | 0 | 14 | 9 | 61 | 25 |
| reset_button | 2 | 875 | 497 | 4 | 83 | 1 | 74 | 67 | 111 | 14 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 14 | 8 | 9 | 2 |

Features with no session yet (7): obstacle, battle_scoring_variants, backward_mirror, car_setup, debug_menu, web_site, languages

Top 60 gaps (entered by the real game, below V3; score = feature impact x class severity x (1 + log10(1 + calls))):

| # | score | feature | class | function | subsystem | calls | hottest phase (calls/frame) | player-reachable |
|---|---|---|---|---|---|---|---|---|
| 1 | 163.1 | frontend_menus | UNPORTED | static 0x80004D98 `huft_build` | inflate | 27297 | pakhotplug2/frontend | yes |
| 2 | 162.1 | frontend_menus | UNPORTED | static 0x800066D4 `inflate_read_bits` | inflate | 25250 | pakhotplug2/frontend | yes |
| 3 | 157.5 | pak_save | UNPORTED | static 0x80004D6C `huft_alloc` | inflate | 366091 | bootstart/pakmgr_exit | yes |
| 4 | 148.8 | frontend_menus | UNPORTED | static 0x80005464 `inflate_free_window` | inflate | 9114 | pakhotplug2/frontend | yes |
| 5 | 148.8 | frontend_menus | UNPORTED | static 0x800064D4 `inflate_block` | inflate | 9114 | pakhotplug2/frontend | yes |
| 6 | 148.7 | frontend_menus | UNPORTED | static 0x80005D44 `inflate_dynamic` | inflate | 9069 | pakhotplug2/frontend | yes |
| 7 | 131.6 | multiplayer_2p | VACUOUS | game 0x80096288 `func_80096288` | audio | 16704888 | race2p/finish | yes |
| 8 | 129.4 | frontend_menus | UNPORTED | static 0x80004D50 `inflate_flush_window` | inflate | 2059 | pakhotplug2/frontend | yes |
| 9 | 129.4 | frontend_menus | UNPORTED | static 0x80006678 `inflate_loop` | inflate | 2059 | pakhotplug2/frontend | yes |
| 10 | 119.3 | frontend_menus | UNTESTED | static 0x80004A10 `inflate_io_wait` | audio | 5939 | battle2p/frontend | yes |
| 11 | 118.5 | frontend_menus | UNPORTED | ovl1 0x8039A448 `func_8039A448` | frontend | 894 | circuit/frontend | yes |
| 12 | 111.6 | frontend_menus | VACUOUS | game 0x80092E2C `string_copy_format` | game_loop | 37925 | battle2p/frontend | yes |
| 13 | 108.3 | boot | V1 | game 0x800B65B4 `render_helper` | render | 1653549 | pakhotplug2/race_pause | yes |
| 14 | 106.5 | pak_save | UNPORTED | ovl1 0x803990D0 `func_803990D0` | frontend | 2733 | pakhotplug2/pakmgr | yes |
| 15 | 106.5 | pak_save | UNPORTED | ovl1 0x803A7918 `func_803A7918` | frontend | 2731 | pakhotplug2/pakmgr | yes |
| 16 | 106.1 | race_load | V1 | game 0x800BF45C `camera_look_at_point` | objects | 1178035 | pakhotplug/load | yes |
| 17 | 105.1 | multiplayer_2p | VACUOUS | static 0x800118C0 `func_800118C0` | audio | 368235 | race2p/race | yes |
| 18 | 105.1 | multiplayer_2p | VACUOUS | static 0x80011CD8 `func_80011CD8` | audio | 368232 | race2p/race | yes |
| 19 | 104.5 | pak_save | UNPORTED | ovl1 0x80398E70 `func_80398E70` | frontend | 2264 | pakhotplug2/pakmgr | yes |
| 20 | 104.5 | pak_save | UNPORTED | ovl1 0x803A7620 `func_803A7620` | frontend | 2261 | pakhotplug2/pakmgr | yes |
| 21 | 102.3 | frontend_menus | VACUOUS | game 0x800BA46C `audio_priority_find` | audio | 13080 | cheats/frontend2 | yes |
| 22 | 100.9 | title | V1 | static 0x8001E440 `func_8001E440` | audio | 532707 | resetbtn/race | yes |
| 23 | 99.2 | multiplayer_2p | V1 | game 0x8009C8F0 `particle_system` | track | 18659639 | race2p/race | yes |
| 24 | 99.2 | multiplayer_2p | PLATFORM | static 0x8000D10C `__osPopThread` | libultra | 18475268 | race2p/race | yes |
| 25 | 96.8 | title | PLATFORM | static 0x8000C050 `dll_remove` | libultra | 282163 | attract/title | yes |
| 26 | 96.3 | multiplayer_2p | V1 | game 0x800C3AD0 `func_800C3AD0` | track | 10654331 | race2p/race | yes |
| 27 | 96.3 | frontend_menus | V1 | game 0x800ED66C `func_800ED66C` | unknown | 262750 | stunt4p/frontend | yes |
| 28 | 94.8 | multiplayer_2p | V1 | game 0x80087A08 `object_render` | objects | 8010210 | race2p/race | yes |
| 29 | 94.0 | frontend_menus | V1 | game 0x800B61FC `audio_doppler_full` | audio | 184574 | pakhotplug/after | yes |
| 30 | 93.8 | boot | V1 | game 0x800A6BE4 `wheel_render_full` | physics | 180532 | ghost2/results | yes |
| 31 | 93.8 | frontend_menus | V1 | game 0x800EDCE8 `world_trigger_check` | game_loop | 179946 | noexp/frontend | yes |
| 32 | 93.8 | frontend_menus | V1 | game 0x800EDDC0 `attract_or_transition` | frontend | 179946 | noexp/frontend | yes |
| 33 | 93.8 | frontend_menus | V1 | game 0x800CA3B4 `playgame_state_change` | frontend | 179862 | noexp/frontend | yes |
| 34 | 93.8 | title | V1 | game 0x800ED804 `world_velocity_integrate` | physics | 179452 | attract/title | yes |
| 35 | 93.8 | title | V1 | game 0x800A04C4 `Input_ProcessGameplayPad` | render | 179396 | attract/title | yes |
| 36 | 93.6 | title | V1 | game 0x800FBC30 `countdown_handler` | race | 174894 | attract/title | yes |
| 37 | 93.6 | frontend_menus | VACUOUS | static 0x80014CFC `func_80014CFC` | audio | 4795 | noexp/frontend | yes |
| 38 | 91.9 | multiplayer_2p | V1 | game 0x800B66B0 `func_800B66B0` | unknown | 4534133 | race2p/finish | yes |
| 39 | 91.9 | multiplayer_2p | V1 | game 0x800B6788 `audio_doppler_calc` | audio | 4534133 | race2p/finish | yes |
| 40 | 91.8 | multiplayer_2p | V1 | game 0x800B71D4 `state_utility` | game_loop | 4478041 | race2p/finish | yes |
| 41 | 91.7 | multiplayer_2p | V1 | game 0x800B74A0 `dispatch_handler` | unknown | 4358589 | race2p/finish | yes |
| 42 | 91.3 | race_load | V1 | game 0x8010C2E4 `func_8010C2E4` | unknown | 121820 | pakhotplug/load | yes |
| 43 | 91.1 | multiplayer_2p | V1 | game 0x800B3FA4 `object_manager_update` | frontend | 3926821 | race2p/finish | yes |
| 44 | 90.7 | stunt | V1 | game 0x80097694 `func_80097694` | frontend | 3607719 | stunt/results | yes |
| 45 | 90.6 | multiplayer_2p | V1 | static 0x8001E0E0 `func_8001E0E0` | audio | 3546841 | race2p/race | yes |
| 46 | 90.6 | multiplayer_2p | V1 | static 0x8001E50C `func_8001E50C` | audio | 3546841 | race2p/race | yes |
| 47 | 90.2 | frontend_menus | V1 | static 0x8001A270 `func_8001A270` | audio | 103384 | pakcreate/after | yes |
| 48 | 90.2 | frontend_menus | V1 | static 0x80022874 `func_80022874` | audio | 103384 | pakcreate/after | yes |
| 49 | 88.3 | frontend_menus | V1 | game 0x800A377C `track_render_process` | modes | 77444 | noexp/frontend | yes |
| 50 | 88.3 | frontend_menus | V1 | game 0x800C813C `func_800C813C` | unknown | 77416 | noexp/frontend | yes |
| 51 | 88.2 | pak_save | UNPORTED | ovl1 0x803A7180 `func_803A7180` | frontend | 470 | bootstart/pakmgr | yes |
| 52 | 88.1 | pak_save | UNPORTED | ovl1 0x80398C3C `func_80398C3C` | frontend | 469 | bootstart/pakmgr | yes |
| 53 | 87.9 | pak_save | UNPORTED | ovl1 0x803968C0 `func_803968C0` | frontend | 458 | pakcreate/create_player | yes |
| 54 | 87.6 | stunt | V1 | game 0x800B4200 `slot_state_setup` | frontend | 1983231 | stunt/results | yes |
| 55 | 87.6 | frontend_menus | UNPORTED | ovl1 0x8039A4D4 `func_8039A4D4` | frontend | 82 | circuit/frontend | yes |
| 56 | 87.6 | frontend_menus | UNPORTED | ovl1 0x8039C140 `func_8039C140` | frontend | 82 | circuit/frontend | yes |
| 57 | 86.7 | multiplayer_2p | V1 | game 0x8008D93C `anim_state_update` | objects | 1679388 | race2p/race | yes |
| 58 | 86.5 | multiplayer_2p | V1 | game 0x80099BFC `render_display_list` | render | 1600196 | race2p/race | yes |
| 59 | 86.4 | frontend_menus | V1 | game 0x800BE7BC `race_position_update` | race | 57937 | ghost2/results | yes |
| 60 | 85.1 | frontend_menus | V1 | game 0x80094888 `audio_channel_setup` | audio | 46966 | pakhotplug/frontend2 | yes |

