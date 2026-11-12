# 090: Dreamcast builds, string and file-list diff (cut / hidden features)

A time-boxed pass using only file lists and printable strings. No disassembly or code
analysis was done, so "reachable" and "unused" below mean only "referenced or not
referenced by a literal string". DM9/DM10 are covered in docs/069 and are not repeated.

## Verdict

- **The Feb and Apr 2000 builds still carry the San Francisco Rush 2 (1998) text table.**
  Their TEXTE file says "RUSH 2 NOTE" where the N64 2049 ROM says "RUSH 2049 NOTE". It
  also has a Rush-2-style cheat list (INSIDE-OUT CAR, KILLER RATS, LEVITATION,
  NEW YORK CABS, DO THE DEW, BURNING WRECK, GAME TIMER), a car-tuning screen (engines,
  drift and slicks tyres, LOOSE/TIGHT, WING SIZE, TORQUE), stunt names and
  BATTLE MINUTES / POINTS TO WIN. **None of these strings is in the N64 2049 ROM.**
  Mountain Dew sponsor art and legal text sit in the same builds. All of it is gone
  by Aug 1. My reading: these are inherited Rush 2 leftovers, not cut 2049 features.
  That is likely but not verified, because no Rush 2 ROM was compared.
- **WEB SITE is a real DC feature.** The N64 has the menu item with no code behind
  it (docs/055). From Apr on, the DC disc ships a Planetweb browser (`PWBROWSER/`),
  and the executable references a modem, a dial loop and `sg_dpldr.bin`. The browser
  config sets a Rush 2049 home URL.
- **PATH EDITOR had art on the DC.** Feb and Apr ship `PATHEDIT.ROM`, a texture
  container with MARKERS, HINTS, TRACKMAP and SPEED. No executable string names it
  or its textures. It is gone from Aug 1.
- **There is a partial Japanese localisation, and no build uses it.** `TEXTJ` is on
  every disc. Only 38 to 51 of its entries are encoded Japanese; the rest are English.
  Every executable names `text[d,e,f,g,i,s]` but never `textj`.
- **The retail DC has cheats the N64 lacks:** DEMOLITION BATTLE and RANDOM WEAPONS.
  It also adds PAINT JOB, F TIRE / R TIRE, REARVIEW, INITIAL SETTINGS and the
  pre-race lines FASTEN YOUR SEATBELT / PREPARE FOR BATTLE. These are class b.
- **Debug text.** The Feb and Apr executables keep about 200 developer messages:
  asserts, an allocator log, placeholders such as "STATS GO HERE" and
  "NOT YET FUNCTIONAL", and test objects TESTRAMP and TESTWALL. All are stripped by
  Aug 1. Each build has a date, time, login and host stamp.

## Builds and method

| key | disc | 1ST_READ.BIN | IP.BIN date / version | build stamp in exe (file offset) |
|---|---|---|---|---|
| feb | RUSH_2049 - feb 2000 | 591,856 B | 20000218 V1.000 (region JUE) | 02-17-00 14:53:25, 0x60E24 |
| apr | Apr 10, 2000 prototype | 858,148 B | 20000403 V0.800 | 04-10-00 08:49:47, 0x6CC98 |
| aug1 | Aug 1, 2000 prototype | 1,123,492 B | 20000630 V0.900 | 08-01-00 16:47:53, 0x977FC |
| aug7 | v1.000 2000-08-07 E (PAL) | 1,131,300 B | 20000807 V1.000 | 08-07-00 16:26:20, 0x9765C |

- **Boot file.** IP.BIN names `1ST_READ.BIN` in all four builds. Offsets in this doc
  are file offsets into it (load address 0x8C010000).
- **The aug7 dump is trimmed.** Its filesystem lists only 125 files (60 MB), but its
  executable references the full set (every track, CAR*PJ*, the songs, PWBROWSER).
  **Files missing from aug7 therefore say nothing about the retail game.** Only its
  executable and text are used as "retail".
- **Text tables.** TEXT{D,E,F,G,I,J,S} hold the localised text: a u32 offset table,
  then NUL-terminated strings. The Aug copies are .LZS (tools/dc/lzs.py). Languages:
  D = Nederlands, E = English, F = French, G = German, I = Italian, S = Spanish,
  J = Japanese (partial). TEXTE offsets below are into the decompressed file.
