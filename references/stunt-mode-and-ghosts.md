# Stunt mode and ghosts

Two modes that do not follow the normal race rules. Stunt mode (game mode 4) scores tricks in
the four stunt arenas; this file covers the arenas, the obstacle course, the trick detectors
and the scoring. Ghost races (game mode 2) race against a recording of earlier driving; this
file covers the recording format and how it is played back. Lap racing is in `race-rules.md`;
how the arena data is stored is in `tracks-and-roads.md`.

Code: `game/modes/stunt.c`, `stunt_award.c`, `stunt_detect_*.c`, `stunt_abort.c`,
`game/race/stunt_frame.c`, `game/race/replay.c`, `game/modes/ghost.c`, and the ghost set-up in
`game/race/race_load.c`.

## Stunt arenas and the obstacle course

| venue index | arena | ROM stream | triangles | instances | textures |
|---|---|---|---|---|---|
| 14 | STUNT 1 | 0x812BE0 | 3,172 | 45 | 26 |
| 15 | STUNT 2 | 0x823B10 | 3,446 | 49 | 26 |
| 16 | STUNT 3 | 0x833840 | 3,412 | 57 | 25 |
| 17 | STUNT 4 | 0x84B5B0 | 4,035 | 49 | 39 |
| 18 | OBSTACLE | 0x864F40 | 11,769 | 25 | 52 |

The venue index is s8 0x8014978C. Indices 19 and 20 show TRACK 1 and TRACK 2 again. The ROM
stream column is where each arena's level stream starts (raw deflate); its placement table
header carries the arena's name (STUNT1 .. STUNT4, OBSTACLE1).

What else the arenas contain:
- each stunt arena has 8 GOLDCOIN and 8 SILVERCOIN objects, counted by the HUD's two 0/8
  counters; STUNT 3 also has 8 CACTUS objects. These come from shared object catalogs, not the
  arena's own placement table;
- the obstacle course has a rolling spiked mace, an animated object that is not in the
  placement table;
- the skies (SKYSKY) are drawn by the frame display list, not as part of the arena mesh;
- some geometry is drawn untextured, shaded by vertex colour only (OBSTACLE 134 triangles,
  STUNT 1 one, STUNT 4 two). On the obstacle course this includes part of the tunnel wall next
  to the start. See `display-lists-and-textures.md` for how it is drawn.

How they are reached:
- the stunt arenas through STUNT on SELECT MODE (mode 4). The screens go: mode track select,
  car select, then the stunt race screen;
- STUNT 1 also loads as a SINGLE RACE venue, with the same mesh. STUNT 2 to 4 forced into a
  SINGLE RACE stop after car select;
- the obstacle course through OBSTACLE on SELECT MODE (mode 5). It is a 3-lap course
  ("LAP 1/3" on the HUD) with the two 0/8 coin counters. It also loads when venue 18 is forced
  into a SINGLE RACE (mode 0), a combination the menus never produce.

Only STUNT 1 is open on a fresh Controller Pak or without one. The SELECT TRACK screen moves
only over unlocked venues. `unl_recompute` (0x800F2A28, `game/unlocks/unlocks.c`) opens the
others from the total stunt points, the sum of the four per-arena s32 totals in the player
profile (+0x518 + 0x40 x arena):

| arena | total stunt points needed |
|---|---|
| STUNT 2 | 100,000 |
| STUNT 3 | 250,000 |
| STUNT 4 | 500,000 |
| OBSTACLE | 1,000,000 |

The ALL TRACKS cheat opens them too (`unlocks-and-cheats.md`).

## The stunt frame

In stunt mode `race_stunt_frame` (0x800C2BE0, `game/race/stunt_frame.c`) runs every frame in
place of the checkpoint check and the drone catch-up. For each local player it:
- counts the wheels on the ground (a wheel is down when its visual code at car+0x61C.. is not
  8) and the airborne state;
- reads the car's angular rates;
- runs the trick detectors (roll, spin, flip, endo, wheelie);
- runs three checks written inline: the twist check (type 5), two-wheel driving (type 6, one
  award per 0.15 s after the first 0.25 s) and air time (type 9, one award per second beyond
  5 s);
- gives the landing (type 11, which closes the combo) 1 s after landing with a combo open.

A wrecked or respawning car has its trick flags reset to 0x15000000. When the race-over flag
is set, a landing timer (0x8016139C) restarts while any player still has a trick in progress;
once none does, after 2.69 s it sets the round-over flag at 0x80152738.

In stunt mode the integrator also keeps an Euler angle sum at car+0x2E0 (`car-physics.md`).

## Trick detectors

