Feature inventory (tools/coverage/features.json; anchors = doc-named ROM functions: class, `+` entered / `-` not entered in any session):

| feature | impact | entry from boot | anchors | sessions/phases | status |
|---|---|---|---|---|---|
| boot: Power-on boot, threads, scheduler, resource loader | 5 | power on | 0x800020F0 LANE-, 0x800FD464 LANE+, 0x800CA3B4 V1+, 0x800FD238 V1+, 0x800AC75C LANE-, 0x80097798 LANE+, 0x80097164 V3+, 0x800E7808 LANE- | */boot, */nopak_boot | reached |
| title: Title screen, PRESS START, legal/licence text | 5 | boot -> state 0x8 | 0x800FD024 V1+, 0x8038F454 LANE+ | attract/title | reached |
| attract_demo: Attract mode / demo races (no input at title) | 3 | title, no input ~20 s | - | attract/attract | reached |
| frontend_menus: Front end: MAIN MENU, PLAYER n, SELECT MODE, SELECT TRACK, car select | 5 | title START -> 0x10 -> 0x20 -> 0x40 -> 0x80 -> 0x100 | 0x80390418 LANE+, 0x8039842C LANE+, 0x80399D10 LANE+, 0x8038E5DC LANE+, 0x803A1EAC LANE+, 0x800A04C4 V1+, 0x803ADDA8 LANE+, 0x803A6B50 LANE+ | */frontend, */frontend2, */mode, */menu_after, */after | reached |
| race_load: Race loading (track/car resources, 0x80000 -> 0x200000) | 5 | car select A | 0x800FBF88 V3+ | */load, */restart_load | reached |
| race_1p: Single race, 1 player (6 tracks, 3 laps, drones, finish) | 5 | SELECT MODE SINGLE RACE -> track -> car | 0x800FBF88 V3+, 0x800D24C8 V3+, 0x800D1CE0 V3+, 0x800D2054 V3+, 0x800D2458 V3+, 0x800ECC18 V3+, 0x800D0424 V3+, 0x800E2AC4 V3+, 0x800E4B58 V3+ | race1p/race, race1p/finish | reached (TRACK 1 only; tracks 2-6 not yet scripted) |
| physics_ai: Car physics, collisions, drones (AI), respawn | 5 | any race | 0x800D0424 V3+, 0x800CF06C V3+, 0x800E23A4 V3+, 0x800E1C30 V3+, 0x800E1AA0 V3+, 0x800E15A0 V3+, 0x800E1540 V3+, 0x800E114C V3+, 0x800C6404 V3+, 0x800C6AA0 V3+, 0x800BCEE4 V3+, 0x800C5644 V3+, 0x800E2F00 V3+, 0x800E31D4 V3+, 0x800CED3C V3+, 0x800E4B58 V3+, 0x800E398C V3+, 0x800E451C V3+, 0x800E4300 V3+ | race1p/race, race4p/race | reached |
| track_world: Track render, streaming/culling, animated objects, water, collision | 5 | any race | 0x800A377C V1+, 0x8009C8F0 V1+, 0x80096734 V1+, 0x8009DC50 VACUOUS+, 0x8009DD18 VACUOUS+, 0x800C5644 V3+ | race1p/race | reached (TRACK 1) |
| hud_race: Race HUD: speed, place, lap, clock, minimap, splits, WRONG WAY | 5 | any race | - | race1p/race | reached |
| camera: Per-player cameras (VIEW button cycles views) | 4 | race, C-buttons / VIEW | - | race1p/race, race4p/race | partial (default view only; VIEW button not pressed in any session) |
| pause: Pause menu (CONTINUE OPTIONS CONTROLS AUDIO VIDEO RUMBLE PAK RESTART QUIT) | 4 | race START | - | */pause | reached (walk + resume; sub-screens not opened) |
| restart_quit: RESTART and QUIT from pause; RACE AGAIN from results | 4 | pause -> RESTART / QUIT | - | */pause_restart, */pause_quit, */race_again | reached |
| results_hiscore: Results, best-laps table, GAME OVER menu, high-score name entry | 4 | finish a race | 0x80101D84 V1+, 0x800D1CE0 V3+ | race1p/finish, race1p/name_entry, race1p/results, race2p/results | reached |
| multiplayer_2p: 2-player split screen (controller 2) | 4 | MAIN MENU PLAYERS 2 | - | race2p/race, race2p/finish, race2p/results | reached |
| multiplayer_4p: 3-4 player split screen (controllers 3-4) | 4 | MAIN MENU PLAYERS 4 | - | race4p/race, race4p/pause | reached (4P; 3P not scripted) |
| controller_absent: Controller removed / not attached messages | 2 | players > attached controllers, or unplug | - | - | not-reached (needs a session with fewer pads than players) |
| practice: Practice mode | 3 | SELECT MODE PRACTICE | - | practice/race, practice/race_again | reached |
| ghost_race: Ghost race: record, play back, SAVE GHOST to Controller Pak | 3 | SELECT MODE GHOST RACE | 0x800E5D64 V3+ | ghost/race, ghost/finish, ghost/results | partial (record run + results; SAVE GHOST to pak and playback against a ghost not scripted) |
| circuit: Circuit mode (BEGINNER..EXTREME), circuit codes, circuit results | 3 | SELECT MODE CIRCUIT -> circuit select 0x4000 | 0x8039C140 UNPORTED+, 0x8039B120 LANE+ | circuit/race, circuit/finish, circuit/results | partial (BEGINNER race 1 to the finish + circuit results; later races, codes not reached) |
| stunt: Stunt mode: tricks, wings, bonus multipliers, stunt scoring | 4 | SELECT MODE STUNT | 0x800C1B60 V1+, 0x800C2004 V2+, 0x800C220C V1+, 0x800C2430 V1+, 0x800C26C4 V2+, 0x800C2BE0 V3+ | stunt/stunt, stunt/results | reached |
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
| pak_save: Controller Pak: create player note, save/load records, settings, ghosts | 4 | PLAYER n -> CREATE PLAYER / SELECT PLAYER | 0x800A2D4C UNTESTED+, 0x800A377C V1+, 0x800A1A60 VACUOUS-, 0x800A1F18 UNTESTED+, 0x800A2990 UNPORTED-, 0x800CCEFC VACUOUS+ | pakcreate/pak_manager, pakcreate/create_player, pakcreate/pause_quit, pakcreate/after | reached (CREATE PLAYER: name entry, note NRUE/5D written to the fresh pak image; then a race and quit). Loading an existing note, ghosts on pak not reached |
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

