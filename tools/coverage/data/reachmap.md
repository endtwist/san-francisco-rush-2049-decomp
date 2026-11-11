Feature inventory (tools/coverage/features.json; anchors = doc-named ROM functions: class, `+` entered / `-` not entered in any session):

| feature | impact | entry from boot | anchors | sessions/phases | status |
|---|---|---|---|---|---|
| boot: Power-on boot, threads, scheduler, resource loader | 5 | power on | 0x800020F0 LANE-, 0x800FD464 LANE+, 0x800CA3B4 V1+, 0x800FD238 V2+, 0x800AC75C LANE-, 0x80097798 LANE+, 0x80097164 V3+, 0x800E7808 LANE- | */boot, */nopak_boot | reached |
| title: Title screen, PRESS START, legal/licence text | 5 | boot -> state 0x8 | 0x800FD024 V1+, 0x8038F454 LANE+ | attract/title | reached |
| attract_demo: Attract mode / demo races (no input at title) | 3 | title, no input ~20 s | - | attract/attract | reached |
| frontend_menus: Front end: MAIN MENU, PLAYER n, SELECT MODE, SELECT TRACK, car select | 5 | title START -> 0x10 -> 0x20 -> 0x40 -> 0x80 -> 0x100 | 0x80390418 LANE+, 0x8039842C LANE+, 0x80399D10 LANE+, 0x8038E5DC LANE+, 0x803A1EAC LANE+, 0x800A04C4 V1+, 0x803ADDA8 LANE+, 0x803A6B50 V3+ | */frontend, */frontend2, */mode, */menu_after, */after | reached |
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

Columns: V3 / EMPTY / V2 / V1 / VACUOUS / UNTESTED / KFAIL / FAIL / LANE / E2E / SHIM / NATIVE / PLATFORM / UNPORTED (docs/079 sec. 3.3).

| session | phases |
|---|---|
| attract | attract, boot, title |
| battle2p | battle, battle_end, boot, frontend, load, pause, pause_quit |
| cheats | boot, cheat_code, cheats_screen, frontend, frontend2, load, pause_quit, race |
| circuit | boot, finish, frontend, load, race, results |
| ghost | boot, finish, frontend, load, race, results |
| options | audio, boot, frontend, options, records, video |
| pakcreate | after, boot, create_player, frontend, load, mode, pak_manager, pause_quit, race |
| paknone | boot, frontend, nopak_boot, pak_none |
| practice | boot, frontend, load, pause_quit, pause_restart, race, race_again, restart_load |
| race1p | boot, finish, frontend, load, menu_after, name_entry, pause, pause_quit, race, race_again, restart_load, results |
| race2p | boot, finish, frontend, load, race, results |
| race3p | boot, frontend, load, pause, pause_quit, race |
| race4p | boot, frontend, load, race |
| rumble | boot, frontend, load, nopak_boot, pak_status, pause_rumble, race |
| stunt | boot, frontend, load, pause, results, stunt |
| stunt4p | boot, frontend, load, pause, pause_quit, race |

**Entered by the real game in these sessions: 1343 of 2130 inventory functions.**

| set | functions | V3 | EMPTY | V2 | V1 | VACUOUS | UNTESTED | KFAIL | FAIL | LANE | E2E | SHIM | NATIVE | PLATFORM | UNPORTED |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| entered (all sessions) | 1343 | 459 | 3 | 241 | 306 | 54 | 7 | 2 | 0 | 110 | 4 | 36 | 3 | 88 | 30 |
| of which only in not-player-reachable sessions (race3p/race4p: precondition poke, docs/080 sec. 8.2) | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| never entered | 787 | 119 | 149 | 69 | 63 | 57 | 126 | 10 | 0 | 26 | 0 | 6 | 14 | 37 | 111 |
| whole inventory | 2130 | 578 | 152 | 310 | 369 | 111 | 133 | 12 | 0 | 136 | 4 | 42 | 17 | 125 | 141 |