- **N64 side.** Strings come from the raw ROM, plus the boot segment, the inflated
  game code and overlays, and all 183 resources decoded with
  tools/census/restable.py.
- **Scratch.** Everything was written to /tmp/dcstrings; nothing was extracted into
  the repo.

## Most interesting findings

Classes: **a** = only in prototypes (cut). **b** = DC-only and still in the retail DC
(platform feature). **c** = in the N64 ROM too but unreachable there. **x** = DC data
that no build references.

| # | finding | builds | class | evidence |
|---|---|---|---|---|
| 1 | Rush 2 text table: "NO RUSH 2 NOTE", "PLEASE TURN OFF THE N64", CTLR PAK / RUMBLE PAK messages, "Licensed by Nintendo" | feb, apr | a (inherited, not a 2049 feature) | apr TEXTE 0x1180; N64 has "NO RUSH 2049 NOTE" instead |
| 2 | Rush-2-style cheat list: INSIDE-OUT CAR, KILLER RATS, LEVITATION, NEW YORK CABS, DO THE DEW, BURNING WRECK (WITH/WITHOUT SMOKE), GAME TIMER, DAMAGE, STUNTS / STUNT TRACK | feb, apr | a | apr TEXTE 0x1F44, 0x200E, 0x2059, 0x207D, 0x1FFC, 0x1ECF, 0x206B; none in the N64 ROM |
| 3 | Car tuning screen: MODEL, TORQUE, SUSPENSION, DURABILITY, WING SIZE, COLOR 1-3, engines (440 V8, TURBO V6/V8, HP 4 CYC, V10, FORMULA), LOOSE/TIGHT, HALF/FULL DRIFT, SLICKS, OFFRD | feb, apr | a | apr TEXTE 0x17C6 (WING SIZE), 0x18EF (TURBO V8), 0x194A (FULL DRIFT); none in N64 |
| 4 | Car body-class list: PICKUP, COMPACT, MUSCLE, MOBSTER, SEDAN, BANDIT, COUPE, EXOTIC, SPORTSTER | feb, apr | a | feb exe 0x69FB4 (apr 0x76558) |
| 5 | Stunt names: ROLL LEFT/RIGHT, MULTI AXIS, DANCE, 2 WHEELS SIDE/BACK/FRONT, STUNT FLOW | feb, apr | a | apr TEXTE 0x1B90, 0x1BAF, 0x16C4 |
| 6 | Battle setup: NUMBER OF PLAYERS, POINTS TO WIN, MINUTES TO BATTLE, BATTLE POINTS / MINUTES, NOBODY WINS! | feb, apr | a | apr TEXTE 0x1C7A, 0x1C88 |
| 7 | Mountain Dew sponsorship: DOTHEDEW / DOTHEDEWG2 world objects, "MOUNTAIN DEW LOGO" plus Pepsi-Cola trademark lines, "DO THE DEW!" in the default-name table | feb, apr | a | feb exe 0x65550, 0x66DF0, 0x64870, 0x62DDC |
| 8 | TIME TRIAL mode (feb); apr adds PRACTICE; by aug the mode is called GHOST RACE | feb, apr | a (renamed) | feb TEXTE 0x1A51; aug7 TEXTE 0x2353 |
| 9 | Placeholder and developer text: "... STATS GO HERE" (×5), "NOT YET FUNCTIONAL", "THERE IS NOTHING TO SEE HERE." / "MOVE ALONG...", "CIRCUIT REVIEW", "CONTINUE CIRCUIT" | feb, apr | a | apr exe 0x76B48, 0x76A10; feb exe 0x6A4E4 |
| 10 | Debug messages: allocator log ("Allocating %d bytes..."), "AHH...TARGETPATHS INDEX IS MESSED UP!!!", font/texture asserts, "Two path points at %d %d %d", audio errors; test objects TESTRAMP / TESTWALL | feb, apr | a (stripped in release) | feb exe 0x6544C, 0x659D8 |
| 11 | In-exe staff credits with roles, about 50 names | feb, apr | a (credits moved out of the exe later; not checked where) | feb exe around 0x6481C |
| 12 | PATHEDIT.ROM: OBJS container with MARKERS, MARKERS2, MARKERBG, HINTS, TRACKMAP, TRACKMAPBG8, SPEED. Not referenced by any exe string | feb (96 KB), apr (185 KB) | a + c (N64 PATH EDITOR item has no code, docs/055) | disc file; strings inside the file |
| 13 | Menu: WEB SITE / DEBUG / PATH EDITOR. Feb has DEBUG and PATH EDITOR, apr adds WEB SITE, aug adds EXIT GAME. Same order as the N64 menu text | all DC | c (N64: no code, docs/055 and 083). DC reachability not checked | aug7 TEXTE 0x22C8 / 0x22D8 / 0x22DE / 0x22EA; N64 menu text around inflated res0+0x23EA |
| 14 | Online: Planetweb browser on disc (`PWBROWSER/`, 193 files in apr, 439 in aug1); exe has `modem`, `dialloop_l`, `sg_dpldr.bin`, `RUSH@MIDWAY.COM`, `WWW.MIDWAY.COM`; PW.INI home URL is a Rush 2049 site (apr www.rush2049.com, aug1 a web.dreamcast.com host) | apr, aug1; exe refs also aug7 | b | apr exe 0x6C4C0 / 0xC55C8; aug7 exe 0x9831C, 0x9BE20, 0x107E70; PWBROWSER/PW.INI |
| 15 | Browser dev leftovers in `PWBROWSER/TEMPLATES/`: VIEWRACES.HTML (a per-track TRACK 1-6 "view races" page, apparently ghost or race viewing; **guess**), TIPSTRICKS art, Photoshop .PSD sources, TMP*.HTM files dated about 21 Jul 2000, a saved sega.com page, and a Midway Games West **internal** contact/intranet page | aug1 only | a (leftovers) | disc files |
| 16 | GINXFER.BIN / `\MANIFEST\MANIFEST.BIN` and `-auto` `-once` `-time` (Planetweb "Ginsu" app-switch loader: GINSU.INI names GINXFER.BIN as XferExecutable) | aug7 exe (the file itself is in aug1 PWBROWSER) | b | aug7 exe 0xA81DC, 0x9BEE0 |
| 17 | Partial Japanese TEXTJ: 38-51 entries in a 0xFF-escaped glyph encoding, the rest English. Never referenced (exes name only text d/e/f/g/i/s); the in-exe language list has no Japanese | all | x (DC-only, unused) | aug7 TEXTJ 0xD6E region; e.g. aug7 exe language list 0x9C0B8 |
| 18 | Cheats DEMOLITION BATTLE and RANDOM WEAPONS (OFF / AT START / ALWAYS); the rest of the list matches the N64 | aug1, aug7 | b | aug7 TEXTE 0x2CC1, 0x2CDA |
| 19 | New DC options: PAINT JOB, F TIRE / R TIRE, REARVIEW, INITIAL SETTINGS, MPH/KPH, DNF, FASTEN YOUR SEATBELT / PREPARE FOR BATTLE / GOOD LUCK | aug1, aug7 | b | aug7 TEXTE 0x1ED7, 0x227B, 0x2293, 0xDFB, 0xE10 |
| 20 | VMU: save file "RUSH 2049 PLAYER DATA", ghost save "GHOST SAVED AS %s ON VMU %s", VMU STATUS / MANAGE VMUS. aug7 (PAL) uses "VM" and "VIBRATION PACK"; aug1 (US) uses "VMU" and "JUMP PACK". Feb and apr have no save strings and still show the N64 Controller Pak text | aug1, aug7 | b (port of the N64 Controller Pak ghosts) | aug7 TEXTE "VM STATUS" etc. |
| 21 | Sound banks UNUSED1.KAT (1.5 MB) and UNUSED2.KAT (486 KB) on disc and referenced by name next to the real banks | apr, aug1 (exe refs in aug7 too) | x? (name suggests unused; not checked) | aug7 exe 0x97860 |
| 22 | `MidiDa.drv` referenced by every exe, never on any disc | all | x | e.g. aug7 exe string "midida.drv" |
| 23 | Music: retail DC exe lists 18 streams (Bassy, Flier, Garage, Hidden, High, Morning, Night, Noon, Robo, Speed, Starsky, Stunted, Sunset, TheRock, Trancey, Vice, Warrior, Wingey). N64 names 12 songs (Bassy, Garage, Night, Trancey, Seventies, Credits, Title, Retro, Stunted, Flier, Battle1, Battle2). Feb/apr used JungleBoogie, OhYeah, RatFinks, RollerCoaster; feb also has 5 unreferenced .STR files (BadStone, CherryTwist, HighRoller, Intermission, ShesMyPusher) | as stated | a (feb/apr songs), b (DC-only songs) | aug7 exe 0x979E8; file lists |
| 24 | PAL-only DEMO MODE label next to RUSH_SPLASH_A/B | aug7 | b (regional) | aug7 exe 0xA2770 |

