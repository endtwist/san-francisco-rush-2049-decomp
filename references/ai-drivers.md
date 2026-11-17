# AI drivers

How the computer-driven cars ("drones") race: which cars are AI, how often they think, the
four AI paths each track carries, the path search, the target speed and throttle law, the
steering target with traffic avoidance, and the catch-up ("rubber band") rules. The physics
an AI car runs through is the same as a human's (`car-physics.md`); only the inputs differ.

Code: `game/ai/ai_drive.c`, `ai_steer_target.c`, `ai_path_search.c`, `ai_path_nearest.c`,
`set_catchup.c`, and `game/race/drone_catchup.c`.

## Which cars are AI

- `race_init` (0x800EC2F8, `game/race/race_init.c`) builds the cars from the slot table at
  0x80153E88 (8 bytes per slot). Owner kind 0 in byte +7 is a drone, 6 a local player, 7 an
  absent battle or stunt slot.
- A drone has car+0x7CA set and car kind car+0x7CC = 1 (a human car is 2).
- A car's race record (0x80152818 + slot x 0x3B8) points at a human's binding record
  through +0x380; a null pointer means the car is AI driven.
- In a single race on Track 1 there are five drones and one human. Battle mode has no AI
  cars at all (below).

## When AI cars think

AI cars are not stepped every tick. The sim step (`race_sim_step`, 0x800E6AF8) steps them in
a round robin:
- s16[3] rows of a schedule table at 0x80120E74 say how many AI cars step this tick. The row
  is s16 0x80153E84, the column s16 0x80153F24, which advances every tick; an entry of -1
  wraps the column to 0. Row 5 is {2, 3}: with five AI cars, two step on one tick and three
  on the next, so each AI car steps every other tick.
- Each stepped car is the next index from the AI car list (s16 0x80152808, cursor s16
  0x80153F40, wrapping at s16 0x8015274C).
- Its step length is the time since its last step, so 2/60 s.
- `players_race_update` (0x800D5050) runs only when the cursor wraps back to 0.

The AI car's step is `update_model` (0x800E56F8), which calls `ai_drive` (0x800E4B58) and
then the physics step `sym` (0x800E3724). The AI decides, then the physics runs, per car.

## AI paths

Each track carries four AI paths, the racing lines the drones follow. They are track data
loaded with the venue (the route resources are described in `tracks-and-roads.md`). In
memory the path table is at 0x8012E5E8: 4 entries of 8 bytes, {+0 point count, +4 pointer
to the points}. The path count word at 0x80152768 is read as a halfword.

A path point is 8 bytes:

| offset | type | meaning |
|---|---|---|
| +0 | s16[3] | position x, y, z in feet |
| +6 | u8 | target speed in mph (x 1.4667 = ft/s, constant 0x80124454) |
| +7 | u8 | point type, 0..5 |

The four Track 1 paths, read from a race:

| path | points | length | target speeds | point types |
|---|---|---|---|---|
| 0 | 644 | 12,697 ft | 181 everywhere | 2: 601, 3: 21, 5: 22 |
| 1 | 650 | 12,822 ft | 113..180, slower into corners | 2: 614, 3: 27, 5: 9 |
| 2 | 650 | 12,811 ft | 180 everywhere | 2: 624, 3: 26 |
| 3 | 651 | 12,837 ft | 180 everywhere | 2: 609, 3: 42 |

Every path is a full lap that starts and ends at the start line. Type 2 is the normal point;
types 3 and 5 are rarer and mark special stretches (jumps and similar). The point type picks
how the steering target blends (below). Moving from one point to the next wraps at the end
of the path through `path_point_next` (0x800B9338); `path_point_prev` (0x800DC080) steps
back.

## The navigation record

Each AI car's navigation state lives in its race record at +0x314
(0x80152B2C + 0x3B8 x slot):

| offset | meaning |
|---|---|
| +0x00 | distance along the current segment |
| +0x04 | offset across the segment |
| +0x08 | offset across the next segment |
| +0x0C | segment length |
| +0x10 | target speed |
| +0x14..+0x1C | target point (x, y, z) |
| +0x20 | time of the last path switch |
| +0x24 | current point index (s16) |
| +0x26 | switch flag |
| +0x28 | selected path (s16) |
| +0x2A | preferred path (s16) |

Per-AI controller state, indexed by slot: gas integrator f32 0x80153F68[slot], brake
integrator 0x80153F48[slot], steering 0x80153F28[slot].

## Path search (`ai_path_search`, 0x800E451C)

The search picks which of the four paths the car follows. It runs when the caller asks for
it, more than 0.5 s have passed since the last search, and it is this car's turn in a second
round robin (s16 0x80154182 stepping through the list at 0x801527D8).

For every path it finds the nearest point to the car with `ai_path_nearest` (0x800E4300).
That function searches a window of 2 x win + 1 points (win = max(difference, 5)) around the
expected index, wrapping at the point count, and the first strict minimum of the squared
distance wins. Each path is then scored on:
- how close the car is to the line;
- how well the car's speed matches the point's target speed;
- a bonus for the preferred path;
- a bonus for matching the heading.

The first best score wins. If it differs from the current path, the navigation record
switches to it. Finally the segment vector, its length, and the car's offset along and across
it are computed. 0.5, 400, 10 and 1 are constants of the code.

## The driver (`ai_drive`, 0x800E4B58)

1. Run the path search on the navigation record, and advance to the next or previous point
   when the car has passed either end of its segment.
2. Target speed. Interpolate the target speeds of the two bounding points by the
   car's position along the segment, x 1.4667. Reduce it for a large sideways offset: no
   change below a threshold (0x80124458), a fixed factor beyond 80 ft, 1 - a^2 x k in between.
   Floor the result at 28.
