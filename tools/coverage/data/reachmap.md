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
| track_world: Track render, streaming/culling, animated objects, water, collision | 5 | any race | 0x800A377C V1+, 0x8009C8F0 V3+, 0x80096734 V3+, 0x8009DC50 V2+, 0x8009DD18 V3+, 0x800C5644 V3+ | race1p/race | reached (TRACK 1) |
| hud_race: Race HUD: speed, place, lap, clock, minimap, splits, WRONG WAY | 5 | any race | - | race1p/race | reached |
| camera: Per-player cameras (VIEW button cycles views) | 4 | race, C-buttons / VIEW | - | race1p/race, race4p/race | partial (default view only; VIEW button not pressed in any session) |
| pause: Pause menu (CONTINUE OPTIONS CONTROLS AUDIO VIDEO RUMBLE PAK RESTART QUIT) | 4 | race START | - | */pause | reached (walk + resume; sub-screens not opened) |
| restart_quit: RESTART and QUIT from pause; RACE AGAIN from results | 4 | pause -> RESTART / QUIT | - | */pause_restart, */pause_quit, */race_again | reached |
| results_hiscore: Results, best-laps table, GAME OVER menu, high-score name entry | 4 | finish a race | 0x80101D84 V2+, 0x800D1CE0 V3+ | race1p/finish, race1p/name_entry, race1p/results, race2p/results | reached |
| multiplayer_2p: 2-player split screen (controller 2) | 4 | MAIN MENU PLAYERS 2 | - | race2p/race, race2p/finish, race2p/results | reached |
| multiplayer_4p: 3-4 player split screen (controllers 3-4) | 4 | MAIN MENU PLAYERS 3 / 4 (SELECT MODE offers STUNT and BATTLE only: table 0x803B4679; track races via the precondition poke _mp_race_enable.inc) | - | race4p/race, race3p/race, race3p/pause, stunt4p/race, stunt4p/pause | reached; NOT player-reachable for the track races: 4P TRACK 1 / 3P TRACK 3 need the SELECT MODE enable poke 0x803B468E / 0x803B4695 (the shipped menu offers no 3P / 4P SINGLE RACE, docs/080 sec. 8.2); 4P STUNT 1 by input is player-reachable (stunt4p); the cov10 core stalls at the 4P track-race pause, so race4p has no pause phase |
| controller_absent: Controller removed / not attached messages | 2 | players > attached controllers, or unplug | - | pakhotplug/unplug | not-reached (needs a session with fewer pads than players) |
| practice: Practice mode | 3 | SELECT MODE PRACTICE | - | practice/race, practice/race_again | reached |
| ghost_race: Ghost race: record, play back, SAVE GHOST to Controller Pak | 3 | SELECT MODE GHOST RACE | 0x800E5D64 V3+ | ghost/race, ghost/finish, ghost/results, ghost2/race2, ghost2/finish2, ghost2/results2 | partial (record run + results; SAVE GHOST to pak and playback against a ghost not scripted) |
| circuit: Circuit mode (BEGINNER..EXTREME), circuit codes, circuit results | 3 | SELECT MODE CIRCUIT -> circuit select 0x4000 | 0x8039C140 UNPORTED+, 0x8039B120 UNPORTED+ | circuit/race, circuit/finish, circuit/results | partial (BEGINNER race 1 to the finish + circuit results; later races, codes not reached) |
| stunt: Stunt mode: tricks, wings, bonus multipliers, stunt scoring | 4 | SELECT MODE STUNT | 0x800C1B60 V3+, 0x800C2004 V3+, 0x800C220C V3+, 0x800C2430 V3+, 0x800C26C4 V3+, 0x800C2BE0 V3+ | stunt/stunt, stunt/results | reached |
| obstacle: Obstacle course (OBSTACLE 1) | 3 | SELECT MODE OBSTACLE (locked until unlocked) | - | - | not-reached (OBSTACLE locked in the 1P/2P mode rows; the cheats session turns ALL TRACKS on, which acts at the next unl_recompute in the results flow (docs/054): next step = finish a race with the cheat on, then SELECT MODE) |
| battle: Battle mode (2-4P): weapons, coins, health, battle scoring | 4 | PLAYERS 2 -> SELECT MODE BATTLE -> BATTLE 1 | 0x800FA9B4 V3+, 0x8038FCE0 V3+, 0x80390F60 V3+, 0x8038AA8C V3+, 0x80392894 V3+, 0x80392FE4 V3+ | battle2p/battle, battle2p/battle_end | reached (BATTLE 1, 2P) |
| battle_scoring_variants: Battle scoring variants (POINTS / MINUTES / NEG POINTS / DEATHS options) | 3 | battle options before the match | - | - | not-reached (defaults only) |
| race_options: Race settings: laps, drones, difficulty, handicap, deaths, fog, wind, gravity | 3 | track select / OPTIONS | - | options/options | partial (main-menu OPTIONS = HUD/display items: PLAYER ARROWS, TRACK MAP, RADAR, TIME..; LAPS/BACKWARD live on SELECT TRACK and were left at defaults) |
| backward_mirror: Backward and mirror tracks | 3 | race settings BACKWARD / MIRROR | - | - | not-reached |
| ai_difficulty: AI difficulty (NORMAL / ADVANCED / EXTREME), catch-up | 3 | race settings DIFFICULTY | - | race1p/race | partial (default difficulty) |
| car_setup: Car setup: paint (COLOR 1-3, TEAM, SHEEN), tires, rims, horn, transmission, engine, frame, wings | 3 | car select -> setup | - | - | not-reached (default car taken with A) |
| options_menus: OPTIONS / CONTROLS / AUDIO / VIDEO screens (main menu and pause) | 3 | MAIN MENU OPTIONS / AUDIO / VIDEO | 0x800CE358 V3+, 0x800CF290 V3+ | options/options, options/audio, options/video | reached (main menu; pause sub-screens not opened) |
| records_stats: RECORDS / STATISTICS screens | 2 | MAIN MENU RECORDS | 0x803AC54C UNPORTED- | options/records, totals/totals | reached (two pages) |
| pal_50hz: PAL FREQUENCY 50/60 Hz option (TESTING 60HZ FREQUENCY...) | 2 | VIDEO -> PAL FREQUENCY | 0x80001DFC V3+, 0x800E5D64 V3+ | options/video | partial (VIDEO screen walked with A/right; the 50 Hz switch itself is not confirmed) |
| pak_save: Controller Pak: create player note, save/load records, settings, ghosts | 4 | PLAYER n -> CREATE PLAYER / SELECT PLAYER | 0x800A2D4C UNTESTED+, 0x800A377C V1+, 0x800A1A60 VACUOUS-, 0x800A1F18 VACUOUS+, 0x800A2990 V3-, 0x800CCEFC V1+ | pakcreate/pak_manager, pakcreate/create_player, pakcreate/pause_quit, pakcreate/after, bootstart/pakmgr, bootstart/pakmgr_exit | reached (CREATE PLAYER: name entry, note NRUE/5D written to the fresh pak image; then a race and quit). Loading an existing note, ghosts on pak not reached |
| pak_errors: Controller Pak error paths: none, full, damaged, wrong pak, repair | 2 | PLAYER n with no/full/corrupt pak | - | paknone/nopak_boot, paknone/pak_none, rumble/nopak_boot, pakhotplug/hotplug_menu, pakhotplug/hotplug_player | partial (no pak: boot notice NO CONTROLLER PAK DETECTED / CONTINUE WITHOUT SAVING, PLAYER 1 screen; full/damaged/wrong pak not reached) |
| rumble: Rumble Pak (detect, INSERT RUMBLE PAK NOW, rumble on impacts) | 3 | rumble pak in a controller; pause RUMBLE PAK | 0x80009F20 NOMUT+, 0x8000A194 NOMUT+, 0x800A3A44 not-in-inventory- | rumble/pak_status, rumble/pause_rumble, rumble/race | partial (rumble pak in controller 1, race with wall impacts, pause RUMBLE PAK item; INSERT RUMBLE PAK NOW banner seen in pakcreate when the pak row was switched to controller 2) |
| unlocks: Unlocks (tracks, cars, parts, circuits), CONGRATULATIONS screen, persistence | 3 | earn coins/points/places; profile load | 0x800F2A28 V1+, 0x800F7564 V3-, 0x800F7644 V3+, 0x800F6040 not-in-inventory-, 0x800F6234 not-in-inventory- | race1p/results, circuit/results, unlock/results | partial (no unlock earned) |
| cheats: Cheat codes (button codes at the main menu, CHEATS screen 0x2000) | 2 | MAIN MENU code entry | 0x8038F648 V3+, 0x8039C910 V3+ | cheats/cheat_code, cheats/cheats_screen, cheats/race | reached (main-menu code, CHEATS screen, codes 0/3/5/15/20 set; race with CAR COLLISIONS OFF, UPSIDE-DOWN, SUPER SPEED, FOG COLOR) |
| debug_menu: Debug menu / PATH EDITOR (developer items of MAIN MENU) | 1 | MAIN MENU items 7/8 when enabled | - | - | not-reached |
| credits: Credits screen / scroll | 2 | complete circuits (route unknown) | 0x800D6698 V1+, 0x800D67C0 V3- | attract/attract | partial (the attract cycle shows the PROGRAMMERS.. credit pages over the demo races, dumps/cov10 paknone shots; the end-of-circuit credits roll is not reached) |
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
| entered (all sessions + blind spots) | 1418 | 905 | 5 | 107 | 3 | 99 | 88 | 133 | 19 | 16 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 43 | 0 |
| of which only in not-player-reachable sessions (race3p/race4p: precondition poke, docs/080 sec. 8.2) | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| never entered, live | 246 | 108 | 2 | 12 | 1 | 25 | 11 | 15 | 7 | 49 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 16 | 0 |
| dead (evidence class of the dead functions; not counted) | 468 | 57 | 147 | 29 | 0 | 15 | 11 | 11 | 36 | 65 | 10 | 0 | 9 | 0 | 0 | 0 | 8 | 70 | 468 |
| whole inventory, live | 1664 | 1013 | 7 | 119 | 4 | 124 | 99 | 148 | 26 | 65 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 59 | 468 |

