# 103 — The ONLINE screens as real front-end screens of the game

Status: built, opt-in, demo data (no networking yet). Code: `gamecore/boot/boot_online.c`.
Plan and owner decisions: docs/101 sec. 5 and sec. 8. **Everything here is NEW behaviour, not the ROM's**
(owner approved, docs/101 sec. 8 Q5). With the online option off nothing of it runs.

## 1. What the player sees

| screen | how to get there | contents |
|---|---|---|
| MAIN MENU | (the game's own) | row 5 is **ONLINE** (the ROM's hidden WEB SITE row), below VIDEO |
| ONLINE | A on ONLINE | title pill ONLINE; rows BROWSE ROOMS / CREATE ROOM / JOIN BY CODE / QUICK MATCH, then NAME with its value pill (RACER); hint line `RACER - US EAST - CONNECTED`; B back to the main menu |
| CREATE ROOM | ONLINE > CREATE ROOM | label + value rows like the OPTIONS screen: ROOM NAME, VISIBILITY (PUBLIC / PRIVATE), MAX PLAYERS (2-16), MODE (RACE / CIRCUIT / BATTLE / STUNT), TRACK, LAPS (race), AI FILL (race / circuit only), AI LEVEL (race / circuit with AI fill), CATCH UP, then the CREATE ROOM row. Left / right change values; more than 7 rows scroll with the OPTIONS screen's fade. A on CREATE ROOM opens the new room's lobby |
| BROWSE ROOMS | ONLINE > BROWSE ROOMS | filters MODE / REGION (R focuses them, left / right change), a table of demo rooms (ROOM, MODE, TRACK, PLAYERS n/16, PING, STATUS OPEN / FULL / RACING) in the results screens' cell style, 8 rows visible, scrolling; prompts `A JOIN  B BACK  Z REFRESH  R FILTERS  L JOIN BY CODE` |
| ROOM LOBBY | A on a room, CREATE ROOM, JOIN BY CODE, QUICK MATCH | title pill = room name; info line `mode - track - laps - AI FILL on/off - PUBLIC` (or `PRIVATE - CODE ....`); 16 seats in two columns of 8 (number, handle, car, HOST / READY / WAIT; `AI DRIVER` for empty seats when AI fill is on, `OPEN` otherwise, `CLOSED` past MAX PLAYERS; your seat highlighted); rows READY (NOT READY once ready) / CHANGE CAR / LEAVE ROOM |
| ONLINE RESULTS | lobby: READY, then the 3 s demo countdown | 16 places in two columns of 8 in the results style (PLACE / DRIVER / TIME, the game's own headers and 1ST..6TH strings), summary line, rows NEXT RACE / CHANGE CAR / LEAVE ROOM |

Demo content uses made-up handles only (SKYLINE, RACER, TURBO TINA, NITRO NED, ...); no real names.

## 2. How the screens are built on the game's menu system

The game's OPTIONS screen (state 0x200, main image, always resident) builds a menu from 3D "pill"
objects plus a text layer; the online screens use the same machinery, the same calls, in the same order:

| piece | game routine / data | used for |
|---|---|---|
| pill models | model-name table 0x801164E8 (main image): BUTTON_S3G1 (label pill), BUTTON_S1G1 (value / small pill), BUTTON_S2G1 (title pill), CURSORG1, AB_BUTTONG1 (A / B badge), ARROW_FGG1 | every row, the title, the A / B badges with arrows, the cursor |
| object create / free | 0x80092E2C (model by name) + 0x8008E26C (instance bound to a 0x30-byte transform, flags 0x42000 for pills); 0x80090088 frees | screen build / leave (as 0x800DABDC / 0x800DA0BC) |
| show / hide | 0x8008B0D8 / 0x8008AE8C (handle, 0, 15) | hidden rows, faded rows |
| textures | 0x800B24EC + 0x8008D870: BUTTON / BUTTON_SELECT (0x80121058 / 0x80121048), BUTTON_TITLE, B1, CURSOR, and "A1" (the MAIN MENU's A badge) | pill colour (blue / lit yellow), title, badges |
| transforms | identity 0x8011418C, X tilt 0x800B5898, Z turn 0x800B5940, scale 0x8008B32C | layout, flip, badge scale 0.5, cursor 0.4 |
| row highlight | the OPTIONS flip: angle eased 0 -> pi at 4 pi / s, texture BUTTON_SELECT past pi / 2, row text hidden mid-flip (0.698..2.444) | selected row |
| scroll | the OPTIONS speed limiter (|delta| * 60 / 10, clamped) and edge alpha fade (y 100..140, -120..-160), object colour alpha at 0x8012E700 + 68 h + 60 | CREATE ROOM |
| cursor | the OPTIONS cursor record: spin 2 pi / s, rotZ then rotX(pi / 2), scale 0.4, depth 225, follows the selected row | all row screens |
| geometry | title (0, 115, 200); label pill (-90, y, 300); value pill (150, y * 31 / 30, 310); B badge (-75.1, 55.2, 100), arrow (-87.1, ...); A badge / arrow mirrored (the MAIN MENU's records 12 / 13) | |
| text layer | a UI element (0x800B37E8 (0, 0, descriptor, 1); freed with 0x800B358C) made from a copy of the OPTIONS descriptor 0x80116D4C whose draw callback is a host function | all text |
| text | font 0x800B4200 under the font mutex 0x801461D0 (13 title, 11 rows, 12 tables); colour 0x800B74A0; draw 0x800B71D4; width 0x800B3FA4; projection 0x800A6244 (gfx state 0x80150B70); fade 0x800ED66C; shadow 0x800BEA3C (0x801146BC / C0); depth 0x800B65B4; text mode words 0x80118E20 / 24 | title centred on the title pill, labels at pill - 55, values at pill + 90 (the OPTIONS offsets) |
| tables | the results screens' cell box 0x80100D5C (x, w, colour bytes, y, h), colour {0, 0, 0, 0xC0} tinted | browse list, seats, results |
| sounds | 0x800B5FC4 (A / B / START), 0x800B5F4C (up / down), 0x800B5F88 (left / right) | as the OPTIONS / MAIN MENU handlers |
| input | edge word 0x8015694C (buttons), repeat word 0x80149784 (directions, as OPTIONS) | game bits START 1, A 2, B 4, Z 0x80, L 0x100, R 0x200, D-pad 0x400 / 0x800 / 0x1000 / 0x2000 |

Game strings are used where they exist (table `*(0x8017A4F0)`): TRACK (13), LAPS (15), OFF / ON (147 / 148),
NORMAL / ADVANCED / EXTREME (371-373, AI level), BEGINNER .. EXTREME (304-307, circuit), NEXT RACE (300),
RACE RESULTS (301), 1ST .. 6TH (350-355), and the context table's PLACE / TIME (`*(0x8017A4E4)` + 0x58 / 0x340).
New text (ONLINE, BROWSE ROOMS, CREATE ROOM, READY, AI DRIVER, ...) lives in a host string table: C strings
copied into a per-frame pool on the mirror and drawn with the ROM font. Found on the way: fonts 1-9 are
digit-only, 12 is the small letter font, 0 / 10 / 11 / 13 the larger ones; palette indices 1 white, 3 grey,
5 red, 11 green, 14 yellow, 0x16 the animated highlight the menus use for the selected item; the text
coordinates are the 320 x 220 framebuffer's.

## 3. Wiring and the option switch

* **Option.** `boot_online_set(1)` before `boot_run` (gamecore/boot/boot.h). App: `RUSH_ONLINE=1` or
  `defaults write Rush2049 Online -bool YES` (Settings.swift -> `gcb_set_online_option(1)`); Windows:
  `RUSH_ONLINE=1` (src/game.c); runner: `tools/playable/run --online`. Boot path only.
* **Off = the ROM.** `boot_install()` calls `boot_online_install()`, which returns at once when the option
  is off: no hand entry, no RAM write, nothing else changes.
* **On:**
  - a hand entry at the dispatcher 0x800FD238 (`online_dispatch`) runs the online screens for state
    **0x10000000**, then the dispatcher's two trailing calls (0x800FC9F8, 0x800C813C (0, 0)); every other
    state runs the registry's dispatcher unchanged. 0x10000000 is the dead DEBUG state (docs/055): no
    dispatcher branch, no enter action in 0x800CA3B4, no reader of the bit, produced only by the hidden
    DEBUG row; the frame function's mask 0x7C03FFFE includes it, so the dispatcher runs in it.
  - in state 0x10 with the front-end image resident it sets the MAIN MENU enable byte 0x803B65E4 + 5 = 1
    (as if the image's build-constant table had it, like EXIT GAME's byte 9, docs/084 sec. 3b) and points
    row 5's label (string 172, WEB SITE) at the host string ONLINE;
  - A on row 5 runs the ROM's empty case 0x803909B8: the menu tears itself down (0x803B65DC = 0) and stays
    in state 0x10. The host sees that (selected row 5, state and next state 0x10, set-up flag 0) after the
    dispatcher and requests 0x10000000 (0x800B5570). B on ONLINE frees the screen and requests 0x10; the
    game's main menu rebuilds itself as it does after OPTIONS.
  - host data lives in the page 0x807E0000 (zero and unused in the front end): the UI descriptor, the
    40 pill records (the OPTIONS 0x40-byte layout), the string pool, the pseudo address 0x807E0F00 of the
    draw callback (a hand entry; the UI driver calls it like any element callback).
* Sub-screens are a host sub-state; every screen change frees the objects and the UI element and builds
  the next screen (`[online] screen ...` on stderr).

## 4. Demo data and stubs

* Rooms (12 public + 1 private reached by JOIN BY CODE), seats, ready states, results times: static tables
  in boot_online.c. REFRESH resets the list position; QUICK MATCH joins the first open room.
* NAME cycles preset handles (the game's name entry 0x80104704 is not ported yet, docs/101 sec. 5 3).
  ROOM NAME cycles presets the same way.
* CHANGE CAR cycles a car number (the game's car select runs locally once the online flow starts races).
* READY starts a 3 s demo countdown and then shows ONLINE RESULTS; no race is run, no network message sent.

## 5. Renders

Development renders (ROM-derived frames, never committed):

```sh
GC_BUILD_DIR=/tmp/<key> tools/render/online_shots.sh OUTDIR [RESOURCES]
```

runs `tools/playable/run --online` with each `tools/playable/scripts/online/*.txt` (the dump field is the
script's `# dump N` line), dumps the mirror there and renders the frame's display list (`rdl_dump`,
`rhle_render`). This session's renders: `01_main_menu_online`, `02_online`, `03_create_room`,
`03b_create_room_bottom`, `04_browse_rooms`, `05_room_lobby`, `05b_room_lobby_ready`,
`06_online_results` (PNG, outside the repo).

## 6. Gate results (option off, 2026-11-14, worktree build)

| gate | result |
|---|---|
| `tools/playable/run --modes` (resources Rush2049-Mac/Resources) | **PASS**: every script 0 stubs, state timelines unchanged |
| `bash tools/sbs/gate.sh` | matched 473 frames, **first divergence 473** (the known one; not earlier) |
| `sh tools/gate/playable_keys.sh` | 3 runs, key structures **PASS** (0 mismatches) |
| `sh tools/gate/app_selftest.sh` | build, swift build / test, all RUSH_SELFTESTs **PASS**; main_thread_oracle 80/80 **PASS** |
| `sh tools/gate/no_rom.sh --strict` | every step **PASS** (sandbox, static scan, closure, boot gate "no regression", app self-tests, access logs) |

Worktree note: the git-ignored references (emulator grids `dumps/load10/emu`, `dumps/romfree/modes_table_start.txt`,
`dumps/standalone/fixtures/start`, the ROM for sbs) live only in the main checkout, so in a worktree those three
comparison steps were re-run against the main checkout's copies (read-only); the runs themselves were the gates'.

Option on (runner `--online`): a walk ONLINE -> BROWSE ROOMS (filters) -> lobby -> JOIN BY CODE -> CREATE ROOM ->
own lobby -> READY -> ONLINE RESULTS -> NEXT RACE -> LEAVE -> ONLINE ran with 0 stubs; B from ONLINE returns to the
main menu, and the game then goes on to PLAYERS (0x20) and SELECT MODE (0x40) as usual.
