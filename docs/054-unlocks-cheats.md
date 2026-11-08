# 054 — Unlock system and cheats (decompiled)

**Code:** `gamecore/unlocks/` (`unlocks.c` progression, `cheats.c` codes and the
CHEATS screen; header `unlocks.h` holds every RAM address).
**Test:** `gamecore/unlocks/test.sh` (exit 0 = all pass, about 20 s).
**Tools:** `tools/unlocks/` (emulator harness `emu/`, fixture cutter `mkgcfx.py`).
**Captures:** `docs/054-captures/*.png` (mupen64plus, glide64mk2, same session as the
replay fixtures).

Ground rules (docs/040 A.2, B.4) apply: every table below was read from the ROM's
machine code or ROM data, and each claim has a validation artifact (last column, or
section 6). Anything only inferred is marked **inferred**.

## 1. Decompiled functions

All T1 (hand-written C on the core RDRAM mirror, `gc_r*/gc_w*`). Calls into other
subsystems (sound 0x80092360, UI element lists 0x800B37E8/0x800B358C/0x800B5F88/
0x800B8374, screen state 0x800B5570/0x800B557C) go through the `unl_call` seam;
with nothing installed they stub loudly (`GC_STUB`).

| ROM | size | C | what |
|---|---|---|---|
| 0x800F2A28 | 2728 B | `unl_recompute` | rebuilds every per-player unlock array from the profile + cheats |
| 0x800F7564 / 0x800F7644 | 76 / 88 B | `unl_any_circuit` / `unl_any_track` | any active player has it |
| 0x800F75B0/75D0/75EC/7604/7620 | ~32 B each | `unl_{frame,tire,trans,engine,car}_unlocked` | per-player array reads (car select) |
| 0x800F6040..0x800F60E4 | block | `unl_snapshot` | copy arrays to the "before the race" snapshot |
| 0x800F6234..0x800F63F0 | block | `unl_diff_new` | flag players whose arrays changed (selects the CONGRATULATIONS screen) |
| 0x800B78A4 | 76 B | `unl_bitcount` | popcount of the low n bits (coin counting) |
| 0x800A1910 | — | `unl_memcmp` | byte compare |
| 0x800CCFC8..0x800CD01C | block | `unl_name_cheat` | developer-name backdoor in the profile loader 0x800CCEFC |
| 0x8038F648 (ovl1) | 236 B | `unl_cheat_code_step` | button-code matcher |
| 0x803909C0..0x803909DC (ovl1) | block | `unl_main_menu_code_tail` | main menu feeds the matcher with the CHEATS-menu code |
| 0x8039C910 (ovl1) | 1844 B | `unl_cheats_screen` | CHEATS screen, one call per frame (screen state 0x2000) |
| 0x8039B120 (ovl1) | 244 B | `unl_circuit_progress` | placing in a circuit opens the next one immediately |

Validation for every row: ROM differential oracle (section 6.1), byte-identical
8 MB RDRAM, identical callee sequence, 81/81 listed ROM branch targets executed.

## 2. Cheats

### 2.1 Getting the CHEATS menu

* **Code on the main menu:** hold **L + R + C-Up + C-Right** and press **Z**
  (code record 21 at ovl1 0x803B41D4, armed by 0x803903D0 on main-menu entry).
  This sets byte 0x801164A1 and a CHEATS item appears under VIDEO
  (`docs/054-captures/s01_main_before.png` vs `s02_main_after.png`; emulator frame
  1205; replay check B1).
* **Developer name backdoor:** when a controller-pak player profile whose name is
  `000F1CC5 EJK` (ROM string at 0x801211CC, compared with strcmp 0x8008AD04) is
  loaded, 0x800CCEFC switches the CHEATS item on and sets ALL CARS, ALL TRACKS and
  ALL PARTS to 1 (plus 0x801148E4 = 1, read by the results flow 0x800F64D4).
* Cheat state is **not saved**: the switches are zeroed by the defaults init
  0x800DE45C (one caller, 0x800EED3C) and are not part of the 0x810-byte profile
  (no reader/writer outside the CHEATS screen, the UI and that init — xref scan
  of main + ovl1). **inferred** from the xref scan.

### 2.2 The CHEATS screen

21 items, all listed from the start; an item's value can be changed (D-Left /
D-Right) only after its own code has been entered while it is highlighted
(`revealed[i]`, s8 at 0x8011648C+i). D-Up/D-Down move (wrap 0..20) and re-arm the
matcher with that item's code; B or START leave to screen state 0x10; abort flag
0x80157244 leaves to state 4. The screen keeps an s16 mirror `value[i]` at
0x801164A4 + 2i; the real switch is a game global.