Per feature (functions entered in the feature's session phases; "unique" = not entered by boot/title/front-end):

| feature | impact | entered | V3 | EMPTY | V2 | V1 | VACUOUS | UNTESTED | KFAIL | FAIL | LANE | E2E | SHIM | NATIVE | PLATFORM | UNPORTED | unique | unique below V3 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| boot | 5 | 569 | 146 | 2 | 87 | 130 | 35 | 2 | 0 | 0 | 45 | 2 | 33 | 2 | 82 | 3 | 0 | 0 |
| title | 5 | 594 | 252 | 1 | 93 | 118 | 27 | 1 | 0 | 0 | 31 | 3 | 25 | 3 | 38 | 2 | 0 | 0 |
| attract_demo | 3 | 699 | 294 | 1 | 119 | 139 | 32 | 1 | 0 | 0 | 37 | 4 | 27 | 3 | 39 | 3 | 34 | 18 |
| frontend_menus | 5 | 1034 | 383 | 2 | 178 | 222 | 51 | 2 | 2 | 0 | 92 | 4 | 29 | 3 | 52 | 14 | 69 | 45 |
| race_load | 5 | 778 | 310 | 2 | 142 | 184 | 32 | 1 | 2 | 0 | 33 | 3 | 26 | 3 | 38 | 2 | 59 | 41 |
| race_1p | 5 | 704 | 265 | 2 | 116 | 190 | 34 | 1 | 2 | 0 | 24 | 2 | 24 | 3 | 38 | 3 | 77 | 55 |
| physics_ai | 5 | 715 | 274 | 2 | 118 | 190 | 34 | 1 | 2 | 0 | 24 | 2 | 24 | 3 | 38 | 3 | 80 | 55 |
| track_world | 5 | 703 | 265 | 2 | 115 | 190 | 34 | 1 | 2 | 0 | 24 | 2 | 24 | 3 | 38 | 3 | 77 | 55 |
| hud_race | 5 | 703 | 265 | 2 | 115 | 190 | 34 | 1 | 2 | 0 | 24 | 2 | 24 | 3 | 38 | 3 | 77 | 55 |
| camera | 4 | 715 | 274 | 2 | 118 | 190 | 34 | 1 | 2 | 0 | 24 | 2 | 24 | 3 | 38 | 3 | 80 | 55 |
| pause | 4 | 625 | 232 | 2 | 116 | 158 | 26 | 1 | 2 | 0 | 19 | 2 | 25 | 3 | 37 | 2 | 64 | 47 |
| restart_quit | 4 | 932 | 344 | 2 | 171 | 232 | 43 | 3 | 2 | 0 | 46 | 4 | 27 | 3 | 47 | 8 | 117 | 87 |
| results_hiscore | 4 | 722 | 281 | 2 | 121 | 191 | 35 | 0 | 1 | 0 | 17 | 3 | 26 | 3 | 38 | 4 | 56 | 42 |
| multiplayer_2p | 4 | 733 | 277 | 2 | 121 | 199 | 34 | 1 | 2 | 0 | 24 | 2 | 25 | 3 | 38 | 5 | 91 | 65 |
| multiplayer_4p | 4 | 657 | 258 | 2 | 117 | 162 | 27 | 1 | 2 | 0 | 19 | 2 | 24 | 3 | 38 | 2 | 85 | 54 |
| practice | 3 | 570 | 222 | 2 | 92 | 144 | 26 | 0 | 1 | 0 | 17 | 2 | 21 | 3 | 38 | 2 | 47 | 31 |
| ghost_race | 3 | 737 | 283 | 2 | 116 | 201 | 33 | 3 | 2 | 0 | 24 | 2 | 25 | 3 | 38 | 5 | 113 | 72 |
| circuit | 3 | 736 | 275 | 2 | 122 | 203 | 34 | 1 | 2 | 0 | 24 | 2 | 25 | 3 | 38 | 5 | 101 | 72 |
| stunt | 4 | 665 | 249 | 1 | 113 | 172 | 34 | 1 | 1 | 0 | 22 | 2 | 24 | 3 | 38 | 5 | 64 | 40 |
| battle | 4 | 507 | 180 | 1 | 92 | 124 | 25 | 0 | 1 | 0 | 16 | 2 | 23 | 3 | 38 | 2 | 35 | 26 |
| race_options | 3 | 409 | 125 | 1 | 66 | 93 | 25 | 0 | 1 | 0 | 36 | 0 | 22 | 0 | 38 | 2 | 7 | 6 |
| ai_difficulty | 3 | 703 | 265 | 2 | 115 | 190 | 34 | 1 | 2 | 0 | 24 | 2 | 24 | 3 | 38 | 3 | 77 | 55 |
| options_menus | 3 | 491 | 147 | 1 | 76 | 127 | 32 | 1 | 1 | 0 | 39 | 0 | 24 | 0 | 41 | 2 | 32 | 21 |
| records_stats | 2 | 387 | 115 | 1 | 63 | 87 | 26 | 0 | 1 | 0 | 23 | 0 | 21 | 0 | 37 | 13 | 11 | 11 |
| pal_50hz | 2 | 384 | 116 | 1 | 62 | 91 | 25 | 0 | 1 | 0 | 24 | 0 | 23 | 0 | 39 | 2 | 8 | 4 |
| pak_save | 4 | 820 | 279 | 2 | 132 | 196 | 43 | 5 | 2 | 0 | 65 | 2 | 28 | 3 | 56 | 7 | 84 | 67 |
| pak_errors | 2 | 612 | 198 | 1 | 93 | 126 | 41 | 1 | 1 | 0 | 79 | 2 | 28 | 0 | 40 | 2 | 0 | 0 |
| rumble | 3 | 873 | 327 | 2 | 138 | 195 | 42 | 3 | 2 | 0 | 79 | 4 | 30 | 3 | 45 | 3 | 60 | 44 |
| unlocks | 3 | 719 | 279 | 2 | 120 | 191 | 35 | 0 | 1 | 0 | 17 | 3 | 26 | 3 | 38 | 4 | 56 | 42 |
| cheats | 2 | 681 | 267 | 2 | 118 | 156 | 28 | 0 | 2 | 0 | 39 | 2 | 23 | 3 | 39 | 2 | 57 | 37 |
| credits | 2 | 699 | 294 | 1 | 119 | 139 | 32 | 1 | 0 | 0 | 37 | 4 | 27 | 3 | 39 | 3 | 34 | 18 |
| sfx_engine | 4 | 715 | 274 | 2 | 118 | 190 | 34 | 1 | 2 | 0 | 24 | 2 | 24 | 3 | 38 | 3 | 80 | 55 |
| sfx_positional | 4 | 703 | 265 | 2 | 115 | 190 | 34 | 1 | 2 | 0 | 24 | 2 | 24 | 3 | 38 | 3 | 77 | 55 |
| speech | 3 | 704 | 265 | 2 | 116 | 190 | 34 | 1 | 2 | 0 | 24 | 2 | 24 | 3 | 38 | 3 | 77 | 55 |
| music | 4 | 807 | 323 | 1 | 141 | 179 | 40 | 1 | 1 | 0 | 45 | 4 | 27 | 3 | 39 | 3 | 50 | 28 |
| slowdown_timestep | 4 | 592 | 235 | 2 | 96 | 147 | 26 | 0 | 2 | 0 | 17 | 2 | 22 | 3 | 38 | 2 | 58 | 36 |
| long_session | 3 | 581 | 228 | 2 | 94 | 147 | 26 | 0 | 2 | 0 | 17 | 2 | 21 | 3 | 37 | 2 | 51 | 35 |

Features with no session yet (9): controller_absent, obstacle, battle_scoring_variants, backward_mirror, car_setup, debug_menu, expansion_pak, web_site, languages

Top 60 gaps (entered by the real game, below V3; score = feature impact x class severity x (1 + log10(1 + calls))):

| # | score | feature | class | function | subsystem | calls | hottest phase (calls/frame) | player-reachable |
|---|---|---|---|---|---|---|---|---|
| 1 | 167.1 | restart_quit | UNPORTED | static 0x8000E3C0 `sqrtf` | libm | 913182 | stunt4p/pause_quit | yes |
| 2 | 156.3 | multiplayer_2p | UNPORTED | static 0x8000D2B0 `bcopy` | libc | 326636 | race2p/race | yes |
| 3 | 145.8 | frontend_menus | UNPORTED | game 0x80100E58 `func_80100E58` | unknown | 7218 | pakcreate/after | yes |
| 4 | 138.5 | frontend_menus | VACUOUS | static 0x800214C8 `func_800214C8` | audio | 838208 | pakcreate/after | yes |
| 5 | 135.2 | title | VACUOUS | game 0x8010C02C `func_8010C02C` | unknown | 577192 | attract/title | yes |
| 6 | 128.6 | multiplayer_2p | VACUOUS | game 0x80096288 `func_80096288` | audio | 10919901 | race2p/finish | yes |
| 7 | 128.2 | stunt | KFAIL | game 0x800B4360 `fcvt_wrapper` | unknown | 256346 | stunt/results | yes |
| 8 | 121.1 | multiplayer_2p | KFAIL | game 0x800BE9E8 `music_tempo_adjust` | audio | 113768 | race2p/race | yes |
| 9 | 119.1 | restart_quit | E2E | game 0x800AD4C8 `race_frame_edge_near` | track | 2779782 | race1p/race_again | yes |
| 10 | 118.5 | frontend_menus | UNPORTED | ovl1 0x8039A448 `func_8039A448` | frontend | 894 | circuit/frontend | yes |
| 11 | 117.8 | multiplayer_2p | VACUOUS | static 0x80020FDC `func_80020FDC` | audio | 2319139 | race2p/race | yes |
| 12 | 117.8 | multiplayer_2p | VACUOUS | static 0x80019AD4 `func_80019AD4` | audio | 2313026 | race2p/race | yes |
| 13 | 117.8 | multiplayer_2p | VACUOUS | static 0x800214E8 `func_800214E8` | audio | 2313026 | race2p/race | yes |
| 14 | 117.8 | multiplayer_2p | VACUOUS | static 0x80021508 `func_80021508` | audio | 2313026 | race2p/race | yes |
| 15 | 117.8 | multiplayer_2p | VACUOUS | static 0x80021528 `func_80021528` | audio | 2313026 | race2p/race | yes |
| 16 | 116.2 | frontend_menus | VACUOUS | static 0x80019ED0 `func_80019ED0` | audio | 64972 | pakcreate/after | yes |
| 17 | 115.5 | frontend_menus | VACUOUS | static 0x80021028 `func_80021028` | audio | 59627 | pakcreate/after | yes |
| 18 | 113.0 | frontend_menus | UNTESTED | static 0x80004A10 `inflate_io_wait` | audio | 3306 | battle2p/frontend | yes |
| 19 | 107.2 | frontend_menus | PLATFORM | static 0x8000CEDC `__osSendInterrupt` | libultra | 1412350 | race1p/frontend | yes |
| 20 | 106.2 | frontend_menus | VACUOUS | game 0x80092E2C `string_copy_format` | game_loop | 20540 | battle2p/frontend | yes |
| 21 | 101.4 | restart_quit | UNPORTED | game 0x80101904 `func_80101904` | unknown | 1684 | battle2p/pause_quit | yes |
| 22 | 101.4 | multiplayer_2p | VACUOUS | static 0x8001D928 `func_8001D928` | audio | 218433 | race2p/race | yes |
| 23 | 101.4 | multiplayer_2p | VACUOUS | static 0x8001DC08 `func_8001DC08` | audio | 218433 | race2p/race | yes |
| 24 | 101.4 | multiplayer_2p | VACUOUS | static 0x8001DDE0 `func_8001DDE0` | audio | 218433 | race2p/race | yes |
| 25 | 101.4 | multiplayer_2p | VACUOUS | static 0x800118C0 `func_800118C0` | audio | 218417 | race2p/race | yes |
| 26 | 101.4 | multiplayer_2p | VACUOUS | static 0x80011CD8 `func_80011CD8` | audio | 218417 | race2p/race | yes |
| 27 | 101.4 | multiplayer_2p | VACUOUS | static 0x8001C3CC `func_8001C3CC` | audio | 218417 | race2p/race | yes |
| 28 | 101.4 | multiplayer_2p | VACUOUS | static 0x8001C508 `func_8001C508` | audio | 218417 | race2p/race | yes |
| 29 | 100.9 | multiplayer_2p | VACUOUS | static 0x80018448 `func_80018448` | audio | 201155 | race2p/race | yes |
| 30 | 100.9 | multiplayer_2p | VACUOUS | static 0x80018A30 `func_80018A30` | audio | 201155 | race2p/race | yes |
| 31 | 100.9 | multiplayer_2p | VACUOUS | static 0x80018AEC `func_80018AEC` | audio | 201155 | race2p/race | yes |
| 32 | 100.9 | multiplayer_2p | VACUOUS | static 0x8001BDB8 `func_8001BDB8` | audio | 201155 | race2p/race | yes |
| 33 | 100.5 | multiplayer_2p | VACUOUS | game 0x800D52CC `func_800D52CC` | input | 189665 | race2p/race | yes |
| 34 | 99.4 | multiplayer_2p | V1 | static 0x80020A04 `func_80020A04` | audio | 19290127 | race2p/race | yes |
| 35 | 99.4 | multiplayer_2p | V1 | static 0x80021150 `func_80021150` | audio | 19290127 | race2p/race | yes |
| 36 | 98.6 | frontend_menus | V1 | game 0x80095120 `validate_and_call` | game_loop | 374558 | stunt/frontend | yes |
| 37 | 98.2 | multiplayer_2p | VACUOUS | game 0x8008ABE4 `func_8008ABE4` | memory_res | 138235 | race2p/finish | yes |
| 38 | 98.0 | frontend_menus | VACUOUS | game 0x800BA46C `audio_priority_find` | audio | 7920 | cheats/frontend2 | yes |
| 39 | 97.2 | multiplayer_2p | V1 | game 0x8009C8F0 `particle_system` | track | 12552157 | race2p/race | yes |
| 40 | 96.8 | multiplayer_2p | PLATFORM | static 0x8000D0C4 `__osEnqueueThread` | libultra | 11542230 | race2p/race | yes |
| 41 | 96.7 | multiplayer_2p | PLATFORM | static 0x8000D10C `__osPopThread` | libultra | 11380350 | race2p/race | yes |
| 42 | 96.6 | multiplayer_2p | V1 | static 0x8001E688 `func_8001E688` | audio | 11173078 | race2p/race | yes |
| 43 | 95.9 | frontend_menus | PLATFORM | static 0x800084E0 `osInvalDCache` | libultra | 246497 | race1p/frontend | yes |
| 44 | 94.9 | frontend_menus | PLATFORM | static 0x80007D20 `osViSetSpecialFeatures` | libultra | 211770 | race1p/frontend | yes |
| 45 | 94.7 | title | V1 | game 0x800BDD90 `func_800BDD90` | camera | 204113 | attract/title | yes |
| 46 | 94.3 | frontend_menus | LANE | ovl1 0x8039D494 `fe_car_8039D494` | frontend | 192546 | stunt4p/frontend | yes |
| 47 | 94.2 | multiplayer_2p | PLATFORM | static 0x8000D11C `__osDispatchThread` | libultra | 7152768 | race2p/race | yes |
| 48 | 94.2 | multiplayer_2p | V1 | game 0x8008705C `func_8008705C` | render | 7019227 | race2p/race | yes |
| 49 | 94.0 | frontend_menus | LANE | static 0x80004D6C `huft_alloc` | inflate | 186154 | race1p/frontend | yes |
| 50 | 93.8 | multiplayer_2p | V1 | game 0x800C3AD0 `func_800C3AD0` | track | 6570107 | race2p/race | yes |
| 51 | 93.3 | title | PLATFORM | static 0x8000C050 `dll_remove` | libultra | 166863 | attract/title | yes |
| 52 | 93.3 | frontend_menus | V1 | game 0x800ED66C `func_800ED66C` | unknown | 165178 | stunt4p/frontend | yes |
| 53 | 93.1 | multiplayer_2p | PLATFORM | static 0x8000CFC4 `__osCleanupThread` | libultra | 5741775 | race2p/race | yes |
| 54 | 92.6 | multiplayer_2p | V1 | game 0x80087A08 `object_render` | objects | 5196765 | race2p/race | yes |
| 55 | 92.5 | multiplayer_2p | V1 | game 0x8008A148 `func_8008A148` | render | 5115282 | race2p/finish | yes |
| 56 | 92.3 | battle | E2E | game 0x800AEB54 `race_frame_human_visibility` | camera | 58939 | battle2p/battle_end | yes |
| 57 | 92.0 | multiplayer_2p | VACUOUS | game 0x8010FD1C `struct_init_and_call` | game_loop | 56276 | race2p/finish | yes |
| 58 | 91.9 | frontend_menus | VACUOUS | game 0x800A35F8 `func_800A35F8` | unknown | 3934 | stunt4p/frontend | yes |
| 59 | 91.8 | multiplayer_2p | V1 | static 0x80011D74 `func_80011D74` | audio | 4506116 | race2p/race | yes |
| 60 | 91.8 | multiplayer_2p | V1 | static 0x80012D18 `func_80012D18` | audio | 4506116 | race2p/race | yes |