| type | trick | detector |
|---|---|---|
| 0 | BACK FLIP | `stunt_detect_flip` 0x800C2430 |
| 1 | FRONT FLIP | `stunt_detect_flip` |
| 2 | LEFT ROLL | `stunt_detect_roll` 0x800C2944 |
| 3 | RIGHT ROLL | `stunt_detect_roll` |
| 4 | SPIN | `stunt_detect_spin` 0x800C26C4 |
| 5 | TWIST | inline in `race_stunt_frame` |
| 6 | 2 WHEEL | inline in `race_stunt_frame` |
| 7 | WHEELIE | `stunt_detect_wheelie` 0x800C2004 |
| 8 | ENDO | `stunt_detect_endo` 0x800C220C |
| 9 | AIR TIME | inline in `race_stunt_frame` |
| 11 | landing (closes the combo) | `race_stunt_frame`, `stunt_abort` |

The trick names are strings 264 + type in the string table at 0x8019D934. Strings 262 (SPLIT)
and 263 (TURNS) are record labels, not tricks.

**Flips, rolls and spins.** Each detector watches one axis: x for flips, z for rolls, y for
spins. While the car is airborne and that axis's angular rate is the largest of the three, it
starts tracking (detector flags 64, 32 and 16), adding the car's three angular rates to the
player's running x, y and z totals every frame. Tracking stops when another axis's total grows
too large or the car lands. When the tracked total is within a window around a full turn it
awards the trick: a positive x total is a back flip and a negative one a front flip; a positive
z total is a right roll and a negative one a left roll. It then subtracts a turn from that total
and zeroes the other two.

**Wheelie and endo.** These watch the wheel measures car+0x5EC..+0x5F8 and the globals
0x80157238, 0x8015F728 and 0x8015F730. A wheelie starts when the rear wheels carry the load and
the front ones are light; an endo is the reverse. The endo start test is
`((5EC < 0.75 || 5F0 < 0.75) && 5F4 > 2.5) || 5F8 > 2.5` (car offsets), and its exact
short-circuit shape matters. Each pays one award per 0.15 s after the first 0.25 s, once it
ends or the car lands. The 0.15 s constant is at 0x80123EE4 / 0x80123EE8.

Detector state is a 0x7C-byte block per player at 0x801569B8 + player x 0x7C.

## Stunt scoring

`stunt_award` (0x800C1B60, `game/modes/stunt_award.c`) records one trick. The per-player stunt
record is at 0x80152038 + player x 0x78:

| offset | type | meaning |
|---|---|---|
| 0x00 | s16 | active (set to 1 on each award) |
| 0x02 | s16 | no-bonus flag (the landing skips the scoring commit) |
| 0x04 | f32 | race clock (0x801543CC) at the last award |
| 0x08 | s32 | best stunt (0x80152040 for player 1; the HUD and records read it) |
| 0x0C | s32 | points of the stunt in progress |
| 0x10 | s32 | final points of the last stunt |
| 0x14 | s32 | total stunt points (the score box) |
| 0x18 / 0x1C | s32 | type-change count / last type |
| 0x20 / 0x34 / 0x48 | s16[10] | per-type counts: this stunt / last stunt / cumulative |
| 0x60 | f32 | wing measure |
| 0x64 / 0x65 | u8 | wings bonus id (1 = NO WINGS X7, 2 = PARTIAL WINGS X2) / previous |
| 0x66 / 0x67 | u8 | bonus id (3..10 combo, 11..13 perfect) / previous |
| 0x68 / 0x6C | s32 | multiplier (starts at 1) / shown copy |
| 0x70 / 0x74 | s32 | new-type count / landed flag |

Rules (jump tables at 0x80123E94 and 0x80123EC4):

- Base points: 5 for types 0 to 4 and 7 to 9; 3 for types 5 (twist) and 6 (two-wheel); 0
  for the landing.
- Multiplier: each new type after the first adds 1 to the multiplier.
- On landing, with n = the number of different types in the stunt:
  - PERFECT bonus (spin +15, flip or roll +25) when the stunt has a flip, roll or spin, the
    wing measure is at most 1.0, and the stunt was that one type alone (or that type plus air
    time). Bonus ids 11, 12, 13 are PERFECT SPIN, PERFECT ROLL, PERFECT FLIP.
  - Otherwise the wings bonus: +7 (NO WINGS) when the wing measure is 0, +2 (PARTIAL
    WINGS) when it is at most 3.
  - Combo bonus for 3 or more types: +10, +20, +40, +60, +80, +100, +500 or +1000 for 3
    to 10 types; the bonus id becomes n.
  - The points are multiplied by the multiplier when it is 2 or more, added to the total, and
    the best stunt is updated.
- Commit: the counts move to the "last" fields, the record resets, and the player's
  detector block is zeroed with its flags set to 0x15000000.