**Code matcher (0x8038F648).** Record = `u8 len; u32 hold[20] @+4; u32 press[20]
@+0x54` (0xA4 bytes, game button bits). Step i passes on the frame where every
`hold[i]` button is held, every `press[i]` button is newly pressed, and no other
button is pressed or held. Any other new press resets to step 0, as does more
than **1.0 s** between steps (deadline 0x803B427C vs game clock 0x8002EB90).
Below, "hold X Y" = keep X held and press Y; steps are separated by commas.

| # | label (values) | code | switch written | readers (xref, main segment) |
|---|---|---|---|---|
| 0 | CAR COLLISIONS (ON / OFF) | hold L Z, hold R Z, hold L Z, hold R Z | s8 0x8017A4D8 (0 = ON) | 0x800CED3C |
| 1 | CONE MINES (OFF / ON) | hold Z C-Down, hold L C-Left, hold R C-Up, hold Z C-Right | s8 0x8013FECC | 0x800B338C, 0x8010DCFC |
| 2 | CAR MINES (OFF / ON) | hold L+R Z, hold C-Down+C-Left Z, hold C-Up+C-Left Z, hold C-Up+C-Right Z | s8 0x8013FECD | 0x80093B20, 0x800B338C, 0x8010DCFC |
| 3 | TRACK ORIENTATION (NORMAL / UPSIDE-DOWN) | hold L+R C-Right, hold L+R C-Left, hold L+R C-Up, hold L+R C-Down, hold L+R Z | mirror only, s16 0x801164AA | 0x800FB2C8 |
| 4 | AUTO-ABORT (OFF / ON) | C-Left, C-Up, C-Right, C-Down, Z, L, R, Z, Z | s8 0x801403D0 | 0x800CF69C |
| 5 | SUPER SPEED (OFF / ON) | Z, hold L+R Z, C-Down, hold L+R C-Down, C-Up, C-Up, C-Up | s8 0x801427A1 | 0x800CF374, 0x800D000C, 0x800D0424 (car integrator), 0x800D1004 |
| 6 | INVINCIBLE (OFF / ON) | C-Right, L, R, R, L, hold C-Down+C-Left Z | s8 0x80142B00 | 0x800E0B20 |
| 7 | INVISIBLE CAR (OFF / ON) | C-Up, C-Down, C-Left, C-Right, L, R, Z | s8 0x80140418 | 0x8008D120, 0x8008D93C, 0x80091874, 0x800924F4, 0x800930A4, 0x80093B20 |
| 8 | INVISIBLE TRACK (OFF / ON) | C-Right, C-Right, hold L+R C-Left, C-Left, C-Left, hold L+R C-Right | s8 0x8014061A | 0x8009EBC0 |
| 9 | BRAKES (ON / OFF) | C-Down, C-Down, hold L+R C-Up, C-Up, C-Up, hold L+R C-Down | s8 0x8013F2FC (0 = ON) | 0x800E6460 |
| 10 | SUPER TIRES (OFF / ON) | Z, Z, Z, L, R, C-Up, C-Up, C-Left, C-Right, C-Down | s8 0x80142DB0, ON = **2** | 0x800BCBB8 (tire force, `== 2` picks constant 0x80123E1C), 0x800E23A4 |
| 11 | MASS (NORMAL / HEAVY / MASSIVE) | hold R C-Down, hold L C-Up, hold R C-Left, hold L C-Right | s8 0x80143F1C (0..2, wraps) | 0x800D0B14 (car mass setup) |
| 12 | SUICIDE MODE (OFF / ON / HUMANS) | hold R C-Right, hold R C-Up, hold R C-Left, hold R C-Down, hold L C-Down, hold L C-Left, hold L C-Up, hold L C-Right | s8 0x8017A634 (0..2) | 0x800CE358, 0x800FD9F8 |
| 13 | BATTLE PAINT SHOP (OFF / ON) | Z, Z, Z, C-Down ×3, C-Left ×3, C-Right, C-Up, C-Left, C-Down | mirror only, s16 0x801164BE | ovl1 car select 0x8039D494, 0x8039EF08, 0x803A1EAC |
| 14 | ALL CARS (OFF / ON) | C-Left ×3, C-Up ×3, C-Right ×3, C-Down ×3, hold L+R+C-Up+C-Down+C-Left+C-Right Z | mirror only, s16 0x801164C0 | `unl_recompute` |
| 15 | ALL TRACKS (OFF / ON) | hold L+R+C-Up+C-Right Z, hold L+R+C-Down+C-Left Z, hold L+R+C-Up+C-Left Z, hold L+R+C-Down+C-Right Z | mirror only, s16 0x801164C2 | `unl_recompute` |
| 16 | ALL PARTS (OFF / ON) | hold L+R Z, C-Down, C-Up, C-Left, C-Right, hold L+R Z | mirror only, s16 0x801164C4 | `unl_recompute` |
| 17 | RESURRECT IN PLACE (OFF / ON) | hold Z C-Down, hold Z C-Right, hold Z C-Up, hold Z C-Left, hold Z R, hold Z L | s8 0x801407B0 | 0x800D3B28 |
| 18 | FRAME SCALE (0..3) | C-Left, C-Left, hold L+R C-Right | s8 0x801613AB (0..3, wraps) | 0x800E8CB8, ovl1 0x80390DCC, 0x803A5358 |
| 19 | TIRE SCALING (OFF / ON) | hold Z+C-Down+C-Left R, hold Z+C-Up+C-Right L, Z, Z, Z | s8 0x801407D0 | ovl1 0x8039D494, 0x803A0FD8 |
| 20 | FOG COLOR (NORMAL, BLACK, RED, GREEN, BLUE, YELLOW, WHITE, ORANGE, PINK) | hold C-Up+C-Right L, hold C-Down+C-Left R, C-Right, C-Left, C-Right, C-Left | s8 0x801427A0: 0 = NORMAL, colour k (1..8) stored as **k + 18** | 0x800FB2C8 |

