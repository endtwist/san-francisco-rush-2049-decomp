# Hidden and cut content

What the N64 cartridge carries that the shipped game never shows, what is hidden behind menus and
button codes, and what the other editions show was cut. The short answer for the N64: there are no
hidden cars, no hidden tracks and no hidden debug menu. What survives is a handful of unused
resources, menu entries with no code behind them, a build stamp and a lot of compiled-out code.

The cheat codes themselves and the unlock rules are in unlocks-and-cheats.md. The Dreamcast and
arcade material is described in full in arcade-and-dreamcast-editions.md; this file only summarises it.

## Summary

| item | where | can a player see it |
|---|---|---|
| outline of a fifth STUNT arena (`TRK_S5G1`) | inside resource 60 | no |
| results-screen texture pack (resource 69) | ROM | no, never loaded |
| HUD words as textures in six languages (resources 70-75) | ROM | no, never loaded |
| font 15 "AERO-PLAIN7KA64" (resources 37 and 53) | ROM | no, never loaded |
| main-menu items WEB SITE, DEBUG, PATH EDITOR, EXIT GAME | front-end overlay | no, disabled by a build-time table |
| main-menu item CHEATS | front-end overlay | yes, after a button code (unlocks-and-cheats.md) |
| build stamp "Built 07-17-00 02:26:18" | MIDWAY screen | yes, hold the four C buttons |
| CONTROLLER PAK manager | front-end overlay | yes, hold START at power-on |
| 231 empty functions and about 120 unreferenced ones | game code | no |
| GSM 06.10 audio decoder | boot segment | no, nothing calls it |
| DM9 and DM10 battle arenas | Dreamcast prototypes only | not on N64 |
| TRACK8 and DEV/TRACK8 courses | arcade SE / TE hard disks only | not on N64 |

## Unused resources in the ROM

The loader's resource table has exactly 183 entries: 13 cars, 19 levels with four files each
(geometry, placement, road and route), 6 backward-route files and the shared resources. Every car and
level entry has a load path in the shipped code, so there is no hidden car or level. The ROM is
fully accounted for: 371 regions tile all 12 MB with no gaps.

What the shipped code never loads (54,949 bytes of resources, plus one object):

| item | content | why it is unreachable |
|---|---|---|
| `TRK_S5G1`, an object inside resource 60 | the track-select outline of a fifth STUNT arena: untextured F3DEX2, 76 vertices, 50 triangles. Seen from above: three tilted square pads around a central diamond. It matches none of the four shipped arenas. | the front-end name table at 0x803B8DDC lists only `TRK_S1`..`TRK_S4`; there is no SPIC5 picture and no STUNT5 geometry, placement, road or route, and every level-indexed table stops at 19 levels |
| resource 69 | results and records screen textures: LAPBG, NAMEBG, ONAMEBG, RECNUMBS (1st to 5th), SCORETITLE, ALPHABG, CARBG, TIMEBG (15 CI textures) | no code requests id 0x45 |
| resources 70-75 | the race HUD words as textures (1st..8th, PLACE, GAME OVER, BONUS TIME, GEAR, WRONG WAY), one resource each in English, Spanish, Italian, German, Dutch and French (7 textures each) | no code requests ids 0x46..0x4B |
| resources 37 and 53 | font 15, "AERO-PLAIN7KA64": a near copy of font 12 (the atlas differs in 93 bytes, the metrics are identical) | every font id passed to the font setters `font_size_set` 0x800B42F0 and `text_font_set` 0x800B4200 is 0..14 |
| ROM 0x36BCA8, 8 bytes | gap between resources 59 and 60 | not part of any stream |

The place words in resources 70-75 go up to 8th; the shipped game races at most six cars.

Two things look odd but are used: resource 55 is an empty OBJS container (0x58 bytes) that the game
does load, and font 14 (Geneva 10, resources 36 and 52) is reached from the front end.

Some resources have a load path but sit behind rarely used menu paths: the four other languages (only
the options language toggle swaps them in, through `lang_res_swap` 0x800A501C), three of the songs,
font 14, the trophies (resource 57), the 2/3-player logo (65), the split-screen gauges (66), the
4 MB flag pack (79) and the backward routes of four levels.

`./extract.sh` writes the cut items from your ROM to `assets/cut/`, listed in `assets/cut/manifest.json`. The scanner and
extractor are in `tools/census/` (`extract_cut.py`, `check_map.py`, `rom_map.json`).

## Leftover main-menu entries and the build stamp

The main menu's string table has ten rows: PLAYERS, RECORDS, OPTIONS, AUDIO, VIDEO, WEB SITE, CHEATS,
DEBUG, PATH EDITOR and EXIT GAME. A build-constant enable table in the front-end overlay data
(0x803B65E4, `01 01 01 01 01 00 00 00 00 00`) hides the last five. CHEATS appears after a button code;
the other four cannot appear without patching memory. The full table, the gating and the button code
are in unlocks-and-cheats.md. In short, if they are forced on:

