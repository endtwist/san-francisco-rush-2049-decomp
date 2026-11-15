Feature inventory (tools/coverage/features.json; anchors = doc-named ROM functions: class, `+` entered / `-` not entered in any session):

| feature | impact | entry from boot | anchors | sessions/phases | status |
|---|---|---|---|---|---|
| boot: Power-on boot, threads, scheduler, resource loader | 5 | power on | 0x800020F0 V3+, 0x800FD464 V3+, 0x800CA3B4 V1+, 0x800FD238 NOMUT+, 0x800AC75C V3+, 0x80097798 V3+, 0x80097164 V3+, 0x800E7808 V3+ | */boot, */nopak_boot | reached |
| title: Title screen, PRESS START, legal/licence text | 5 | boot -> state 0x8 | 0x800FD024 V1+, 0x8038F454 V3+ | attract/title | reached |
| attract_demo: Attract mode / demo races (no input at title) | 3 | title, no input ~20 s | - | attract/attract | reached |
| frontend_menus: Front end: MAIN MENU, PLAYER n, SELECT MODE, SELECT TRACK, car select | 5 | title START -> 0x10 -> 0x20 -> 0x40 -> 0x80 -> 0x100 | 0x80390418 V3+, 0x8039842C V3+, 0x80399D10 V3+, 0x8038E5DC V3+, 0x803A1EAC V3+, 0x800A04C4 V3+, 0x803ADDA8 V3+, 0x803A6B50 V3+ | */frontend, */frontend2, */mode, */menu_after, */after | reached |
| race_load: Race loading (track/car resources, 0x80000 -> 0x200000) | 5 | car select A | 0x800FBF88 V3+ | */load, */restart_load | reached |
| race_1p: Single race, 1 player (6 tracks, 3 laps, drones, finish) | 5 | SELECT MODE SINGLE RACE -> track -> car | 0x800FBF88 V3+, 0x800D24C8 V3+, 0x800D1CE0 V3+, 0x800D2054 V3+, 0x800D2458 V3+, 0x800ECC18 V3+, 0x800D0424 V3+, 0x800E2AC4 V3+, 0x800E4B58 V3+ | race1p/race, race1p/finish | reached (TRACK 1 only; tracks 2-6 not yet scripted) |
| physics_ai: Car physics, collisions, drones (AI), respawn | 5 | any race | 0x800D0424 V3+, 0x800CF06C V3+, 0x800E23A4 V3+, 0x800E1C30 V3+, 0x800E1AA0 V3+, 0x800E15A0 V3+, 0x800E1540 V3+, 0x800E114C V3+, 0x800C6404 V3+, 0x800C6AA0 V3+, 0x800BCEE4 V3+, 0x800C5644 V3+, 0x800E2F00 V3+, 0x800E31D4 V3+, 0x800CED3C V3+, 0x800E4B58 V3+, 0x800E398C V3+, 0x800E451C V3+, 0x800E4300 V3+ | race1p/race, race4p/race | reached |
| track_world: Track render, streaming/culling, animated objects, water, collision | 5 | any race | 0x800A377C V1+, 0x8009C8F0 V3+, 0x80096734 V3+, 0x8009DC50 V3+, 0x8009DD18 V3+, 0x800C5644 V3+ | race1p/race | reached (TRACK 1) |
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
| circuit: Circuit mode (BEGINNER..EXTREME), circuit codes, circuit results | 3 | SELECT MODE CIRCUIT -> circuit select 0x4000 | 0x8039C140 V3+, 0x8039B120 V3+ | circuit/race, circuit/finish, circuit/results | partial (BEGINNER race 1 to the finish + circuit results; later races, codes not reached) |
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
| pak_save: Controller Pak: create player note, save/load records, settings, ghosts | 4 | PLAYER n -> CREATE PLAYER / SELECT PLAYER | 0x800A2D4C UNTESTED+, 0x800A377C V1+, 0x800A1A60 VACUOUS-, 0x800A1F18 V3+, 0x800A2990 V3-, 0x800CCEFC V1+ | pakcreate/pak_manager, pakcreate/create_player, pakcreate/pause_quit, pakcreate/after, bootstart/pakmgr, bootstart/pakmgr_exit | reached (CREATE PLAYER: name entry, note NRUE/5D written to the fresh pak image; then a race and quit). Loading an existing note, ghosts on pak not reached |
| pak_errors: Controller Pak error paths: none, full, damaged, wrong pak, repair | 2 | PLAYER n with no/full/corrupt pak | - | paknone/nopak_boot, paknone/pak_none, rumble/nopak_boot, pakhotplug/hotplug_menu, pakhotplug/hotplug_player | partial (no pak: boot notice NO CONTROLLER PAK DETECTED / CONTINUE WITHOUT SAVING, PLAYER 1 screen; full/damaged/wrong pak not reached) |
| rumble: Rumble Pak (detect, INSERT RUMBLE PAK NOW, rumble on impacts) | 3 | rumble pak in a controller; pause RUMBLE PAK | 0x80009F20 NOMUT+, 0x8000A194 NOMUT+, 0x800A3A44 not-in-inventory- | rumble/pak_status, rumble/pause_rumble, rumble/race | partial (rumble pak in controller 1, race with wall impacts, pause RUMBLE PAK item; INSERT RUMBLE PAK NOW banner seen in pakcreate when the pak row was switched to controller 2) |
| unlocks: Unlocks (tracks, cars, parts, circuits), CONGRATULATIONS screen, persistence | 3 | earn coins/points/places; profile load | 0x800F2A28 V3+, 0x800F7564 V3-, 0x800F7644 V3+, 0x800F6040 not-in-inventory-, 0x800F6234 not-in-inventory- | race1p/results, circuit/results, unlock/results | partial (no unlock earned) |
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
| entered (all sessions + blind spots) | 1418 | 1121 | 5 | 110 | 6 | 99 | 19 | 38 | 3 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 12 | 0 |
| of which only in not-player-reachable sessions (race3p/race4p: precondition poke, docs/080 sec. 8.2) | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| never entered, live | 246 | 165 | 2 | 23 | 1 | 25 | 3 | 9 | 1 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 12 | 0 |
| dead (evidence class of the dead functions; not counted) | 468 | 57 | 147 | 29 | 0 | 15 | 11 | 11 | 36 | 65 | 10 | 0 | 9 | 0 | 0 | 0 | 8 | 70 | 468 |
| whole inventory, live | 1664 | 1286 | 7 | 133 | 7 | 124 | 22 | 47 | 4 | 10 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 24 | 468 |