3. Look-ahead. Step along the selected path until 80 ft past the car, and put the target
   point at the matching place on that segment (nav +0x14). A segment shorter than a
   constant (0x80124464) prints a debug message on screen.
4. Call `ai_steer_target` (below) to turn the target into a steering target.
5. Throttle law (the block 0x800E5074..0x800E52C4):
   - while the car's world vertical velocity is negative (going downhill or falling), the
     target speed is multiplied by the per-difficulty factor at 0x801161D4
     (0.8, 1.0, 1.25, 1.5 for difficulty 0 to 3);
   - otherwise it is raised to at least the per-difficulty floor at 0x801161E4;
   - it is then multiplied by the car's catch-up scale car+0x7EC;
   - the difficulty is the s8 at 0x801543C8;
   - at difficulty below 2, if the byte car+0x488 or car+0x4E4 is 40, both integrators are
     zeroed;
   - otherwise want = target x 1.05 (0x80124468) and the error is want - |world velocity|,
     halved when the car is faster than wanted;
   - gas integrator += error x 0.183 (0x8012446C);
   - while the gas integrator is below -0.75, the brake integrator grows by
     -(gas + 0.75) / 4; otherwise the brake is 0;
   - both are clamped to [0, 1] and written to car+0x72C (gas) and car+0x728 (brake).
6. Steering. The target's x is scaled by dt x 108.434 (0x80124470). The angle
   atan2(target z, target x) is clamped to [0, pi], and steering = 1 - angle x 2/pi
   (0x80124478). It goes to car+0x720 and the slot's steering entry.
7. Off-route flag. car+0x7E0 = 1 when the car has gone more than a second since its last
   path switch at point 11 or later, or is more than 100 ft along or across from its
   segment. Otherwise it is 0. The stuck-car reset reads it (`race-rules.md`).

The driver sets only steering, gas and brake. Clutch and gears are left to the drivetrain
(`car-physics.md`).

## Steering target and traffic (`ai_steer_target`, 0x800E398C)

The target point is taken into the car's frame. There are three early exits, which use the
local vector as the target and reset the previous target:
- car+0x638 is clear, or the speed is below a constant;
- the speed is below half the point's target speed;
- the target is behind the car.

Otherwise:
- the target is scaled to speed x dt;
- every other car within a distance limit and ahead of this one reduces a factor k (full
  speed far away, a smaller value close in), which slows the target speed and nudges the
  target sideways (x);
- the point type byte (+7) picks how the new target blends with the previous one and the
  stored base;
- car+0x7DE records whether the car may keep avoiding; it is cleared when a car in mode 2
  is alongside.

ROM details that a port must keep: the respawn test reads +0x6C4 of the last other car the
traffic loop looked at, not of this car; the car count is a signed byte; and the distance
test is written so that NaN passes.

## Catch-up ("rubber band")

Two functions scale the drones by how the race is going.

**`race_drone_catchup`** (0x800F93A0, `game/race/drone_catchup.c`) runs every frame from the
race frame update, except in stunt, obstacle and battle modes. It sets each drone's speed
scale car+0x7EC and time boost car+0x7F0 from its place. It draws nothing (older notes
called it the place display).
- In attract mode every scale is 1.0.
- Before 5 s of race clock, drone k of n gets boost 0.98 + 0.02 x (n - 1 - k).
- After that, humans closer than 70 ft to each other count as a pair, each unpaired human
  claims the nearest free drone, and scale and boost move toward their targets by at most
  0.01 a frame.
- In game mode 3 the targets also come from a handicap table.
- When the race is over the boost goes to its minimum.
- The difficulty (0..5) changes the targets.

**`set_catchup`** (0x800DE860, `game/ai/set_catchup.c`) is a second, simpler rule on the
scale at car+0x400:
- With a single human below difficulty 5, or with 0x80150F14 clear, every drone slot gets
  scale 1.0.
- Otherwise it finds the leading active car (largest race distance). Each other qualifying
  car gets s = 1 + 0.1 x gap / 1500, capped at 1.1 when the gap is over 1500 ft. When
  0x80150F14 is 1 this becomes 1 + (1 - s) / 2.
- The scale moves 3 % toward s each call: scale x 0.97 + s x 0.03.

## AI in battle mode: none

Battle is game mode 6 and needs at least two human players. In every battle capture the sim
step steps two players and never calls `ai_drive`. A normal race on an arena track (game
mode 0) does have drones. Battle weapons fire only from player input. See `battle-mode.md`.

## Names that are not AI code

Some functions are labelled as AI in older lists but do something else:

| address | name | what it is |
|---|---|---|
| 0x800A11E4, 0x800A1244, 0x800A133C | `game_load_overlay`, `overlay_b_load`, `sync_maxpath_to_checkpoint` | an overlay loader (DMA, inflate, loaded flag) and its two callers |
| 0x800A2670, 0x800A2678 | | empty functions |
| 0x800A2378, 0x800A2680, 0x800A2990 | `pak_note_flush_locked`, `pak_note_delete`, `pak_note_load` | Controller Pak note handlers |
| 0x80093B20 | `car_draw_cb` | the car draw callback of the frame draw |
| 0x800F4FEC | `race_stats_commit_mode2` | records human race results into the per-track statistics |
| 0x800D6E7C, 0x800D71D0 | `audio_options_layout_measure`, `audio_options_setup` | audio options screen |
| 0x800D7E88 | `controls_map_apply` | loads the controller bindings |

## Not known

- The exact meaning of AI point types 0..5 beyond the blend choice they make in
  `ai_steer_target`.
- Which code calls `set_catchup` and when, relative to `race_drone_catchup`.
- The per-difficulty speed floors at 0x801161E4 (read from the ROM data at run time, not
  listed in the notes).