Columns: V3 / V2 / V1 / VACUOUS / UNTESTED / KFAIL / FAIL / LANE / E2E / SHIM / NATIVE / PLATFORM / UNPORTED (docs/079 sec. 3.3).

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
| race4p | boot, frontend, load, pause, pause_quit, race |
| rumble | boot, frontend, load, nopak_boot, pak_status, pause_rumble, race |
| stunt | boot, frontend, load, pause, results, stunt |

**Entered by the real game in these sessions: 1342 of 2130 inventory functions.**

| set | functions | V3 | V2 | V1 | VACUOUS | UNTESTED | KFAIL | FAIL | LANE | E2E | SHIM | NATIVE | PLATFORM | UNPORTED |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| entered (all sessions) | 1342 | 333 | 193 | 380 | 130 | 8 | 3 | 0 | 95 | 3 | 36 | 3 | 88 | 70 |
| never entered | 788 | 116 | 67 | 62 | 209 | 127 | 10 | 0 | 23 | 0 | 6 | 14 | 37 | 117 |
| whole inventory | 2130 | 449 | 260 | 442 | 339 | 135 | 13 | 0 | 118 | 3 | 42 | 17 | 125 | 187 |

Per feature (functions entered in the feature's session phases; "unique" = not entered by boot/title/front-end):

| feature | impact | entered | V3 | V2 | V1 | VACUOUS | UNTESTED | KFAIL | FAIL | LANE | E2E | SHIM | NATIVE | PLATFORM | UNPORTED | unique | unique below V3 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| boot | 5 | 569 | 102 | 65 | 154 | 79 | 2 | 0 | 0 | 45 | 2 | 33 | 2 | 82 | 3 | 0 | 0 |
| title | 5 | 594 | 198 | 77 | 148 | 64 | 1 | 1 | 0 | 35 | 2 | 25 | 3 | 38 | 2 | 0 | 0 |
| attract_demo | 3 | 699 | 234 | 95 | 181 | 71 | 1 | 1 | 0 | 41 | 3 | 27 | 3 | 39 | 3 | 34 | 20 |
| frontend_menus | 5 | 1034 | 282 | 140 | 277 | 115 | 3 | 3 | 0 | 77 | 3 | 29 | 3 | 52 | 50 | 69 | 51 |
| race_load | 5 | 772 | 234 | 108 | 229 | 88 | 1 | 3 | 0 | 37 | 2 | 26 | 3 | 38 | 3 | 53 | 42 |
| race_1p | 5 | 704 | 199 | 87 | 233 | 84 | 1 | 3 | 0 | 28 | 1 | 24 | 3 | 38 | 3 | 77 | 61 |
| physics_ai | 5 | 729 | 208 | 94 | 238 | 87 | 1 | 3 | 0 | 28 | 1 | 24 | 3 | 38 | 4 | 87 | 68 |
| track_world | 5 | 703 | 199 | 86 | 233 | 84 | 1 | 3 | 0 | 28 | 1 | 24 | 3 | 38 | 3 | 77 | 61 |
| hud_race | 5 | 703 | 199 | 86 | 233 | 84 | 1 | 3 | 0 | 28 | 1 | 24 | 3 | 38 | 3 | 77 | 61 |
| camera | 4 | 729 | 208 | 94 | 238 | 87 | 1 | 3 | 0 | 28 | 1 | 24 | 3 | 38 | 4 | 87 | 68 |
| pause | 4 | 623 | 176 | 84 | 197 | 70 | 1 | 3 | 0 | 23 | 1 | 25 | 3 | 37 | 3 | 67 | 53 |
| restart_quit | 4 | 872 | 249 | 123 | 278 | 97 | 4 | 3 | 0 | 31 | 3 | 26 | 3 | 46 | 9 | 114 | 98 |
| results_hiscore | 4 | 722 | 215 | 91 | 233 | 87 | 0 | 1 | 0 | 22 | 2 | 26 | 3 | 38 | 4 | 56 | 49 |
| multiplayer_2p | 4 | 733 | 207 | 90 | 244 | 87 | 1 | 3 | 0 | 28 | 1 | 25 | 3 | 38 | 6 | 91 | 74 |
| multiplayer_4p | 4 | 579 | 171 | 75 | 174 | 69 | 1 | 2 | 0 | 18 | 1 | 24 | 3 | 38 | 3 | 45 | 32 |
| practice | 3 | 570 | 169 | 69 | 176 | 69 | 0 | 2 | 0 | 20 | 1 | 21 | 3 | 38 | 2 | 47 | 34 |
| ghost_race | 3 | 737 | 209 | 87 | 249 | 86 | 3 | 3 | 0 | 28 | 1 | 25 | 3 | 38 | 5 | 113 | 86 |
| circuit | 3 | 736 | 206 | 93 | 246 | 87 | 1 | 3 | 0 | 28 | 1 | 25 | 3 | 38 | 5 | 101 | 81 |
| stunt | 4 | 665 | 186 | 88 | 211 | 84 | 1 | 2 | 0 | 22 | 1 | 24 | 3 | 38 | 5 | 64 | 48 |
| battle | 4 | 507 | 136 | 72 | 149 | 64 | 0 | 2 | 0 | 16 | 1 | 23 | 3 | 38 | 3 | 35 | 28 |
| race_options | 3 | 409 | 89 | 51 | 115 | 55 | 0 | 1 | 0 | 36 | 0 | 22 | 0 | 38 | 2 | 7 | 7 |
| ai_difficulty | 3 | 703 | 199 | 86 | 233 | 84 | 1 | 3 | 0 | 28 | 1 | 24 | 3 | 38 | 3 | 77 | 61 |
| options_menus | 3 | 491 | 100 | 60 | 150 | 71 | 1 | 1 | 0 | 39 | 0 | 24 | 0 | 41 | 4 | 32 | 27 |
| records_stats | 2 | 387 | 83 | 46 | 106 | 57 | 0 | 1 | 0 | 23 | 0 | 21 | 0 | 37 | 13 | 11 | 11 |
| pal_50hz | 2 | 384 | 83 | 46 | 110 | 54 | 0 | 1 | 0 | 24 | 0 | 23 | 0 | 39 | 4 | 8 | 7 |
| pak_save | 4 | 820 | 200 | 99 | 235 | 104 | 6 | 2 | 0 | 63 | 1 | 28 | 3 | 56 | 23 | 84 | 77 |
| pak_errors | 2 | 612 | 130 | 68 | 155 | 90 | 1 | 1 | 0 | 61 | 2 | 28 | 0 | 40 | 36 | 0 | 0 |
| rumble | 3 | 873 | 242 | 103 | 241 | 99 | 3 | 3 | 0 | 64 | 3 | 30 | 3 | 45 | 37 | 60 | 47 |
| unlocks | 3 | 719 | 213 | 90 | 233 | 87 | 0 | 1 | 0 | 22 | 2 | 26 | 3 | 38 | 4 | 56 | 49 |
| cheats | 2 | 681 | 207 | 90 | 195 | 74 | 0 | 3 | 0 | 43 | 1 | 23 | 3 | 39 | 3 | 57 | 41 |
| credits | 2 | 699 | 234 | 95 | 181 | 71 | 1 | 1 | 0 | 41 | 3 | 27 | 3 | 39 | 3 | 34 | 20 |
| sfx_engine | 4 | 729 | 208 | 94 | 238 | 87 | 1 | 3 | 0 | 28 | 1 | 24 | 3 | 38 | 4 | 87 | 68 |
| sfx_positional | 4 | 703 | 199 | 86 | 233 | 84 | 1 | 3 | 0 | 28 | 1 | 24 | 3 | 38 | 3 | 77 | 61 |
| speech | 3 | 704 | 199 | 87 | 233 | 84 | 1 | 3 | 0 | 28 | 1 | 24 | 3 | 38 | 3 | 77 | 61 |
| music | 4 | 807 | 253 | 113 | 223 | 91 | 1 | 2 | 0 | 49 | 3 | 27 | 3 | 39 | 3 | 50 | 32 |
| slowdown_timestep | 4 | 544 | 160 | 70 | 159 | 68 | 0 | 2 | 0 | 16 | 1 | 24 | 3 | 38 | 3 | 34 | 23 |
| long_session | 3 | 581 | 175 | 72 | 178 | 68 | 0 | 3 | 0 | 21 | 1 | 21 | 3 | 37 | 2 | 51 | 38 |

Features with no session yet (9): controller_absent, obstacle, battle_scoring_variants, backward_mirror, car_setup, debug_menu, expansion_pak, web_site, languages

Top 60 gaps (entered by the real game, below V3; score = feature impact x class severity x (1 + log10(1 + calls))):

| # | score | feature | class | function | subsystem | calls | hottest phase (calls/frame) |
|---|---|---|---|---|---|---|---|
| 1 | 185.4 | frontend_menus | UNPORTED | ovl1 0x8039D494 `func_8039D494` | frontend | 151525 | race4p/frontend |
| 2 | 179.2 | frontend_menus | UNPORTED | ovl1 0x80390DCC `func_80390DCC` | frontend | 93756 | race4p/frontend |
| 3 | 171.0 | physics_ai | UNPORTED | game 0x8008C884 `entity_render_setup` | render | 50266 | race4p/race |
| 4 | 165.2 | restart_quit | UNPORTED | static 0x8000E3C0 `sqrtf` | libm | 760662 | race4p/pause_quit |
| 5 | 160.4 | frontend_menus | UNPORTED | ovl1 0x803A4134 `func_803A4134` | frontend | 22176 | pakcreate/mode |
| 6 | 156.2 | frontend_menus | UNPORTED | ovl1 0x803A3DA4 `func_803A3DA4` | frontend | 16044 | race4p/frontend |
| 7 | 155.3 | multiplayer_2p | UNPORTED | static 0x8000D2B0 `bcopy` | libc | 296770 | race2p/race |
| 8 | 152.4 | frontend_menus | UNPORTED | ovl1 0x803A3A6C `func_803A3A6C` | frontend | 12033 | race4p/frontend |
| 9 | 146.1 | frontend_menus | VACUOUS | game 0x8009508C `race_load_cmp_name` | game_loop | 2018980 | race4p/frontend |
| 10 | 145.8 | frontend_menus | UNPORTED | game 0x80100E58 `func_80100E58` | unknown | 7218 | pakcreate/after |
| 11 | 138.1 | frontend_menus | VACUOUS | game 0x80092C58 `entity_name_copy` | unknown | 798536 | race4p/frontend |
| 12 | 138.0 | frontend_menus | UNPORTED | ovl1 0x8039D6A4 `func_8039D6A4` | frontend | 3979 | race4p/frontend |
| 13 | 137.4 | frontend_menus | VACUOUS | static 0x800214C8 `func_800214C8` | audio | 744913 | pakcreate/after |
| 14 | 136.8 | frontend_menus | UNPORTED | ovl1 0x8039D300 `func_8039D300` | frontend | 3644 | race4p/frontend |
| 15 | 135.4 | frontend_menus | UNPORTED | ovl1 0x8039EF08 `func_8039EF08` | frontend | 3256 | pakcreate/mode |
| 16 | 134.4 | title | VACUOUS | game 0x8010C02C `func_8010C02C` | unknown | 523070 | attract/title |
| 17 | 133.3 | frontend_menus | UNPORTED | ovl1 0x8039E444 `func_8039E444` | frontend | 2768 | pakcreate/mode |
| 18 | 133.3 | frontend_menus | UNPORTED | ovl1 0x8039ED20 `func_8039ED20` | frontend | 2768 | pakcreate/mode |
| 19 | 131.6 | multiplayer_2p | VACUOUS | static 0x80021150 `func_80021150` | audio | 16895875 | race2p/race |
| 20 | 131.1 | restart_quit | VACUOUS | game 0x8009DD18 `track_collision_edge` | track | 15625873 | race4p/pause_quit |
| 21 | 130.4 | frontend_menus | VACUOUS | game 0x80095120 `validate_and_call` | game_loop | 332604 | stunt/frontend |
| 22 | 126.9 | multiplayer_2p | VACUOUS | game 0x80096288 `func_80096288` | audio | 8543194 | race2p/finish |
| 23 | 126.9 | stunt | KFAIL | game 0x800B4360 `fcvt_wrapper` | unknown | 220382 | stunt/results |
| 24 | 123.6 | title | VACUOUS | game 0x8008C720 `func_8008C720` | unknown | 151917 | attract/title |
| 25 | 119.8 | frontend_menus | VACUOUS | game 0x800A6BE4 `wheel_render_full` | physics | 97461 | race1p/frontend |
| 26 | 118.5 | frontend_menus | UNPORTED | ovl1 0x8039A448 `func_8039A448` | frontend | 894 | circuit/frontend |
| 27 | 117.5 | restart_quit | KFAIL | game 0x8008EA10 `entity_spawn_init` | game_loop | 75128 | race1p/race_again |
| 28 | 117.5 | multiplayer_2p | KFAIL | game 0x800BE9E8 `music_tempo_adjust` | audio | 74518 | race2p/race |
| 29 | 117.0 | stunt | VACUOUS | game 0x80097694 `func_80097694` | frontend | 2068690 | stunt/results |
| 30 | 116.9 | multiplayer_2p | VACUOUS | static 0x80020FDC `func_80020FDC` | audio | 2029656 | race2p/race |
| 31 | 116.9 | multiplayer_2p | VACUOUS | static 0x80019AD4 `func_80019AD4` | audio | 2025250 | race2p/race |
| 32 | 116.9 | multiplayer_2p | VACUOUS | static 0x8001A5D8 `func_8001A5D8` | audio | 2025250 | race2p/race |
| 33 | 116.9 | multiplayer_2p | VACUOUS | static 0x80021428 `func_80021428` | audio | 2025250 | race2p/race |
| 34 | 116.9 | multiplayer_2p | VACUOUS | static 0x800214A8 `func_800214A8` | audio | 2025250 | race2p/race |
| 35 | 116.9 | multiplayer_2p | VACUOUS | static 0x800214E8 `func_800214E8` | audio | 2025250 | race2p/race |
| 36 | 116.9 | multiplayer_2p | VACUOUS | static 0x80021508 `func_80021508` | audio | 2025250 | race2p/race |
| 37 | 116.9 | multiplayer_2p | VACUOUS | static 0x80021528 `func_80021528` | audio | 2025250 | race2p/race |
| 38 | 116.8 | multiplayer_2p | VACUOUS | static 0x80021448 `func_80021448` | audio | 2010002 | race2p/race |
| 39 | 116.8 | multiplayer_2p | VACUOUS | static 0x80021468 `func_80021468` | audio | 2010002 | race2p/race |
| 40 | 116.8 | multiplayer_2p | VACUOUS | static 0x80021488 `func_80021488` | audio | 2004708 | race2p/race |
| 41 | 116.3 | restart_quit | VACUOUS | static 0x8001EAA0 `func_8001EAA0` | audio | 1858135 | race1p/race_again |
| 42 | 116.3 | restart_quit | VACUOUS | static 0x8001EDF4 `func_8001EDF4` | audio | 1858135 | race1p/race_again |
| 43 | 115.3 | frontend_menus | VACUOUS | static 0x80019ED0 `func_80019ED0` | audio | 57963 | pakcreate/after |
| 44 | 115.3 | frontend_menus | VACUOUS | static 0x8002106C `func_8002106C` | audio | 57963 | pakcreate/after |
| 45 | 114.8 | multiplayer_2p | VACUOUS | game 0x80094DB0 `input_status_update` | input | 1485598 | race2p/race |
| 46 | 114.7 | frontend_menus | VACUOUS | static 0x80021028 `func_80021028` | audio | 54229 | pakcreate/after |
| 47 | 113.4 | multiplayer_2p | VACUOUS | static 0x800201D0 `func_800201D0` | audio | 1225436 | race2p/race |
| 48 | 111.5 | frontend_menus | UNTESTED | static 0x80004A10 `inflate_io_wait` | audio | 2895 | battle2p/frontend |
| 49 | 109.5 | restart_quit | VACUOUS | game 0x8010C6C8 `steering_apply` | game_loop | 694812 | race1p/race_again |
| 50 | 108.1 | restart_quit | VACUOUS | game 0x800956BC `func_800956BC` | audio | 571025 | race1p/race_again |
| 51 | 108.0 | frontend_menus | VACUOUS | game 0x800B4818 `audio_bus_mix` | audio | 25234 | race4p/frontend |
| 52 | 107.2 | restart_quit | VACUOUS | game 0x800987E8 `entity_state_check` | game_loop | 500558 | race1p/race_again |
| 53 | 106.6 | frontend_menus | PLATFORM | static 0x8000CEDC `__osSendInterrupt` | libultra | 1279588 | race1p/frontend |
| 54 | 105.8 | restart_quit | VACUOUS | game 0x800BF01C `func_800BF01C` | unknown | 409276 | race1p/race_again |
| 55 | 105.1 | frontend_menus | VACUOUS | game 0x80092E2C `string_copy_format` | game_loop | 17933 | battle2p/frontend |
| 56 | 104.6 | frontend_menus | UNPORTED | ovl1 0x8038B834 `func_8038B834` | frontend | 306 | stunt/frontend |
| 57 | 103.8 | restart_quit | VACUOUS | game 0x8008C768 `func_8008C768` | unknown | 308003 | race1p/race_again |
| 58 | 103.7 | restart_quit | VACUOUS | game 0x8008C680 `func_8008C680` | unknown | 301171 | race1p/race_again |
| 59 | 103.6 | pak_save | UNPORTED | game 0x800D91A0 `func_800D91A0` | unknown | 2072 | pakcreate/create_player |
| 60 | 103.6 | multiplayer_2p | VACUOUS | game 0x800D1248 `func_800D1248` | unknown | 297813 | race2p/race |

