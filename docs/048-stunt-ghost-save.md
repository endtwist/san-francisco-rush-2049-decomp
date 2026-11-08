# 048 — Stunt scoring, ghost recording, controller-pak notes (M5 modes)

**Owner paths:** `gamecore/modes/`, `tools/modes/`, `docs/048-*`.
**Test:** `gamecore/modes/test.sh` (11 PASS lines, exit 0).

## Summary

| area | decompiled + validated | how validated |
|---|---|---|
| Stunt scoring | `stunt_award` 0x800C1B60, `stunt_detect_wheelie` 0x800C2004, `stunt_detect_endo` 0x800C220C | ROM code vs C diff (mipsemu), a live emulator landing capture, and a write watchpoint on the score |
| Ghost race | `ghost_frame` 0x800E5D64 (record + playback + PAL/NTSC rate fix-up) | ROM code vs C diff, a write watchpoint on the live ghost buffer, and the last frame of a real ghost race re-encoded from the car state |
| Controller pak | `pak_err_map` 0x800A1E94, `pak_str_encode` 0x800A150C, `pak_dirty_mark` 0x800A1DD4, `pak_dirty_next` 0x800A1C6C; host PFS reader | ROM code vs C diff, plus a player note the game wrote to an emulator .mpk, compared with the RAM cache |

That is 8 ROM functions, about 4.5 KB of MIPS, all T1 hand decomps. Static mapping covers the
rest of the pak manager and the other stunt detectors (see STATUS.md).

## 1. Method

1. **Private emulator harness** in `/tmp/m64-modes` (copies of the /tmp/m64ctl
   m64play + fakeinput with paths rewritten, plus its own config dir). The pak
   image goes to `/tmp/m64-modes/save/*.mpk`, so the shared Mupen64Plus save
   directory is never touched. Sources are in `tools/modes/harness/`.
2. **Found the code by observing the game.** No symbol names were trusted:
   - Stunt: drove STUNT 1 holding A, which jumped the centre ramp and did tricks
     (`docs/048-stunt-run.png`: BONUS X 2, trick icons, score 1770). Searched
     the dumps for 1770, which gave the per-player record word 0x80152040. A
     debugger write watchpoint on it fired at PC **0x800C1F20**, inside 0x800C1B60.
   - Ghost: GHOST RACE, Track 1 (`docs/048-ghost-race.png`). Diffing RDRAM dumps
     showed three byte streams growing by one byte per frame in a heap block
     (magic `FEDCBA98`, size 0xA540, fill `7FFF0BAD`). A write watchpoint fired at
     PC **0x800E6098**, inside 0x800E5D64.
   - Pak: jal xrefs to osPfs* (rom_symbols boundaries) lead to the cluster
     0x800A1A60..0x800A4508. Created a player "ABC" in the menu
     (`docs/048-player-note-created.png`), and the game wrote a note to the .mpk.
3. **Differential validation (`tools/modes/mipsemu.py`).** A small R4300
   interpreter runs the ROM's own machine code out of a de-swapped RDRAM dump on
   randomised inputs. The C port must produce byte-identical RDRAM slices.
   - The interpreter itself is validated against the real emulator. Debugger
     breakpoints at 0x800C1C70 (landing path entry) and 0x800C1FF4 (epilogue)
     captured the stunt records before and after a real landing. mipsemu, and
     the C port, reproduce the after-state exactly
     (`fixtures/stunt_land_live.bin`: best = total = 105).
   - Mutation checks: changing any bonus constant, comparison or the endo
     short-circuit shape in the C makes test.sh fail.

## 2. Stunt scoring (0x800C1B60 and the detectors)

**Per-player record** at `0x80152038 + p*0x78`. Field names are ours; offsets
and widths come from the instructions.

| off | type | meaning |
|---|---|---|
| 0x00 | s16 | active (set 1 on each award) |
| 0x02 | s16 | no-bonus flag (landing skips the scoring commit) |
| 0x04 | f32 | game clock (0x801543CC) at the last award |
| 0x08 | s32 | **best stunt** (0x80152040 for P1; the HUD and records table read it) |
| 0x0C | s32 | points of the stunt in progress |
| 0x10 | s32 | final points of the last stunt |
| 0x14 | s32 | **total stunt points** (score box) |
| 0x18/0x1C | s32 | type-change count / last type |
| 0x20/0x34/0x48 | s16[10] | per-type counts: this stunt / last stunt / cumulative |
| 0x60 | f32 | wing measure |
| 0x64/0x65 | u8 | wings bonus id (1 = NO WINGS X7, 2 = PARTIAL WINGS X2) / previous |
| 0x66/0x67 | u8 | bonus id (3..10 combo, 11..13 perfect) / previous |
| 0x68/0x6C | s32 | multiplier (starts 1) / shown copy |
| 0x70/0x74 | s32 | new-type count / landed flag |