Labels: English string table res000 (ROM 0x2F4E0), checked in order by the test.
"Readers" are the functions that load the switch (xref scan); what each reader does
with it is **not** decompiled here — the effect column is the menu label only.
ALL CARS / ALL TRACKS / ALL PARTS act at the next `unl_recompute` (results flow),
not immediately.

Quirk (ROM, reproduced): the screen's init copies the fog byte into the mirror
without removing the +18 offset, so `value[20]` reads 0 for any stored colour until
the item is changed (ROM 0x8039C9F4..0x8039CA18).

## 3. Progression unlocks (`unl_recompute`, 0x800F2A28)

Per-player arrays (u8, 1 = unlocked), player p at base + p*n:

| array | addr | n | indices |
|---|---|---|---|
| tracks | 0x80150DD8 | 19 | 0-5 TRACK1-6, 6-13 DM1-8 (battle), 14-17 STUNT1-4, 18 OBSTACLE |
| cars | 0x80150E30 | 13 | CAR1-13 |
| circuits | 0x80150E88 | 4 | BEGINNER, INTERMEDIATE, ADVANCED, EXTREME |
| transmissions | 0x80150EB8 | 8 | see 4 |
| engines | 0x80150ED8 | 9 | |
| tires | 0x80150F00 | 5 | |
| frames | 0x80150F40 | 6 | |

The results flow 0x800F5F90 does snapshot → recompute → diff; a changed array
shows "CONGRATULATIONS! YOU JUST UNLOCKED:" (strings 0x8019E280..), with the hint
lines PLACE IN CIRCUITS TO UNLOCK RACE TRACKS / EARN STUNT POINTS… / EARN BATTLE
POINTS… / PLACE IN CIRCUITS TO UNLOCK MORE CIRCUITS / COLLECT COINS TO UNLOCK
CARS / ACCUMULATE MILES TO UNLOCK CAR PARTS.

### 3.1 Every unlockable and its condition

Coins: each race track record has a u16 coin word (2 × 8 coin flags: low byte and
high byte), each stunt track too. Counts below are set bits summed over the 6 race
tracks (max 48 per byte) or the 4 stunt tracks (max 32 per byte). The two bytes are
presumably the two coin kinds; which colour is which is **not checked**.

**Cars** (names: pointer table 0x80110D70 indexed by the car-select car index;
that this index equals the unlock-array index is **inferred** from the car-select
code, 0x803A1AE4 / 0x803A4E38):

| idx | name | condition |
|---|---|---|
| 0-5 | FORMULA 1, 8-BALL, ROCKET ZX, MAGNUM, SUPER GT, BRUISER | always |
| 6 | LOCUST LX | race coins, low byte ≥ 48 (all) |
| 7 | GX-2 | race coins, high byte ≥ 24 |
| 8 | MINI XS | race coins, high byte ≥ 36 |
| 9 | VENOM | stunt coins, low byte ≥ 32 (all) |
| 10 | CRUSHER | stunt coins, high byte ≥ 16 |
| 11 | EURO LX | stunt coins, high byte ≥ 24 |
| 12 | PANTHER | every coin: race low 48, race high 48, stunt low 32, stunt high 32 |
| all | — | ALL CARS cheat (value == 1) |