- WEB SITE and PATH EDITOR are empty cases of the menu's jump table (0x803909B8): the menu rebuilds
  itself and stays in state 0x10.
- DEBUG (which also needs L held) requests state 0x10000000, which no code handles: a black screen that
  ignores all input. The per-state dispatcher, the state-change set-up and all 171 reads of the state
  word ignore bit 28, and only the DEBUG case at 0x80390984 produces it.
- EXIT GAME posts sound commands 1 and 7 (stop the music, stop every sound; see boot-and-threads.md)
  and calls `exit_game_hook` 0x800EE7AC, whose body is `jr ra; nop`: a "quit to the operating system"
  from another build with the quit removed.

There is no debug menu, path editor or web browser in the N64 ROM. The entries are rows of a menu
shared with other builds, and the Dreamcast versions show it: WEB SITE opened a real web browser on the
Dreamcast, the early Dreamcast discs carry a `PATHEDIT.ROM` texture container (MARKERS, HINTS,
TRACKMAP, SPEED), and the Dreamcast menu text lists the entries in the same order (Feb 2000 has DEBUG
and PATH EDITOR, April adds WEB SITE, August adds EXIT GAME).

Two traces of the PC-side path tools remain: the AI path code's error message "Corrupt Maxpath Data"
(0x80120E50), and the source path of the checkpoint file (for example `Art/Track1/Paths/track1cp.txt`)
that arrives inside each compressed track resource and sits at RDRAM 0x80151FE0 while the track is
loaded.

Holding the four C buttons on controller 1 on the MIDWAY legal screen at power-on makes the screen
show the build stamp `Built 07-17-00 02:26:18` (details in unlocks-and-cheats.md).

## Other hidden but reachable screens

- The CONTROLLER PAK manager (state 0x04000000, `fe_pak_screen` 0x803990D0): hold START on any
  controller while the console powers on. It lists the pak of each of the four controllers (for
  example NO RUSH 2049 NOTE, NOT CONNECTED). See controller-pak-and-saves.md.
- The OBSTACLE mode and the TRACK 6 / extra unlocks are progression, covered in unlocks-and-cheats.md.

## Dead and leftover code

A static reference scan over the four code images (boot segment, game image, the two overlays), with
every `jal`/`j`, every `lui` + `addiu`/`ori` address pair, every branch out of a function and every data
word that equals a function start, sorts the functions the game never or rarely runs into these groups.

| group | count | what |
|---|---|---|
| no reference anywhere | 349 | no call, no address constant, no data word points at them |
| referenced only from such dead code | 1 | `func_800A1A60` 0x800A1A60, called only from the unreferenced `func_800CC848` |
| library code with no path from game code | 117 | 92 MusyX SDK routines, 13 libgcc, 10 libultra, 1 libc, and the three GSM 06.10 assembly routines |
| live code behind a rare condition | about 300 | reached only through a condition a normal session rarely meets (below) |

A looser scan of all four images and all 183 decompressed resources finds no hidden reference to any
of the unreferenced functions either.

### Compiled-out functions

231 of the unreferenced functions are empty bodies (`jr ra; nop`, 8 bytes): 159 in the game image,
63 in the front-end overlay, 9 in the battle overlay. They are most likely debug-print and profiling
hooks whose bodies were compiled out; with the bodies gone, the compiler also dropped the calls, so
nothing references them. There is nothing left to re-enable. One more returns a constant.

Of the 118 unreferenced functions with a body, 41 are tiny leaves or one-call thunks. No unreferenced
function references a debug or test string, and no test or diagnostic routine and no cut game mode with
surviving code was found.

### Interesting leftovers

| function | what it is |
|---|---|
| `sync_maxpath_to_checkpoint` 0x800A133C | byte for byte the live overlay loader `overlay_b_load` 0x800A1244, but with other fixed load and .bss addresses (0x803C....): a leftover of an earlier overlay layout |
| `MP_TargetSpeed` 0x800A0F6C, `assign_default_paths` 0x800A12CC | twin helpers that call the overlay entry 0x8038A400 under two different "loaded" flags; the names come from an early symbol file and do not fit the bodies |
| `audio_update_c` 0x800F7E70 | a battle score reset in the main image; the shipped battle uses another path |
| `world_effect_update` 0x800EE8B4 | reads `osTvType` (0x80000300) and the TV offset: a TV-standard dependent set-up nobody calls |
| `func_8038FF90` 0x8038FF90 | the cheat-sequence selector; the cheat menu inlines the same code instead of calling it |
| GSM 06.10 routines 0x800277D0, 0x800278C4, 0x80027B44 | a GSM speech decoder in the boot segment; no code or data references it, so the game never decodes GSM audio |
| MusyX commands | 48 SDK functions sit behind 37 cases of the MusyX command dispatcher `macHandle` 0x80023E9C (jump table 0x8002D964) that the game never sends |