**Trick types.** The string index is `264 + type` in the 0x8019D934 table:
0 BACK FLIP, 1 FRONT FLIP, 2 LEFT ROLL, 3 RIGHT ROLL, 4 SPIN, 5 TWIST,
6 2 WHEEL, 7 WHEELIE, 8 ENDO, 9 AIR TIME. Type 11 is the landing/commit.
- The mapping is confirmed independently. The type-7 detector (0x800C2004)
  tests wheel-pair heights, which is a wheelie, and string 271 is "WHEELIE".
  Bonus id + 271 gives the bonus strings exactly (3 → 274 "TRIPLE BONUS X10" …
  10 → 281 "PAPYRAY BONUS X1000", 11/12/13 → PERFECT SPIN/ROLL/FLIP).
- SPLIT (262) and TURNS (263) are record labels, not tricks.

**Scoring** (exact; jump tables 0x80123E94 and 0x80123EC4):
- Base points: 5 for types 0–4 and 7–9; 3 for types 5 and 6.
- The first award of a new type, after the first type, adds +1 to the multiplier.
- On landing, let n = the number of distinct types in the stunt.
  - Perfect bonus (spin +15, flip or roll +25) applies when there is at least
    one flip/roll/spin, the wing measure is ≤ 1.0, and the stunt was a single
    type (or that type plus air time).
  - Otherwise, a wings bonus applies: +7 if the wing measure is 0, +2 if it is ≤ 3.
  - If n ≥ 3, the combo bonus adds +10, +20, +40, +60, +80, +100, +500 or
    +1000, and the bonus id becomes n.
  - Then points × multiplier (if the multiplier is ≥ 2) are added to the total,
    and the best stunt is updated.
- Commit: the counts move to "last", the record resets, and the detector block
  `0x801569B8 + p*0x7C` is zeroed with its flags |= 0x15000000.

**Detectors.** WHEELIE and ENDO pay one award per 0.15 s after the first
0.25 s. The constants are rodata 0x80123EE4/E8 = 0x3E19999A, read from RDRAM.
- The ENDO start test has a different short-circuit shape:
  `((5EC<.75 || 5F0<.75) && 5F4>2.5) || 5F8>2.5`. It is reproduced exactly,
  and a "symmetric" rewrite fails 80 fixture cases.
- The detectors use car fields +0x5EC..0x5F8 (wheel measures) and the globals
  0x80157238, 0x8015F728 and 0x8015F730.

## 3. Ghost format (0x800E5D64)

The ghost is an **input recording**, replayed through the normal physics. It
has three parallel byte streams of `cap` frames each. The observed cap is
0x3714 = 14100 frames, about 235 s at 60 Hz. The heap block is 0xA540 = 3·cap + 4.

```
stream0[i] = car+0x731<<4 | car+0x732<<3 | (car+0x730 + 1)    gear+1 in bits 0-2
stream1[i] = (s8) round_half_away(car.f720 * 127)             steering
stream2[i] = (u32)(car.f72C*15+0.5)<<4 | (u32)(car.f728*15+0.5)   gas | brake nibbles
```
- Rounding: the nibbles use cvt.w.s with FCSR.RM = round-toward-zero plus the
  float→unsigned fix-up.
- Playback inverts this (`/127`, `/15`). At `idx == cap` it zeroes the controls.
- The ghost record is `**(*(*(0x80152698+car*4))+0x28)`:
  +5 s8 mode (<0 record, >0 play), +0x34 f32 recorded dt, +0x4C buffer,
  +0x50 index, +0x54 cap.
- Rate conversion: a 0.02 s (PAL) ghost played at 1/60 returns −1 when
  |framecount 0x80143FF4| % 6 == 2. A 1/60 ghost on another rate returns +1 when
  it is % 5 == 2.
- Live check: the real race dump had the record in mode −1, idx 1665 and cap
  14100. Frame 1664 = `03 00 F0` (gear field 2 → 3, steering 0, full gas while A
  was held), and it re-encodes exactly from car 0's fields.

## 4. Controller-pak notes

- **Identity:** game code `NRUE`, company `5D` (0x3544). Both are passed as
  immediates at the 0x800CC040 and 0x800CD104 call sites and match the .mpk.
- **Player note:** ext "P", name = pak_encode("RUSH2049" + player name),
  size 0x810 rounded up to 0x900 (9 pages).
  - The note is a byte-for-byte image of the game's RAM cache at 0x8028A580.
  - Its first 0x810 bytes follow the per-player profile layout
    (0x8013A028 + p*0x810; name at +0x0D). The header words +0x00..+0x0B
    (`00000001 00002409 009E0940` for "ABC") are **not yet decoded**.
