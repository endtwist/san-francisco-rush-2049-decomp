Feature inventory (tools/coverage/features.json; anchors = doc-named ROM functions: class, `+` entered / `-` not entered in any session):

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
| race3p | boot, frontend, load, pause, pause_quit, race |
| race4p | boot, frontend, load, race |
| rumble | boot, frontend, load, nopak_boot, pak_status, pause_rumble, race |
| stunt | boot, frontend, load, pause, results, stunt |
| stunt4p | boot, frontend, load, pause, pause_quit, race |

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

Features with no session yet (9): controller_absent, obstacle, battle_scoring_variants, backward_mirror, car_setup, debug_menu, expansion_pak, web_site, languages

Top 60 gaps (entered by the real game, below V3; score = feature impact x class severity x (1 + log10(1 + calls))):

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
| 31 | 126.8 | physics_ai | VACUOUS | static 0x8001C508 `func_8001C508` | audio | 218417 | race4p/race |
| 32 | 126.4 | physics_ai | VACUOUS | static 0x80014D14 `func_80014D14` | audio | 209083 | race4p/race |
| 33 | 126.1 | physics_ai | VACUOUS | static 0x80018448 `func_80018448` | audio | 201155 | race4p/race |
| 34 | 126.1 | physics_ai | VACUOUS | static 0x80018A30 `func_80018A30` | audio | 201155 | race4p/race |
| 35 | 126.1 | physics_ai | VACUOUS | static 0x80018AEC `func_80018AEC` | audio | 201155 | race4p/race |
| 36 | 126.1 | physics_ai | VACUOUS | static 0x8001BDB8 `func_8001BDB8` | audio | 201155 | race4p/race |
| 37 | 125.6 | physics_ai | VACUOUS | game 0x800D52CC `func_800D52CC` | input | 189665 | race4p/race |
| 38 | 124.3 | physics_ai | V1 | static 0x80020A04 `func_80020A04` | audio | 19290127 | race4p/race |
| 39 | 124.3 | physics_ai | V1 | static 0x80021150 `func_80021150` | audio | 19290127 | race4p/race |
| 40 | 121.5 | physics_ai | V1 | game 0x8009C8F0 `particle_system` | track | 12552157 | race4p/race |
| 41 | 120.9 | physics_ai | PLATFORM | static 0x8000D0C4 `__osEnqueueThread` | libultra | 11542230 | race4p/race |
| 42 | 120.8 | physics_ai | PLATFORM | static 0x8000D10C `__osPopThread` | libultra | 11380350 | race4p/race |
| 43 | 120.7 | physics_ai | V1 | static 0x8001E688 `func_8001E688` | audio | 11173078 | race4p/race |
| 44 | 118.5 | frontend_menus | UNPORTED | ovl1 0x8039A448 `func_8039A448` | frontend | 894 | circuit/frontend |
| 45 | 117.8 | physics_ai | PLATFORM | static 0x8000D11C `__osDispatchThread` | libultra | 7152768 | race4p/race |
| 46 | 117.3 | physics_ai | V1 | game 0x800C3AD0 `func_800C3AD0` | track | 6570107 | race4p/race |
| 47 | 116.4 | physics_ai | PLATFORM | static 0x8000CFC4 `__osCleanupThread` | libultra | 5741775 | race4p/race |
| 48 | 116.2 | physics_ai | VACUOUS | static 0x80019ED0 `func_80019ED0` | audio | 64972 | race4p/race |
| 49 | 115.5 | physics_ai | VACUOUS | static 0x80021028 `func_80021028` | audio | 59627 | race4p/race |
| 50 | 114.8 | physics_ai | V1 | static 0x80011D74 `func_80011D74` | audio | 4506116 | race4p/race |
| 51 | 114.8 | physics_ai | V1 | static 0x80012D18 `func_80012D18` | audio | 4506116 | race4p/race |
| 52 | 113.0 | frontend_menus | UNTESTED | static 0x80004A10 `inflate_io_wait` | audio | 3306 | battle2p/frontend |
| 53 | 112.9 | frontend_menus | UNPORTED | ovl1 0x803A87D4 `func_803A87D4` | frontend | 578 | race4p/frontend |
| 54 | 110.7 | physics_ai | V1 | game 0x80097694 `func_80097694` | frontend | 2381109 | race4p/race |
| 55 | 110.5 | physics_ai | V1 | static 0x8001E0E0 `func_8001E0E0` | audio | 2313026 | race4p/race |
| 56 | 110.5 | physics_ai | V1 | static 0x8001E50C `func_8001E50C` | audio | 2313026 | race4p/race |
| 57 | 109.3 | physics_ai | V1 | game 0x80094DB0 `input_status_update` | input | 1944841 | race4p/race |
| 58 | 108.1 | physics_ai | PLATFORM | static 0x8000D710 `__osSpDeviceBusy` | libultra | 1619812 | race4p/race |
| 59 | 107.2 | physics_ai | PLATFORM | static 0x8000CEDC `__osSendInterrupt` | libultra | 1412350 | race4p/race |
| 60 | 106.7 | physics_ai | V1 | game 0x800B4200 `slot_state_setup` | frontend | 1294627 | race4p/race |