### Live code behind rare conditions

These run on a real console, but only when something unusual happens.

| condition | what runs |
|---|---|
| no Expansion Pak (4 MB) | the reduced voice configuration: voice manager shutdown and the MusyX re-init path (23 functions), see boot-and-threads.md |
| a Controller Pak inserted, removed or failing while the pak code polls | the pak error callback `pak_error_box` 0x800DE20C with events 0xA..0xD, and the pak repair paths (15 functions) |
| START held at power-on | the CONTROLLER PAK manager screen (10 functions) |
| RECORDS, TOTALS page | page drawers of the switch in `fe_records_page` 0x803AD57C; the STATS row reaches cases 0, 1 and 4, the others need another selector |
| object and weapon types an arena does not spawn | entries of the object descriptor table at 0x80117530 (stride 0x30, 232 callback words), for example the contact mine `battle_mine_trigger` 0x8010C7F4 |
| game mode 5, OBSTACLE | `path_dist_to_section` 0x800D2A74 and `profile_obstacle_stats_accumulate` 0x800F4B8C take their mode-5 cases |
| an unlock earned, ghost playback, a circuit row flag | the CONGRATULATIONS screens and the other progression paths |
| the RESET button | the PRE-NMI paths |
| `printf` of NaN, infinity or huge values | libc formatting paths |

The high-score name entry starts at 0x801046FC; `highscore_entry_anim` 0x80104A58 is its tail, entered
by a branch rather than a call.

## Dreamcast: what the prototypes show was cut

From the file lists and text of four Dreamcast builds (Feb 2000, Apr 10 2000, Aug 1 2000, and the
Aug 7 2000 PAL release). Details are in arcade-and-dreamcast-editions.md.

- Two extra battle arenas, DM9 and DM10, are on the Feb and Apr discs with all their files. DM9 is a
  weapons test map built on the DM1 stadium with 18 pickups, one of every pickup type of that time (ten
  of those types are not in the shipped game). DM10 is a blockout: a 1000 x 1000 ft tiered grass field
  with stone walls and no pickups. Both are listed only as "DM 9" and "DM 10" and are gone by the
  Jun 30 2000 Retailer Demo.
- The Feb and Apr builds still carry text from San Francisco Rush 2 (1998): "RUSH 2 NOTE" where the N64
  says "RUSH 2049 NOTE", a Rush-2-style cheat list (INSIDE-OUT CAR, KILLER RATS, LEVITATION, NEW YORK
  CABS, DO THE DEW, BURNING WRECK, GAME TIMER), a car-tuning screen (engines, drift and slick tyres,
  LOOSE / TIGHT, WING SIZE, TORQUE), stunt names, BATTLE MINUTES and POINTS TO WIN, and Mountain Dew
  sponsor art. None of it is in the N64 ROM. These are most likely inherited from Rush 2 rather than cut
  2049 features.
- The Feb build calls the ghost mode TIME TRIAL; April adds PRACTICE; by August it is GHOST RACE.
- Placeholder and debug text ("STATS GO HERE", "NOT YET FUNCTIONAL", "THERE IS NOTHING TO SEE HERE.",
  allocator logs, asserts) and the test objects TESTRAMP and TESTWALL, all stripped by August.
- A partial Japanese text table `TEXTJ` is on every disc, but no build ever loads it.
- The `TRK_S5G1` STUNT 5 outline is in the Dreamcast `SELTRK.ROM` too, from April on, also with no
  STUNT5 data.

## Arcade: the unseen courses

The arcade Special Edition and Tournament Edition hard disks hold two unfinished courses no player
could normally reach: `/TRACKS/TRACK8`, a San Francisco circuit from an older Rush game (collision
block `STUNT_TRACK2`), and `/TRACKS/DEV/TRACK8`, an island circuit whose collision block is named
`ISLE_MAN`. The TE only loads the DEV course with debug switch 11 on, and nothing in normal play
selects the other. Their contents, decoding and reachability are in arcade-and-dreamcast-editions.md.

## Not known

- Objects and textures inside resources that are loaded but never drawn have not been audited. Some
  front-end textures (KEYICON, DEWICON, PRACTICE, RECORDS) may fall in this class.
- The glyph order of the unused font 15 has not been checked against a rendered string.
- The purpose of most of the 118 unreferenced functions with a body is a guess at best.
- Which selector reaches the remaining RECORDS / TOTALS pages.
- Whether the Dreamcast builds let a player select WEB SITE, DEBUG, PATH EDITOR or the DM9 and DM10
  arenas; that needs SH-4 disassembly.