Weapon and pickup names (the 10 cut pickup types) are in docs/069 §3 and are not
repeated here.

## File-list differences

Pattern counts. CAR*PJ* are paint-job files. `.ROM` (feb/apr) and `.LZS` (aug) are
treated as the same file. PWBROWSER is excluded.

| file / pattern | feb | apr | aug1 | aug7 (trimmed dump) | note |
|---|---|---|---|---|---|
| DM#, DM#PATH/ROAD/WORLDS | 10 | 10 | 8 | 1 | DM9/DM10, docs/069 |
| *PATHBACK for DM / STUNT / OBSTACLE | yes | yes | no | no | placeholder routes (docs/069); arena PATHBACKs not named by the apr exe |
| PATHEDIT | yes | yes | no | no | path-editor art, finding 12 |
| GAMTEXT{D,E,F,G,I,S} (88 KB each) | yes | yes | no | no | probably per-language in-game text images (a guess from the name; not inspected) |
| HUD, HUD1 → HUDBATTLE / HUDCOM / HUDLOGO / HUDMULTI / HUDSTUNT | old | old | new | new | HUD split by mode |
| TARGETS → TARGETSNOPAK, TARGETST1-6 | old | old | new | new | |
| COMICSANSMS*, MONACO18F, DUMMYFONT (prototype fonts) | yes | no | no | no | replaced by MENU/HUD/DIGIT fonts in apr |
| DEBUGFONT, TESTFONT | no | yes | yes | yes | referenced by the exe in every build after feb |
| LEGALFONT | no | yes | no | no | |
| PAKFONT | no | no | yes | no (trimmed?) | |
| SFX.KAT, MANATEE2.DRV | yes | no | no | no | feb audio layout |
| *.KAT banks (BATTLE, COMMON, ENGINES, FRONT, GAMECOMMON, RACE, TRACK3, UNUSED1/2) | no | yes | yes | partial | finding 21 |
| SG_DPLDR.BIN, MAIGO.BIN (14,856 B each), 2_DP.BIN (3.6 MB) | no | yes | yes | no | dial-up / browser support; MAIGO and 2_DP are not referenced by any exe string |
| PWBROWSER/ | no | 193 files | 439 files | no | finding 14 |
| LOGO.SFD, INTRO.SFD → MIDWAYLOGO.SFD, RUSHLOGO.SFD | LOGO | LOGO + INTRO | new pair | no | INTRO.SFD (9.8 MB, apr) not referenced by the apr exe |
| WARNING.DA → US_WARN.DA | old | old | new | new | |
| 0GDTEX.PVR | no | no | yes | yes | not referenced by name |
| TEXTJ | yes | yes | yes | yes | finding 17 |
| CAR#PJ# paint jobs | 0 | 0 | 156 | 24 | 13 cars × 12 paint jobs |
| .STR music | 14 | 9 | 18 | 1 | finding 23 |
| HIGHSCORE.ROM, SELCIRC, SELECT.ROM | no | no | yes | yes | |

Against the N64: the per-level files map one to one (TRACK1-6, DM1-8, STUNT1-4,
OBSTACLE1; docs/069). The DC-only content is DM9/DM10, the PATHBACK placeholders, the
CAR*PJ* paint-job files (the N64 builds paint jobs differently; not checked), the
browser, the movies and TEXTJ.

## Not done / caveats

- No code analysis. For WEB SITE, DEBUG, PATH EDITOR and EXIT GAME on the DC, it is
  unknown whether they can be selected. UNUSED*.KAT, 2_DP.BIN, MAIGO.BIN and
  0GDTEX.PVR are unclassified beyond "referenced or not".
- The Rush 2 attribution in findings 1-7 is an inference from "RUSH 2 NOTE" and the
  absence of these strings in the 2049 ROM. It was not compared against a Rush 2 ROM.
- GAMTEXT* and the PWBROWSER HTML beyond titles and URLs were not examined.
- A UTF-16LE scan of all four executables finds only a font character-set row and
  noise. TEXTJ's Japanese uses its own 0xFF-escaped encoding, not UTF-16.