**Tracks:**

| track | condition |
|---|---|
| TRACK1-4, DM1-4, STUNT1 | always |
| TRACK5 | place in the BEGINNER circuit (any of the 3 placing words at profile +0x68A/+0x68C/+0x68E nonzero), or this session's circuit flag 0x80150F7D |
| TRACK6 | place in INTERMEDIATE (+0x6A6..+0x6AA) **and** Expansion Pak present (0x80156994); session flag 0x80150F7E |
| STUNT2 / 3 / 4 / OBSTACLE | total stunt points (4 × s32 at +0x518 + 0x40k) ≥ 100 000 / 250 000 / 500 000 / 1 000 000 |
| DM5 / 6 / 7 / 8 | total battle points (8 × u16 at +0x614 + 0xCk) ≥ 100 / 250 / 500 / 1000 |
| all 19 | ALL TRACKS cheat |

**Circuits:** BEGINNER always; INTERMEDIATE = place in BEGINNER; ADVANCED = place
in INTERMEDIATE, Expansion Pak only; EXTREME = place in ADVANCED, or, without the
pak, place in INTERMEDIATE (ADVANCED is skipped). Session flags 0x80150F7C+k keep a
circuit opened by `unl_circuit_progress` (0x8039B120, applied to player 0 when the
standings are shown) until the profile is saved. ALL TRACKS also opens all 4
circuits. Without the pak TRACK6 can only come from the ALL TRACKS cheat.

**Car parts** (miles = Σ of the 12 s32 mileage words at profile +0xE4 + 0x60k,
divided by 10, truncating; names in string order, index mapping **inferred** from
the string order matching the array sizes):

| part | always | ≥ miles |
|---|---|---|
| transmissions | AUTOMATIC, MANUAL | SPORT AUTO, SPORT MAN. 200; PRO AUTO, PRO MAN. 500; BATTLE, BATTLE MAN. never (6, 7 forced 0, even with ALL PARTS) |
| engines | 3.2L HP V6, TURBO 350, 6.2L V8 | 5.0L HP V6 250; TURBO 400 500; 7.0L V8 800; 6.5L HP V8 1200; TURBO 500 1600; 8.0L V10 2000 |
| tires | RADIALS | ALL TERRAIN 100; SLICKS 300; OFF ROAD 600; PRO SLICKS 1200 |
| frames | LIGHT, STANDARD, HEAVY | LT. ALLOY 150; STD. ALLOY 400; HVY. ALLOY 700 |
| all | — | ALL PARTS cheat (except BATTLE / BATTLE MAN.) |

ROM quirks reproduced bit-exactly: (a) with ALL TRACKS on and no Expansion Pak,
"ADVANCED locked" is written once after the player loop, to index [n][2] — a player
slot past the active ones — so ADVANCED stays **open** for every real player;
(b) the car loop re-reads the player count each pass; (c) a player slot without a
profile keeps its previous car/part arrays (only tracks are reset).

## 4. What car parts change, and where the assets are

* **Physics, not models.** The selected part index lands in the car-type bytes and
  indexes main-segment float tables:
  * transmission (car +0x9): gear ratios 0x80110EC0, 8 rows × 6 (neutral, 1-4,
    reverse) — AUTO/MAN {3.1, 1.78, 1.29, 1.0}, SPORT {…, 1.30, 1.02}, PRO {…, 1.25,
    0.98}, BATTLE {…, 1.40, 1.10}; read by 0x800E2C70. Per-gear multiplier table
    0x80110F80 (8 × 6) read by 0x800BCBB8. Row count 8 = transmissions; checked
    against the ROM by the test.
  * engine (car +0xC, **inferred** from 9 rows): 0x80111130 [9][3] = 1.0, 1.0, 1.0,
    1.03, 1.06, 1.10, 1.13, 1.16, 1.20 (0x800BCBB8); 0x801110C4 [9][3] = 2.2..2.6
    (0x800E2D18). Second index car +0xB has 3 columns (probably handling
    NORMAL/ADVANCED/EXTREME, **inferred**).
  * tires (car +0xD, **inferred** from 5 rows): 0x801111E0 [5][3] (all 0.2,
    0x800D0A34) and 0x8011121C [5] = {1.0, 0.9, 0.8, 1.0, 1.0} (0x800D0BA0).
  * frames: table not located (open item).
  Tables are in the deflated gamecode (ROM 0xB0CB10 → 0x80086A50).