The bonus strings are 271 + bonus id: 3 gives 274 "TRIPLE BONUS X10" up to 10, which gives 281
"PAPYRAY BONUS X1000"; 11, 12, 13 give the PERFECT SPIN, ROLL and FLIP strings.

`stunt_abort` (0x800C3578) ends a combo early: it marks the record done (+2 = 1), awards the
landing if the combo has any tricks, and clears the detector block. A reset request or a
respawn in stunt mode calls it.

The stunt score text is drawn by `stunt_score_hud` (0x80392894) in the battle overlay, which
is resident in every race (`battle-mode.md`).

An example from play: driving STUNT 1 holding gas jumps the centre ramp and scores tricks
with BONUS X 2, for 1,770 points.

## Ghost races

A ghost is an input recording, not a recording of positions. Playback feeds the recorded
controls back into the normal physics, which repeats the drive exactly.

### Recording and playback

The frame function is 0x800E5D64 (`ghost_frame` in the function list), shipped as
`race_replay_step` in `game/race/replay.c`. The sim step calls it for each local player in game
mode 2:
- it writes the tick length to the caller's dt and returns n;
- n < 0 skips the player this tick;
- otherwise the car's tick counter car+0x710 += 1, its step car+0x718 = dt and its clock
  car+0x714 = car+0x710 x dt;
- n > 0 steps the car twice this tick.

A ghost record is reached as `**(*(*(0x80152698 + car x 4)) + 0x28)`:

| offset | meaning |
|---|---|
| +0x05 | s8 mode: below 0 records, above 0 plays back |
| +0x06 | track |
| +0x07 | mirror flag |
| +0x08 | car |
| +0x09 | a profile value |
| +0x0A | 12 bytes of the car setup |
| +0x16 | 13 bytes of the profile name |
| +0x28 | 8 bytes from the profile |
| +0x30 | the venue's best-time word from the profile |
| +0x34 | f32 tick length when recorded |
| +0x4C | stream buffer |
| +0x50 | current index |
| +0x54 | capacity in frames |

Each frame is three bytes, one in each of three parallel streams of `capacity` bytes:

```
stream0[i] = car+0x731 << 4 | car+0x732 << 3 | (gear car+0x730 + 1)    gear + 1 in bits 0..2
stream1[i] = (s8) round_half_away(steering car+0x720 x 127)
stream2[i] = gas nibble << 4 | brake nibble
             nibble = (u32)(value x 15 + 0.5), converted with round toward zero
```

Playback reverses this (steering / 127, pedals / 15). At index == capacity it zeroes the
controls. A finished (locked) car is not recorded.

The buffer is a heap block of 3 x capacity + 4 bytes. The capacity is set when the race loads:
(the track's ghost-race time limit, from the table at 0x80111754, + 10 s) x the tick rate
(60.0 at 0x8002AFB4). The same table gives the ghost race's deadline (`race-rules.md`). A recording
seen in a Track 1 ghost race had capacity 0x3714 = 14,100 frames (235 s at 60 Hz) in a block
of 0xA540 bytes. In the same race, at index 1665 in record mode, frame 1664 was `03 00 F0`:
gear 2, steering 0, full gas while A was held.

### Rate conversion

A ghost recorded at one video rate can be played at the other:
- a 50 Hz ghost (0.02 s ticks) played at 60 Hz returns -1 (skip) when the frame counter
  (0x80143FF4) modulo 6 is 2;
- a 60 Hz ghost played at 50 Hz returns +1 (step twice) when the frame counter modulo 5 is 2.

### Ghost set-up

`race_load_ghosts` (0x800F6AB8) runs only in game mode 2:
- there are 4 ghost slots with the Expansion Pak (s8 0x80156994) and 2 without;
- each human player gets a new ghost header in record mode, filled from their profile, track,
  mirror flag, car and car setup;
- the remaining slots take saved ghosts from the list at 0x80152698. Each is bound with
  `ghost_slot_bind` (0x800CBF2C); an entry that fails is dropped from the list;
- each bound ghost becomes an extra car: a player record, the car's option bytes from the
  ghost header, a slot in the slot table with owner kind 6, and car kind car+0x7CC = 2, with
  its step length taken from the header. The race's record count (s16 0x801543CA) grows by one
  per ghost.

Saved ghosts are Controller Pak notes with extension "G", named with the ghost number and "B"
or "F" (likely backward or forward track direction); their size is the ghost's heap block. See
`controller-pak-and-saves.md`.

## Not known

- Whether a saved ghost note holds the three streams as they are in memory or trimmed, and
  what the first `%s` of its name is.
- The exact angle windows of the flip, roll and spin detectors (read from the ROM data at run
  time).