HWONLY (docs/056 sec. 9, tools/port/data/hwonly.tsv): V3 1286 (85 HWONLY excluded); 95 live functions have 696 branch outcomes excluded from their denominator (divide-check outcomes proven never to run, and the arms behind them; DMA-busy / PI-SI error status).

Live inventory: done (V3 + EMPTY + NOMUT + NOOUT + REPLACED, docs/056 sec. 9) 1557 of 1664; EMPTY live 7, EMPTY dead 147 (not counted). Thin V3 (report only): 205. Shadowed-registry attribution: 59 addresses, running code weaker than the batch-11 count at 0 (data/attribution.tsv).

Per feature (functions entered in the feature's session phases; "unique" = not entered by boot/title/front-end):

| feature | impact | entered | V3 | EMPTY | NOMUT | NOOUT | REPLACED | V2 | V1 | VACUOUS | UNTESTED | KFAIL | FAIL | LANE | E2E | SHIM | NATIVE | PLATFORM | UNPORTED | unique | unique below V3 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| boot | 5 | 611 | 399 | 3 | 86 | 4 | 88 | 7 | 11 | 3 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 0 | 0 |
| title | 5 | 594 | 479 | 1 | 45 | 1 | 44 | 6 | 9 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 0 | 0 |
| attract_demo | 3 | 699 | 569 | 1 | 54 | 1 | 45 | 7 | 10 | 2 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 32 | 1 |
| frontend_menus | 5 | 1139 | 926 | 5 | 94 | 6 | 58 | 11 | 25 | 3 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 94 | 7 |
| race_load | 5 | 857 | 710 | 3 | 62 | 3 | 45 | 7 | 15 | 2 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 74 | 3 |
| race_1p | 5 | 705 | 582 | 3 | 53 | 4 | 43 | 6 | 13 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 75 | 5 |
| physics_ai | 5 | 716 | 594 | 3 | 52 | 4 | 43 | 6 | 13 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 78 | 5 |
| track_world | 5 | 704 | 582 | 3 | 52 | 4 | 43 | 6 | 13 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 75 | 5 |
| hud_race | 5 | 704 | 582 | 3 | 52 | 4 | 43 | 6 | 13 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 75 | 5 |
| camera | 4 | 716 | 594 | 3 | 52 | 4 | 43 | 6 | 13 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 78 | 5 |
| pause | 4 | 625 | 509 | 3 | 51 | 2 | 41 | 7 | 12 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 60 | 4 |
| restart_quit | 4 | 944 | 772 | 3 | 69 | 5 | 53 | 9 | 22 | 2 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 120 | 11 |
| results_hiscore | 4 | 723 | 597 | 3 | 56 | 3 | 42 | 6 | 16 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 54 | 6 |
| multiplayer_2p | 4 | 734 | 606 | 3 | 55 | 4 | 43 | 6 | 16 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 89 | 8 |
| multiplayer_4p | 4 | 657 | 539 | 3 | 51 | 2 | 42 | 8 | 12 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 81 | 5 |
| controller_absent | 2 | 473 | 360 | 1 | 42 | 1 | 55 | 5 | 9 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 |
| practice | 3 | 570 | 466 | 3 | 42 | 2 | 42 | 5 | 10 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 44 | 1 |
| ghost_race | 3 | 744 | 614 | 3 | 55 | 4 | 43 | 8 | 15 | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 114 | 10 |
| circuit | 3 | 737 | 608 | 3 | 54 | 4 | 43 | 7 | 17 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 99 | 10 |
| stunt | 4 | 665 | 547 | 2 | 56 | 4 | 43 | 3 | 9 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 61 | 0 |
| battle | 4 | 507 | 403 | 2 | 46 | 2 | 42 | 3 | 9 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 32 | 0 |
| race_options | 3 | 409 | 293 | 1 | 52 | 2 | 40 | 3 | 10 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 7 | 5 |
| ai_difficulty | 3 | 704 | 582 | 3 | 52 | 4 | 43 | 6 | 13 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 75 | 5 |
| options_menus | 3 | 491 | 359 | 1 | 58 | 4 | 44 | 4 | 12 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 32 | 8 |
| records_stats | 2 | 437 | 322 | 1 | 53 | 2 | 41 | 3 | 6 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 12 | 1 |
| pal_50hz | 2 | 384 | 282 | 1 | 51 | 2 | 40 | 3 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 0 |
| pak_save | 4 | 1003 | 804 | 3 | 78 | 5 | 69 | 10 | 20 | 2 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 10 | 97 | 8 |
| pak_errors | 2 | 652 | 491 | 1 | 67 | 3 | 61 | 7 | 11 | 2 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 1 | 0 |
| rumble | 3 | 873 | 710 | 3 | 68 | 4 | 51 | 10 | 17 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 57 | 4 |
| unlocks | 3 | 719 | 594 | 3 | 55 | 3 | 42 | 6 | 16 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 53 | 6 |
| cheats | 2 | 681 | 551 | 3 | 57 | 3 | 44 | 5 | 10 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 54 | 1 |
| credits | 2 | 699 | 569 | 1 | 54 | 1 | 45 | 7 | 10 | 2 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 32 | 1 |
| sfx_engine | 4 | 716 | 594 | 3 | 52 | 4 | 43 | 6 | 13 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 78 | 5 |
| sfx_positional | 4 | 704 | 582 | 3 | 52 | 4 | 43 | 6 | 13 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 75 | 5 |
| speech | 3 | 705 | 582 | 3 | 53 | 4 | 43 | 6 | 13 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 75 | 5 |
| music | 4 | 807 | 658 | 1 | 67 | 4 | 45 | 8 | 12 | 2 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 48 | 4 |
| slowdown_timestep | 4 | 592 | 486 | 3 | 43 | 2 | 42 | 6 | 10 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 55 | 2 |
| long_session | 3 | 581 | 478 | 3 | 42 | 2 | 41 | 5 | 10 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 48 | 1 |
| expansion_pak | 2 | 1126 | 874 | 3 | 102 | 6 | 89 | 14 | 24 | 3 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 9 | 61 | 6 |
| reset_button | 2 | 875 | 661 | 4 | 86 | 3 | 88 | 9 | 12 | 3 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 8 | 9 | 0 |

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
| 10 | 93.8 | frontend_menus | V1 | game 0x800EDDC0 `attract_or_transition` | frontend | 179946 | noexp/frontend | yes |
| 11 | 93.8 | frontend_menus | V1 | game 0x800CA3B4 `playgame_state_change` | frontend | 179862 | noexp/frontend | yes |
| 12 | 88.3 | frontend_menus | V1 | game 0x800A377C `track_render_process` | modes | 77444 | noexp/frontend | yes |
| 13 | 88.3 | frontend_menus | V1 | game 0x800C813C `func_800C813C` | memory_res | 77416 | noexp/frontend | yes |
| 14 | 87.9 | pak_save | UNPORTED | ovl1 0x803968C0 `func_803968C0` | frontend | 458 | pakcreate/create_player | yes |
| 15 | 87.6 | stunt | V1 | game 0x800B4200 `slot_state_setup` | frontend | 1983231 | stunt/results | yes |
| 16 | 80.8 | multiplayer_2p | V1 | game 0x800E05F0 `func_800E05F0` | audio | 545254 | race2p/race | yes |
| 17 | 80.1 | title | V1 | game 0x800FD024 `debug_collision` | frontend | 21756 | attract/title | yes |
| 18 | 80.0 | title | V1 | game 0x80100B8C `func_80100B8C` | frontend | 21709 | attract/title | yes |
| 19 | 79.9 | frontend_menus | UNPORTED | static 0x80005B7C `inflate_fixed` | inflate | 45 | cheats/frontend2 | yes |
| 20 | 75.8 | multiplayer_2p | V1 | game 0x800E0050 `func_800E0050` | audio | 207834 | race2p/race | yes |
| 21 | 72.8 | multiplayer_2p | V1 | game 0x800DEF68 `mode_select_handler` | frontend | 116155 | race2p/race | yes |
| 22 | 71.2 | battle | V1 | game 0x80105EA8 `func_80105EA8` | hud | 85030 | battle2p/battle_end | yes |
| 23 | 70.1 | restart_quit | V1 | game 0x80109468 `func_80109468` | hud | 69404 | practice/pause_restart | yes |
| 24 | 64.3 | frontend_menus | V1 | game 0x800DA2C0 `func_800DA2C0` | frontend | 1936 | pakhotplug/after | yes |
| 25 | 64.3 | frontend_menus | V1 | game 0x800DB1E0 `func_800DB1E0` | frontend | 1936 | pakhotplug/after | yes |
| 26 | 64.3 | frontend_menus | V1 | game 0x8010A8D0 `func_8010A8D0` | frontend | 1935 | pakhotplug/after | yes |
| 27 | 64.3 | frontend_menus | V1 | game 0x8010AEAC `func_8010AEAC` | frontend | 1935 | pakhotplug/after | yes |
| 28 | 59.2 | multiplayer_2p | V1 | game 0x800F207C `func_800F207C` | frontend | 8546 | race2p/finish | yes |
| 29 | 59.1 | multiplayer_2p | V1 | game 0x80105480 `func_80105480` | frontend | 8345 | race2p/finish | yes |
| 30 | 54.4 | pause | V1 | game 0x8010B7FC `func_8010B7FC` | frontend | 3432 | pakhotplug2/race_pause | yes |
| 31 | 50.1 | frontend_menus | VACUOUS | static 0x8000BF00 `osAiSetFrequency` | libultra | 31 | noexp/frontend | yes |
| 32 | 49.0 | pak_save | V1 | static 0x8000F680 `__osContRamWrite` | audio | 1204 | pakcreate/create_player | yes |
| 33 | 44.2 | frontend_menus | V1 | game 0x800BB140 `audio_interrupt_handler` | audio | 88 | stunt/frontend | yes |
| 34 | 40.0 | frontend_menus | UNTESTED | game 0x800C8918 `func_800C8918` | audio | 3 | noexp/frontend | yes |
| 35 | 39.4 | multiplayer_2p | V1 | game 0x800F0674 `func_800F0674` | frontend | 189 | race2p/finish | yes |
| 36 | 37.2 | frontend_menus | V1 | game 0x800CCEFC `func_800CCEFC` | frontend | 29 | stunt4p/frontend | yes |
| 37 | 37.1 | options_menus | V1 | game 0x800D7634 `func_800D7634` | frontend | 1311 | options/audio | yes |
| 38 | 36.5 | race_load | V1 | game 0x800FD9F8 `random_float` | math | 26 | pakhotplug/load | yes |
| 39 | 34.8 | frontend_menus | V1 | ovl1 0x8038CD14 `fe_track_venue_models` | frontend | 20 | noexp/frontend | yes |
| 40 | 30.7 | multiplayer_2p | V1 | game 0x800F1210 `func_800F1210` | frontend | 35 | race2p/finish | yes |
| 41 | 28.2 | reset_button | VACUOUS | game 0x800C9334 `resource_slot_clear` | memory_res | 330 | resetbtn/reset_hard | yes |
| 42 | 28.1 | restart_quit | V1 | game 0x800FAF6C `init_state_continue` | game_loop | 21 | practice/pause_restart | yes |
| 43 | 26.3 | multiplayer_2p | V2 | static 0x8001C3CC `func_8001C3CC` | audio | 368232 | race2p/race | yes |
| 44 | 26.3 | multiplayer_2p | V2 | game 0x80098AE4 `engine_sound_sync` | audio | 368214 | race2p/race | yes |
| 45 | 26.0 | pak_save | UNTESTED | game 0x800A2D4C `track_process_main` | modes | 1 | pakcreate/create_player | yes |
| 46 | 24.4 | reset_button | VACUOUS | game 0x800C937C `resource_slots_clear_multiple` | memory_res | 110 | resetbtn/reset_hard | yes |
| 47 | 24.0 | ghost_race | UNTESTED | game 0x800CC50C `func_800CC50C` | memory_res | 3 | ghost2/name_entry | yes |
| 48 | 24.0 | frontend_menus | V1 | static 0x80011848 `func_80011848` | audio | 3 | noexp/frontend | yes |
| 49 | 24.0 | frontend_menus | V1 | static 0x80014140 `func_80014140` | audio | 3 | noexp/frontend | yes |
| 50 | 23.4 | multiplayer_2p | V1 | game 0x800F1D04 `func_800F1D04` | frontend | 8 | race2p/finish | yes |
| 51 | 23.0 | rumble | V1 | game 0x800D6160 `func_800D6160` | audio | 35 | rumble/pause_rumble | yes |
| 52 | 22.5 | frontend_menus | V2 | ovl1 0x8039E444 `fe_car_stats` | frontend | 3136 | pakcreate/mode | yes |
| 53 | 22.5 | frontend_menus | V2 | ovl1 0x8039ED20 `fe_car_tint` | frontend | 3136 | pakcreate/mode | yes |
| 54 | 19.3 | results_hiscore | V2 | game 0x800BF148 `leaderboard_update` | audio | 6614 | race1p/results | yes |
| 55 | 18.5 | pak_save | V2 | game 0x800BF024 `results_screen_update` | frontend | 4309 | bootstart/pakmgr_exit | yes |
| 56 | 17.2 | frontend_menus | V2 | game 0x800A5158 `func_800A5158` | physics | 275 | noexp/frontend | yes |
| 57 | 16.5 | reset_button | V1 | game 0x800E7038 `func_800E7038` | input | 56 | resetbtn/reset_hard | yes |
| 58 | 14.3 | frontend_menus | V2 | game 0x800B2DF8 `engine_sound_update` | audio | 71 | stunt/frontend | yes |
| 59 | 13.9 | ghost_race | V2 | game 0x800AA028 `func_800AA028` | inflate | 4221 | ghost2/name_entry | yes |
| 60 | 13.7 | ghost_race | V2 | game 0x800AA224 `func_800AA224` | inflate | 3808 | ghost2/name_entry | yes |