- **Ghost note (static only):** ext "G", name = sprintf("%s%d%s", ?, ghost#+1,
  "B"|"F"). B/F is likely the track direction (backward/forward). The size is
  the heap-block size of the ghost object (0x8009731C).
- **Cache model:** each open note has a RAM image plus a 1-bit-per-32-byte dirty
  bitmap stored right after it. Its length in bytes is at pak-state slot +0x88
  (9 for the player note). The flush (0x800A1F18) writes the first dirty run
  and clears it, repeating until the bitmap is clean.
  - Quirk reproduced: an all-clean bitmap byte does not end a dirty run in
    `pak_dirty_next`.
- **Per-port pak state:** `0x80144030 + port*0x304`. OSPfs is at +0x0C, the
  status (from `pak_err_map`) at +0x74, and 16 note slots of 0x28 bytes at
  +0x84 (an osPfsFileState copy at +0x8C).
- **Error map:** PFS errors 0–11 map to {0,2,3,4,5,7,9,6,6,8,10,10}; anything
  else maps to 15.

## 5. Corrections to existing names

The decomp repo's `symbol_addrs.us.txt` is **wrong** for this range. Every one
of these calls osPfs*:

| address | name in symbol_addrs | what it actually is |
|---|---|---|
| 0x800A1A60 | RecordMaxPath | pak note state check |
| 0x800A1F18 | track_data_decompress | pak flush |
| 0x800A2680 | physics_velocities_P | calls osPfsDeleteFile / osPfsFreeBlocks |
| 0x800A2990 | drone_set_catchup | calls osPfsReadWriteFile |
| 0x800A2D4C | track_process_main | pak_create |
| 0x800A377C | track_render_process | pak manager (osPfsInitPak) |

- **Doc 040 §A.4.4 lists 0x800A377C as `track_render_process`; it is not.**
  Track-render work should start elsewhere.
- 0x800C2BE0 (named camera_scene_manager) is a stunt detector.
- The `stunt_*` and `audio_*` entries at 0x800E5000..0x800E6A00 are not real
  function starts. 0x800E5D64 is the ghost frame function.
- `docs/stunt_system.md`, `save_system*.md` and `replay_ghost_mapping.md` in the
  decomp repo contradict the ROM: wrong trick list, points and offsets, a 24-byte
  "ReplayFrame", and an "RSHV" save magic. Treat them as fiction.

## 6. Constraints / caveats

- In stunt_award, type 10 and types ≥ 12 make the ROM read an uninitialised
  stack word. The C uses `g_stunt_stale_points` and prints a STUB line. No ROM
  call site passes those types.
- The ROM calling conventions are non-standard:
  - stunt_award: a0 = type, t1 = player, clobbers s0.
  - Detectors: player in s1, clobber f20–f24.
  - pak_dirty_*: extra arguments in t1/t2/t3.
  The C uses normal parameters.
- In ghost_frame, the float→u32 "invalid" fix-up path (inputs ≥ 2^31) is
  written per the instruction sequence but not exercised (R4300 would trap).
- mipsemu does float ops in double and then rounds to single. That is exact for
  + − × ÷ on singles. sqrt is unused here.

## 7. Open items

1. **Ghost note on the pak:** finish a 3-lap ghost race in the emulator, save the
   ghost, and parse the "G" note. Then confirm whether the stored bytes are the
   raw streams (trimmed?) and what the first `%s` of the name is.
2. **Player-note header** (+0x00..0x0B) and the profile fields: write-watch the
   cache image at 0x8028A580 during "CREATE PLAYER" and after a race.
3. Remaining stunt detectors: 0x800C2430 (flips), 0x800C26C4 (spin),
   0x800C2944 (rolls), 0x800C2BE0 (twist / 2-wheel / air / landing),
   0x800C3578. The same mipsemu method applies.
4. The pak flush and create functions (0x800A1F18, 0x800A2D4C, 0x800A377C) need
   an osPfs host shim (core) before they can be ported.
5. Stunt HUD draw (strings 264+, bonus messages); results draw 0x80101D84.

## Artifacts

- Code: `gamecore/modes/{stunt,ghost,pak}.{c,h}`, `test_modes.c`, `test.sh`, `STATUS.md`.
- Fixtures: `gamecore/modes/fixtures/`. These are generated ROM-code cases, the
  live stunt capture, `pak_create.mpk0` (the emulator-written pak),
  `pak_create_ram.gcfx` and `ghost_live_gh10.gcfx`.
- Tools: `tools/modes/` (see README).
- Screenshots: `docs/048-stunt-run.png`, `docs/048-stunt-run2.png`,
  `docs/048-ghost-race.png`, `docs/048-player-note-created.png`.
- Savestates (not durable, in /tmp/m64-modes): `st_stunt_start.st`,
  `st_ghost_start.st`, `st_abc_created.st`.