* **Showcase models only in the garage.** Car select draws ENGINE01-05G1,
  FRAME01-03G1, TIRE01-04G1, TRANS01-02G1 part meshes (docs/030) from resource
  **res056_fe_garage** (ROM 0x34E680, deflate OBJS; found by inflating all 183
  resources and searching the names). No race-model or texture swap per part was
  found: the race car is CAR<n>FRAME1 + wheels (docs/050).
* Per-car part choices are saved in the profile: byte at +0x744 + car*0x10 + option
  (option 1 engine, 2 tires, 3 frame as used by car select 0x803A17B4..; accessors
  0x800CDA60 get / 0x800C7578 set).

## 5. Save fields (player profile)

Profile = 0x810-byte player note body at 0x8013A028 + p*0x810, reached through
slot 0x8014A118 + p*0x4C: +0x48 → X, *X → Y, *(Y+0x2C) → Z, *Z = record (Z == 0: no
profile). Player name at Y+0x14.

| offset | type | meaning |
|---|---|---|
| +0x0E4 + 0x60k, k<12 | s32 | mileage (×10) |
| +0x0E8 + 0x60t, t<6 | u16 | race track coin flags (2 × 8) |
| +0x518 + 0x40k, k<4 | s32 | stunt points |
| +0x548 + 0x40k, k<4 | u16 | stunt track coin flags |
| +0x614 + 0xCk, k<8 | u16 | battle points (DM1-8) |
| +0x68A / +0x6A6 / +0x6C2 | u16 × 3 | BEGINNER / INTERMEDIATE / ADVANCED placings |
| +0x744 + 0x10c + o | s8 | per-car option choice |

The unlock arrays themselves are not saved: they are recomputed from these fields.

## 6. Validation artifacts

1. **ROM differential oracle** (`test/oracle.c` + `test/mipsi.c`, interpreter
   copied from gamecore/physics). The original MIPS code of every function in
   section 1 runs from `fixtures/base_carselect.gcfx.gz` (car-select RDRAM; its
   code bytes are checked equal to the ROM, see 3.) against the C on the same
   start state: 53 158 cases (bitcount 400, recompute 1500 random profiles incl.
   missing profiles / negative mileage / all cheat combinations, queries 700, code
   step 3000, CHEATS screen 200 sessions × 160 frames, main-menu tail 800, circuit
   progress 600, backdoor 70, snapshot/diff 1200). PASS = whole 8 MB RDRAM
   identical + return values + callee sequence; 81/81 listed branch targets hit.
   Mutation check: changing the 1.0 s code timeout or one mileage threshold makes
   the oracle (and, for the timeout, the replay) fail.
2. **Emulator replay** (`test/replay.c`). `tools/unlocks/emu/m64ul.c` drives
   mupen64plus 2.6 frame by frame with `cheats_script.txt` (generated from the ROM
   code records by `gen_script.py`): main-menu code, open CHEATS, enter the codes
   of items 0, 6, 14, 20 and change them, exit. The logged per-frame inputs
   (`fixtures/emu_cheats.trace.gz`) are fed to the C from the dumped states
   `emu_s01`/`emu_s04`; after each of 98 main-menu frames and 1029 CHEATS-screen
   frames all cheat state words equal the emulator's, and the final bytes equal the
   `emu_s02`, `emu_s05`, `emu_s06` dumps. One frame needs reconstruction: on the
   exit frame the next screen clears the input words before the harness samples
   them, so that frame's inputs are taken from its neighbours (documented in the
   test).
3. **Static ROM checks** (`test/replay.c` part A). Gamecode, ovl1 and res000 are
   inflated from the .z64 itself; all 22 code records decode to the table in 2.2;
   the oracle fixture's code table, `unl_recompute` and `cheats_screen` bytes equal
   the ROM; labels and part names occur in the order used; backdoor string; gear
   table values.
4. **Screens:** `docs/054-captures/` s01 (main menu, no CHEATS) → s02 (after the
   code, CHEATS item shown) → s04 (CHEATS screen) → s05 (ALL CARS ON, CAR
   COLLISIONS OFF, FOG COLOR RED after entering the codes) → s06 (back on the main
   menu).

## 7. Open items

* The effect of each switch inside its reader functions (table 2.2 lists the
  readers; only SUPER TIRES' `== 2` test in 0x800BCBB8 was read).
* Circuit codes: strings CIRCUIT CODE / WRITE IT DOWN! / ENTER CODE (0x8019E396,
  0x8019FF28) show a password system for circuits; not decompiled.
* Frame-part physics table; the engine/tire field mapping (+0xC/+0xD) is from row
  counts only; the car index → name mapping and part-name order are inferred.
* Coin colours of the low/high coin bytes.
* The full results flow 0x800F5F90 and the unlock screen drawing are only covered
  for their snapshot/diff blocks.