HWONLY (docs/056 sec. 9, tools/port/data/hwonly.tsv): V3 1013 (31 HWONLY excluded); 58 live functions have 490 branch outcomes excluded from their denominator (divide-check outcomes proven never to run, and the arms behind them; DMA-busy / PI-SI error status).

Live inventory: done (V3 + EMPTY + NOMUT + NOOUT + REPLACED, docs/056 sec. 9) 1267 of 1664; EMPTY live 7, EMPTY dead 147 (not counted). Thin V3 (report only): 158. Shadowed-registry attribution: 59 addresses, running code weaker than the batch-11 count at 0 (data/attribution.tsv).

Per feature (functions entered in the feature's session phases; "unique" = not entered by boot/title/front-end):

| feature | impact | entered | V3 | EMPTY | NOMUT | NOOUT | REPLACED | V2 | V1 | VACUOUS | UNTESTED | KFAIL | FAIL | LANE | E2E | SHIM | NATIVE | PLATFORM | UNPORTED | unique | unique below V3 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| boot | 5 | 611 | 320 | 3 | 83 | 1 | 88 | 32 | 50 | 15 | 11 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 0 | 0 |
| title | 5 | 594 | 413 | 1 | 44 | 1 | 44 | 37 | 39 | 6 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 0 | 0 |
| attract_demo | 3 | 699 | 492 | 1 | 53 | 1 | 45 | 45 | 43 | 9 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 32 | 6 |
| frontend_menus | 5 | 1139 | 757 | 5 | 91 | 3 | 58 | 73 | 96 | 18 | 11 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 27 | 94 | 28 |
| race_load | 5 | 857 | 598 | 3 | 61 | 2 | 45 | 61 | 67 | 10 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 74 | 16 |
| race_1p | 5 | 705 | 474 | 3 | 52 | 2 | 43 | 52 | 71 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 75 | 25 |
| physics_ai | 5 | 716 | 486 | 3 | 51 | 2 | 43 | 52 | 71 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 78 | 25 |
| track_world | 5 | 704 | 474 | 3 | 51 | 2 | 43 | 52 | 71 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 75 | 25 |
| hud_race | 5 | 704 | 474 | 3 | 51 | 2 | 43 | 52 | 71 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 75 | 25 |
| camera | 4 | 716 | 486 | 3 | 51 | 2 | 43 | 52 | 71 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 78 | 25 |
| pause | 4 | 625 | 422 | 3 | 50 | 2 | 41 | 49 | 54 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 60 | 15 |
| restart_quit | 4 | 944 | 636 | 3 | 68 | 3 | 53 | 65 | 92 | 12 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 10 | 120 | 41 |
| results_hiscore | 4 | 723 | 490 | 3 | 55 | 2 | 42 | 52 | 72 | 7 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 54 | 21 |
| multiplayer_2p | 4 | 734 | 495 | 3 | 54 | 2 | 43 | 53 | 76 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 89 | 30 |
| multiplayer_4p | 4 | 657 | 446 | 3 | 50 | 2 | 42 | 51 | 58 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 81 | 20 |
| controller_absent | 2 | 473 | 308 | 1 | 41 | 1 | 55 | 32 | 32 | 2 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 |
| practice | 3 | 570 | 382 | 3 | 41 | 2 | 42 | 47 | 49 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 44 | 11 |
| ghost_race | 3 | 744 | 500 | 3 | 54 | 2 | 43 | 53 | 79 | 7 | 3 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 114 | 37 |
| circuit | 3 | 737 | 495 | 3 | 53 | 2 | 43 | 55 | 78 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 99 | 33 |
| stunt | 4 | 665 | 448 | 2 | 55 | 2 | 43 | 47 | 59 | 8 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 61 | 13 |
| battle | 4 | 507 | 333 | 2 | 45 | 2 | 42 | 39 | 40 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 32 | 4 |
| race_options | 3 | 409 | 252 | 1 | 51 | 2 | 40 | 19 | 31 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 7 | 5 |
| ai_difficulty | 3 | 704 | 474 | 3 | 51 | 2 | 43 | 52 | 71 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 75 | 25 |
| options_menus | 3 | 491 | 299 | 1 | 57 | 2 | 44 | 26 | 46 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 32 | 18 |
| records_stats | 2 | 437 | 265 | 1 | 52 | 2 | 41 | 20 | 27 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 24 | 12 | 8 |
| pal_50hz | 2 | 384 | 238 | 1 | 50 | 2 | 40 | 19 | 29 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 4 |
| pak_save | 4 | 1003 | 666 | 3 | 77 | 3 | 69 | 65 | 86 | 12 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 18 | 97 | 38 |
| pak_errors | 2 | 652 | 426 | 1 | 66 | 2 | 61 | 35 | 41 | 10 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 1 | 0 |
| rumble | 3 | 873 | 598 | 3 | 67 | 3 | 51 | 62 | 70 | 8 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 57 | 17 |
| unlocks | 3 | 719 | 487 | 3 | 54 | 2 | 42 | 52 | 72 | 7 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 53 | 21 |
| cheats | 2 | 681 | 462 | 3 | 56 | 3 | 44 | 49 | 51 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 54 | 12 |
| credits | 2 | 699 | 492 | 1 | 53 | 1 | 45 | 45 | 43 | 9 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 32 | 6 |
| sfx_engine | 4 | 716 | 486 | 3 | 51 | 2 | 43 | 52 | 71 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 78 | 25 |
| sfx_positional | 4 | 704 | 474 | 3 | 51 | 2 | 43 | 52 | 71 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 75 | 25 |
| speech | 3 | 705 | 474 | 3 | 52 | 2 | 43 | 52 | 71 | 7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 75 | 25 |
| music | 4 | 807 | 562 | 1 | 66 | 2 | 45 | 53 | 57 | 11 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 48 | 15 |
| slowdown_timestep | 4 | 592 | 400 | 3 | 42 | 2 | 42 | 48 | 51 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 55 | 14 |
| long_session | 3 | 581 | 392 | 3 | 41 | 2 | 41 | 47 | 51 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 48 | 13 |
| expansion_pak | 2 | 1126 | 723 | 3 | 99 | 3 | 89 | 72 | 100 | 17 | 11 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 61 | 21 |
| reset_button | 2 | 875 | 559 | 4 | 85 | 2 | 88 | 53 | 63 | 11 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 9 | 2 |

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
| 7 | 129.4 | frontend_menus | UNPORTED | static 0x80004D50 `inflate_flush_window` | inflate | 2059 | pakhotplug2/frontend | yes |
| 8 | 129.4 | frontend_menus | UNPORTED | static 0x80006678 `inflate_loop` | inflate | 2059 | pakhotplug2/frontend | yes |
| 9 | 119.3 | frontend_menus | UNTESTED | static 0x80004A10 `inflate_io_wait` | audio | 5939 | battle2p/frontend | yes |
| 10 | 118.5 | frontend_menus | UNPORTED | ovl1 0x8039A448 `func_8039A448` | frontend | 894 | circuit/frontend | yes |
| 11 | 111.6 | frontend_menus | VACUOUS | game 0x80092E2C `string_copy_format` | game_loop | 37925 | battle2p/frontend | yes |
| 12 | 106.5 | pak_save | UNPORTED | ovl1 0x803990D0 `func_803990D0` | frontend | 2733 | pakhotplug2/pakmgr | yes |
| 13 | 106.5 | pak_save | UNPORTED | ovl1 0x803A7918 `func_803A7918` | frontend | 2731 | pakhotplug2/pakmgr | yes |
| 14 | 105.1 | multiplayer_2p | VACUOUS | static 0x800118C0 `func_800118C0` | audio | 368235 | race2p/race | yes |
| 15 | 105.1 | multiplayer_2p | VACUOUS | static 0x80011CD8 `func_80011CD8` | audio | 368232 | race2p/race | yes |
| 16 | 104.5 | pak_save | UNPORTED | ovl1 0x80398E70 `func_80398E70` | frontend | 2264 | pakhotplug2/pakmgr | yes |
| 17 | 104.5 | pak_save | UNPORTED | ovl1 0x803A7620 `func_803A7620` | frontend | 2261 | pakhotplug2/pakmgr | yes |
| 18 | 102.3 | frontend_menus | VACUOUS | game 0x800BA46C `audio_priority_find` | audio | 13080 | cheats/frontend2 | yes |
| 19 | 100.9 | title | V1 | static 0x8001E440 `func_8001E440` | audio | 532707 | resetbtn/race | yes |
| 20 | 96.3 | multiplayer_2p | V1 | game 0x800C3AD0 `func_800C3AD0` | track | 10654331 | race2p/race | yes |
| 21 | 94.8 | multiplayer_2p | V1 | game 0x80087A08 `object_render` | objects | 8010210 | race2p/race | yes |
| 22 | 94.0 | frontend_menus | V1 | game 0x800B61FC `audio_doppler_full` | audio | 184574 | pakhotplug/after | yes |
| 23 | 93.8 | boot | V1 | game 0x800A6BE4 `wheel_render_full` | physics | 180532 | ghost2/results | yes |
| 24 | 93.8 | frontend_menus | V1 | game 0x800EDDC0 `attract_or_transition` | frontend | 179946 | noexp/frontend | yes |
| 25 | 93.8 | frontend_menus | V1 | game 0x800CA3B4 `playgame_state_change` | frontend | 179862 | noexp/frontend | yes |
| 26 | 93.8 | title | V1 | game 0x800ED804 `world_velocity_integrate` | physics | 179452 | attract/title | yes |
| 27 | 93.8 | title | V1 | game 0x800A04C4 `Input_ProcessGameplayPad` | render | 179396 | attract/title | yes |
| 28 | 93.6 | frontend_menus | VACUOUS | static 0x80014CFC `func_80014CFC` | audio | 4795 | noexp/frontend | yes |
| 29 | 91.9 | multiplayer_2p | V1 | game 0x800B6788 `audio_doppler_calc` | audio | 4534133 | race2p/finish | yes |
| 30 | 90.6 | multiplayer_2p | V1 | static 0x8001E0E0 `func_8001E0E0` | audio | 3546841 | race2p/race | yes |
| 31 | 90.6 | multiplayer_2p | V1 | static 0x8001E50C `func_8001E50C` | audio | 3546841 | race2p/race | yes |
| 32 | 90.2 | frontend_menus | V1 | static 0x8001A270 `func_8001A270` | audio | 103384 | pakcreate/after | yes |
| 33 | 90.2 | frontend_menus | V1 | static 0x80022874 `func_80022874` | audio | 103384 | pakcreate/after | yes |
| 34 | 88.3 | frontend_menus | V1 | game 0x800A377C `track_render_process` | modes | 77444 | noexp/frontend | yes |
| 35 | 88.3 | frontend_menus | V1 | game 0x800C813C `func_800C813C` | memory_res | 77416 | noexp/frontend | yes |
| 36 | 88.2 | pak_save | UNPORTED | ovl1 0x803A7180 `func_803A7180` | frontend | 470 | bootstart/pakmgr | yes |
| 37 | 88.1 | pak_save | UNPORTED | ovl1 0x80398C3C `func_80398C3C` | frontend | 469 | bootstart/pakmgr | yes |
| 38 | 87.9 | pak_save | UNPORTED | ovl1 0x803968C0 `func_803968C0` | frontend | 458 | pakcreate/create_player | yes |
| 39 | 87.6 | stunt | V1 | game 0x800B4200 `slot_state_setup` | frontend | 1983231 | stunt/results | yes |
| 40 | 87.6 | frontend_menus | UNPORTED | ovl1 0x8039A4D4 `func_8039A4D4` | frontend | 82 | circuit/frontend | yes |
| 41 | 87.6 | frontend_menus | UNPORTED | ovl1 0x8039C140 `func_8039C140` | frontend | 82 | circuit/frontend | yes |
| 42 | 86.5 | multiplayer_2p | V1 | game 0x80099BFC `render_display_list` | render | 1600196 | race2p/race | yes |
| 43 | 85.1 | frontend_menus | V1 | game 0x80094888 `audio_channel_setup` | audio | 46966 | pakhotplug/frontend2 | yes |
| 44 | 82.8 | title | V1 | game 0x800BE078 `camera_auto_follow` | camera | 32998 | attract/title | yes |
| 45 | 81.6 | pak_save | UNTESTED | static 0x8000F680 `__osContRamWrite` | audio | 1204 | pakcreate/create_player | yes |
| 46 | 81.0 | multiplayer_2p | V1 | game 0x800E56F8 `func_800E56F8` | race | 559039 | race2p/race | yes |
| 47 | 80.9 | restart_quit | V1 | game 0x80109A60 `func_80109A60` | hud | 555232 | practice/pause_restart | yes |
| 48 | 80.8 | multiplayer_2p | V1 | game 0x800E05F0 `func_800E05F0` | audio | 545254 | race2p/race | yes |
| 49 | 80.4 | frontend_menus | VACUOUS | static 0x80014D08 `func_80014D08` | audio | 1045 | noexp/frontend | yes |
| 50 | 80.4 | multiplayer_2p | V1 | game 0x80108F40 `func_80108F40` | hud | 498520 | race2p/race | yes |
| 51 | 80.3 | boot | V1 | static 0x8002321C `func_8002321C` | audio | 22596 | unlock/cheats_screen | yes |
| 52 | 80.3 | boot | V1 | static 0x800233B0 `func_800233B0` | audio | 22576 | unlock/cheats_screen | yes |
| 53 | 80.1 | title | V1 | game 0x800FD024 `debug_collision` | frontend | 21756 | attract/title | yes |
| 54 | 79.9 | frontend_menus | UNPORTED | static 0x80005B7C `inflate_fixed` | inflate | 45 | cheats/frontend2 | yes |
| 55 | 79.5 | multiplayer_2p | V1 | game 0x800B0180 `cpak_read` | modes | 419565 | race2p/race | yes |
| 56 | 79.0 | restart_quit | V1 | game 0x800953CC `audio_fade_control` | audio | 385274 | race1p/race_again | yes |
| 57 | 78.8 | multiplayer_2p | V1 | static 0x8001DDE0 `func_8001DDE0` | audio | 368263 | race2p/race | yes |
| 58 | 78.7 | multiplayer_2p | V1 | game 0x80106D94 `func_80106D94` | hud | 358516 | race2p/race | yes |
| 59 | 78.6 | multiplayer_2p | V1 | static 0x8001B154 `func_8001B154` | audio | 352379 | race2p/race | yes |
| 60 | 78.2 | multiplayer_2p | V1 | static 0x80017D38 `func_80017D38` | audio | 325472 | race2p/race | yes |

