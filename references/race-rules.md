# Race rules

The rules of a race: game modes and race states, loading a race, the countdown and GO, the
race clock, checkpoints and laps, race distance and placing, the finish, crashes and wrecks,
respawns and the stuck-car reset. Car motion is in `car-physics.md`, AI cars in
`ai-drivers.md`, stunt scoring and ghosts in `stunt-mode-and-ghosts.md`, battle rules in
`battle-mode.md`, and the on-screen counters in `hud-and-minimap.md`.

Code: `game/race/` (`race.c`, `race_state.c`, `race_frame.c`, `race_countdown.c`,
`respawn.c`, `race_init.c`, `race_load.c`, `branch.c`, ...), `game/crash/` and `game/cars/`.

## Game modes

The game mode is the s32 at 0x8014A110. Its value is the item number on the SELECT MODE
screen:

| mode | SELECT MODE item | race logic |
|---|---|---|
| 0 | SINGLE RACE | full race logic; a normal race on an arena track is also mode 0 |
| 1 | PRACTICE | no lap or race logic (checkpoint and rank code return at once) |
| 2 | GHOST RACE | replay streams drive the timing (`stunt-mode-and-ghosts.md`) |
| 3 | CIRCUIT | as a race, with a handicap table in the drone catch-up |
| 4 | STUNT | stunt frame instead of checkpoints and catch-up |
| 5 | OBSTACLE | route progress instead of the catch-up |
| 6 | BATTLE | battle overlay frame instead of checkpoints and catch-up |

BATTLE is locked with one player: the SELECT MODE lock row is chosen by the player count.
OBSTACLE is only reached through mode 5, and only after it is unlocked
(`unlocks-and-cheats.md`).

## Race states

The game state word is at 0x801174B4. Code requests a new state by writing 0x801174B8, and
the state switch `playgame_state_change` (0x800CA3B4) applies it. The race state handler is
`race_state_update` (0x800FBF88, `game/race/race_state.c`). The first matching bit wins:

| bit | phase |
|---|---|
| 0x00040000 | race set-up begins (the first poll after car select) |
| 0x00080000 | race load (the venue loads over several frames) |
| 0x00200000 | pre-GO: grid and countdown |
| 0x00100000 | GO |
| 0x00400000 | racing |
| 0x00800000 | post-race results screen (`finish_state_alt`, 0x800F8B70) |
| 0x01000000 | results |
| 0x02000000 | its own routine |

Every viewport is updated in states with 0x00600000 set. Bit 0x8 in the same word turns off
controls and lap counting; attract demos run with it set. Other states seen around a race:
0x80 is SELECT TRACK, 0x100 car select, 0x800000 also covers the GAME OVER menu after QUIT.

Before the game thread first runs, the word holds its static value 0xFFFFFFFF.

## Loading a race

- The SELECT TRACK screen leaves the venue index in s8 0x8014978C (and 0x801427A0) and the
  chosen car in the car slot.
- On a fresh profile the car-select cursor starts on car 2, and the screen's car order is
  2 3 0 1 4 5. With ALL CARS it is 2 3 0 1 7 4 5 6 8 .. 12.
- During the load state the venue loader `race_load_venue` (0x800BB9B0,
  `game/race/race_load.c`) is called every frame as (venue, async 1, quiet 0). Two other
  callers use (venue, 0, 1). The venue record is at 0x80143A10.
- `race_load_slots_reset` (0x800A5BB8) resets the resource slots on a change into a race or
  the front end. `race_load_slot_release` (0x80096130) frees one slot. A slot's word +0x10 is
  never written by the loader, so a slot keeps its previous occupant's value.
- `race_load_ghosts` (0x800F6AB8) adds the ghost cars, in ghost races only.
- s8 0x80156994 is the Expansion Pak flag (1 with the pak); s8 0x80114650 is the attract flag.
- In battle the venue set-up runs each level object's initialiser; the pickup objects bump
  the pickup counter, which reads 8 on BATTLE 1 at the first race frame (`battle-mode.md`).

### Race and car init

`race_init` (0x800EC2F8, `game/race/race_init.c`) rebuilds every car record (0x808 bytes from
0x8014A250) and race record (0x3B8 bytes from 0x80152818) from the slot table at 0x80153E88.
Each slot is 8 bytes: car body, options, grid place, flags (0x80 = present) and, at +7, the
owner kind (0 drone, 6 local player, 7 absent battle or stunt slot; other values are driven
from an input struct). Each present slot gets its start point and its bounds and radius from
the body's box, and then the AI schedule is set. `race_record_init` (0x800EC270) sets up the
race record fields, including the lap-counting arm.

### Track 1 start line

The Track 1 start is on the elevated causeway above the Marina. The start gantry (the F1FLAG
object) stands at x 1852.66, z 1864.41, the road surface there is at y = 532, and the grid
faces west (decreasing x). The causeway curves south at its west end.

## Countdown and GO

The simulation runs in pre-GO as well as in the race, so cars settle (or fall) on the grid
before the start.

1. On the first pre-GO frame the deadline is set to 3.5 s, and `race_clock_preset`
   (0x800E762C) sets the tick counter to -(3.5 x ticks per second). The race clock is
   negative until GO.
2. Every pre-GO frame `race_countdown` (0x800FBF2C) sets the countdown digit (s16 0x80152032)
   to the time left to the deadline, rounded toward zero (trunc(t + 0.999)). When it reaches
   0 it requests the GO state 0x100000.
3. In the GO state `race_state_update` sets the race deadline, plays the GO sound (0x4E), and
   requests the racing state 0x400000.
4. `race_go_reset` (0x800FBE60) runs at GO: it clears the lead time (0x80152018) and lead
   flag (0x80152031), and for each car clears its record +0x108 (odometer) and copies its
   position to 0x80152218 + 12 x i.
5. `race_go_start` (0x800D60AC) starts every car's sounds and sets the sim run flag
   (0x801525F0).

There is no automatic launch at GO: a car with no input stays near the line.

The race deadline `race_time_limit` (0x800FBED8) is 600 s, except in ghost races on tracks
0..5, where it comes from the table at 0x80111754.

## Race clock and ticks

- The sim step (`race_sim_step`, 0x800E6AF8) runs only while the game state has the pre-GO,
  racing or attract bit (0x00600008) and the run flag u16 0x801525F0 is set.
- Each tick: ticks (0x80143FF4) += 1; race clock (f32 0x801543CC) = ticks x tick length
  (1/60 s, read from 0x8002AFB8). Two ticks pass per rendered frame.
- The race logic itself (checkpoints, ranking) runs once per rendered frame. The per-frame
  time used for the checkpoint crossing interpolation is 1/30 s (0x8002EB94).
- Each tick the sim step also stores every racing car's speed in car+0x3F0 (for cars with
  record +0x380 == 0 and car+0x7CA == 0).

## The per-frame race update

```
race_state_update 0x800FBF88 (racing state)
  race_frame_update 0x800FA9B4                     game/race/race_frame.c
    race_frame_players 0x800EC0DC
      update_game_data 0x800E847C   car models -> race records
      [ghost race: extra local players]
      race_player_update 0x800EB90C  per-viewport camera and model placement
    mode frame:
      mode 4: race_stunt_frame 0x800C2BE0
      mode 6: battle overlay frame
      mode 5: race_route_progress 0x800D169C
      other:  race_drone_catchup 0x800F93A0
    race_check_checkpoints 0x800F8EC8 (not in modes 4 and 6)
    re-placement effects for cars just respawned (record +0xED)
    tex_anim_update 0x800BD2C8, race_car_reset_check 0x800CF69C, race_hud_and_hint_update 0x800F0100
  end-of-race rules per mode
then, in the game loop:
  UpdateActiveObjects 0x800F733C, PhysicsObjectList_Update 0x800B0868
```

`update_game_data` stops the thread at 0x80034840 while it copies each car's time,
position, velocity, acceleration and orientation from its car record into its race record.
It also low-passes body roll and pitch (0.6/0.4 and 0.7/0.3) into a second, display-only
orientation and sets the car's appearance bits.

`race_route_progress` (mode 5) finds the route point nearest to record 0, steps one segment
back when the car is behind it, and keeps the maximum progress in s16 0x8014AA14.

`race_player_update` (0x800EB90C) picks each viewport's camera view. In attract mode two draws
from the game's random generator (state at 0x8011735C) give a hold time of r1/32768 + 2.5 s
and a view r2 x 11 / 32768: 0..4 are named views, 5 and up the orbit view with a 3 s hold. In
a race, pad input cycles the views 0..3. It also places each car's model object at its record
position, 0.25 ft higher.

## Checkpoints and laps

### Checkpoint data

The checkpoint header is at 0x80151CE8 (s16 fields):

| offset | field |
|---|---|
| +0 | track id (15 = Track 1) |
| +2 | loop checkpoint: where the index wraps to |
| +4 | finish checkpoint |
| +6 | arming checkpoint: passing it arms lap counting |
| +8 | number of checkpoints |

The entries follow at 0x80151CF4, 0x50 bytes each:

| offset | field |
|---|---|
| +0x00 | f32[3] position |
| +0x0C | f32[3] plane normal |
| +0x18 | s32 radius squared (x/z) |
| +0x22 | s16 road node |
| +0x4C | f32 length of the segment to the next checkpoint |

The ROM addresses the node and length relative to the header (header + c x 0x50 + 0x2E and
+0x58), which is why a reading relative to the entry start lands on the wrong bytes.

Track 1 has 6 checkpoints and its finish checkpoint is 0. The six segment lengths add up to
the lap length, 12,847.2 ft, kept at 0x801543AC. In all captured tracks (ids 15, 24, 25, 26,
27, 33) the arming checkpoint is 0, so every car is armed at the start.

### Crossing a checkpoint

`race_check_checkpoints` (0x800F8EC8, `game/race/race.c`) runs per frame for every racing
player:
- the odometer (record +0x108) grows by the distance moved;
- the signed distance to the next checkpoint's plane is computed;
- when its sign flips and the car is inside the x/z radius, the crossing time is
  interpolated inside the frame, t = time - dt x dot / (dot - previous dot), and
  `race_passed_checkpoint` runs;
- players in a respawn (car+0x6C4 != -1, or record +0x358 != 0) are skipped.

`race_passed_checkpoint` (0x800D24C8):
- last checkpoint = next; next = last + 1, wrapping to the loop checkpoint;
- crossing the finish checkpoint with lap counting armed (and state bit 0x8 clear, mode not
  1) adds a lap;
- an unarmed car passing the arming checkpoint is armed;
- completing the last lap calls the finish placer.

For the local player it also:
- records the lap time and best lap (`race_lap_time_record`, 0x800D2054);
- records the split time and shows it for 6.0 s (`race_split_time`, 0x800D2458);
- sets the final-lap flag and shows the "N laps to go" banner;
- plays the finish announcer by place (sounds 0x40, 0x44, 0x43, 0x41) and the final-lap
  call (0x4A);
- fades the music at the finish.

Laps to win are the s16 at 0x80152734.

## Race distance and placing

### Road graph

The road graph is at 0x801407F0: a u16 node count, a pointer to the nodes (s16 x, y, z,
6 bytes each), a u8 branch count and a pointer to the branch table. A branch record is 16
bytes: type, next branch (s8 at +4), rejoin node (u16 at +6), node count (u16 at +0xA) and a
pointer to its node array (+0xC). Track 1 has 651 main nodes and 10 branches. The branches
are the alternative roads and shortcuts; for example Track 1 branch 6 skips main nodes
317..559. The road data itself is described in `tracks-and-roads.md`.

### Distance

`race_distance_update` (0x800ECC18) computes each car's race distance, the key for placing:
- it finds the nearest road node, searching 5 nodes ahead of the last one, and widens the
  search only while the best squared distance is over 10,000 or 40,000 (100 or 200 ft);
- a node is accepted only inside the current checkpoint segment;
- distance = completed laps (first lap length 0x80152800 + (laps - 1) x lap length)
  + the checkpoint segment lengths passed + the horizontal road length from the last
  checkpoint's node + the car's projection on the node direction.

When a car is on a branch, `race_branch_remap` (0x800D3430, `game/race/branch.c`) maps its
position onto the main road: `race_branch_map` (0x800D2FA8) follows the graph forward and
backward through the branch nodes until it reaches the main road or a typed node. In every
captured race the drones stayed on the main road; only human cars took branches.

### Placing

`race_rank_update` (0x800D1AB0) places the cars:
- finished (locked) cars stay in front in finish order;
- the cars still racing are selection-sorted by (int) distance behind them;
- ties keep the earlier list entry (a strict comparison);
- the swap is written as a triple XOR, which zeroes the entry when it swaps with itself;
  that entry is never read again, so this has no visible effect.

The race has at most six cars. With seven or eight, the function's slot-indexed array
overruns its own list in the ROM.

`hud_place_counter_draw` (0x80107AF4) draws the "2/4" style position counter (`hud-and-minimap.md`).

## Finishing

`race_finish_place` (0x800D1CE0) runs when a car completes its last lap:
- it locks the car (record +0xEF = 1) and records the finish time (record +0xF0);
- it bubble-sorts all locked slots by finish time and assigns their places;
- it re-ranks the rest;
- the local player's finish fades the music.

Its two stack arrays share memory in the ROM (times[7] overlaps list[0..1]), which is only
harmless because a race never has eight finished cars.

`race_all_finished_check` (0x800E7DD0) decides that the race is over. In team mode it waits for
the team, and each car gets a grace period after its finish time.

The elimination rule (byte 0x80142760) takes a car out of the race when it is reset with
action 2 (below).

## Race records

The race (player) records are at 0x80152818, 0x3B8 bytes each, indexed by slot:

| offset | meaning |
|---|---|
| +0x004 | race time |
| +0x008 | position |
| +0x014..+0x01C | velocity (used to throw explosion debris) |
| +0x0EC | the car is blinking after a respawn |
| +0x0ED | explosion request (-1 = start the explosion) |
| +0x0EE | place (0 = first) |
| +0x0EF | locked: 1 = finished (eligible for the results tables) |
| +0x0F0 | finish time |
| +0x0FA / +0x0FC / +0x0FE | road branch / nearest node / last accepted main node |
| +0x100 | race distance (the ranking key) |
| +0x108 | odometer |
| +0x10C | car clock when the car wrecked |
| +0x314 | AI navigation record (`ai-drivers.md`) |
| +0x358 | wreck state: 0 driving, 1 wrecked, 2 respawn due |
| +0x359 | out state: 2 or more means finished or out; -1 is set by the stuck reset |
| +0x380 | pointer to a human's binding record (null for AI) |
| +0x384.. | battle fields (`battle-mode.md`) |

Race fields in the car record:

| offset | meaning |
|---|---|
| +0x640 | crash byte |
| +0x6C4 | respawn state: -1 driving |
| +0x6CC, +0x6CD | respawn requested (reset button / respawn trigger face) |
| +0x7C6 | slot |
| +0x7C8 | active |
| +0x7CC | kind: 2 human, 1 AI |
| +0x7D8 | stuck timer |
| +0x7DC | lap counting armed |
| +0x7E0 | AI off-route flag |
| +0x7E2 / +0x7E4 | last / next checkpoint |
| +0x7E8 | laps (s8) |
| +0x7E9 | side of the next checkpoint plane (+/-1) |
| +0x7EA / +0x7EB | done flags |
| +0x7EC / +0x7F0 | catch-up speed scale / time boost |

Other globals: cars in the race s8 0x80152744, race records in use s16 0x801543CA, human
players s16 0x8014A108.

## Crashes and wrecks

A crash is the crash byte car+0x640 becoming 1 (see `car-physics.md` for what sets it). The
wreck that follows:

1. Wreck timer `crash_wreck_timer` (0x800D138C, `game/crash/crash_wreck.c`), run by the
   car update for every car:
   - state 0: once the crash byte is set and record +0x359 is not positive, it sets record
     +0xED = -1 (explosion request), calls `car_place_on_path` (0x800C4F68) with mode 2,
     stamps record +0x10C with the car clock and moves to state 1;
   - state 1: after 3.5 s of car clock (2.25 s in battle) it moves to state 2.
2. Explosion. The race frame update sees record +0xED < 0 and calls the explosion start
   (0x800AF06C, named `blast_effect_spawn` in the function list). It registers two callback
   objects, 0x80090B68 and 0x800908A0. Those fill the per-car effect record at
   0x80154660 + slot x 0x190 through `car_explosion_spawn` (0x80090308): fireball entities
   (NEXPLOSION*), a ground glow (NEXPLOSIONG1), fire and smoke. They run in
   `PhysicsObjectList_Update`, after the race state handler. The entity handles appear 6
   ticks after impact and are freed about 48 ticks later; the fire burns until the respawn.
   The burnt car hulk is shown until then.
3. Debris. `crash_effect_spawn` (0x8008EA10, `game/crash/crash_effect.c`) is the car
   particle spawner:
   - type 5 is the wreck explosion debris: 5 particles, each one of eight models chosen at
     random, thrown with the record's velocity;
   - types 0..4 are the per-frame wheel and exhaust effects (1 to 4 particles by speed),
     called from `car_effects_update` (0x800B0180) every frame;
   - types 6 and 7 are trails, called from 0x800924F4.
   Particles come from the pool at 0x8013F1E0. A car slower than 10 makes nothing, and the
   non-explosion types are skipped with three or more human players.
4. Respawn. In state 2 the car update resets the car's sounds (`car_sound_reset`,
   0x800D5828) and calls `race_car_reset` (0x800E543C) with action 2.

Timings from captures on Track 1: a head-on wall hit at poll 1662 wrecks at 1663 and is placed
again at 1882; a 600 ft drop crashes at car clock 2.7167, wrecks at 2.7333 and respawns at
6.25.

## Respawn

`race_car_reset(action, index)` (0x800E543C, `game/race/respawn.c`):
- action 0 resets the car in place, with the camera back to the slot's setting;
- any other action respawns it with the replay or attract camera;
- action 2 takes the car out of the race when the elimination rule (0x80142760) is set;
- otherwise the car's forces are cleared, it is re-placed with `race_respawn_place`
  (0x800D3B28), and the sim run flag is set.

`race_respawn_place` puts the car back on the road graph (or the arena path) at its route
point, oriented along the path, with its checkpoint set. It clamps the speed, and on the last
lap it does not place the car past the finish line.

`respawn_node_select` (0x800D348C) picks the node:
- in battle (mode 6) it draws a random start node and walks all main nodes from there,
  keeping the one farthest from the nearest other car;
- in obstacle (mode 5) it uses the player's own node (car+0x7C4);
- otherwise it takes the nearest main node and, outside modes 1 and 4 and more than 40 ft
  away, also searches the side paths, remapped through the branch code and the checkpoint
  windows.

The respawn is a short flight, not a jump cut:
- `update_resurrecting_car` (0x800D000C) runs while car+0x6C4 >= 0. It takes the distance
  between where the car was and the respawn point, uses a lift of distance / 8 (at most
  100 ft), and builds a raised waypoint.
- Over a fixed duration (f32 0x80154390) the car eases to the waypoint and then down to the
  respawn point, with its orientation interpolated as a quaternion.
- When the flight ends car+0x6C4 becomes -2. `check_if_finished_resurrecting` (0x800D1248)
  then sets it to -1, copies the respawn position and orientation into the start fields,
  and runs `syminit` to reset the physics.
- The car blinks while respawning (`blink_resurrecting_cars`, 0x800CFCA8), and becomes
  collidable again after a grace period: 5 s, or the value at 0x80124480 in modes 5 and 6.

`car_respawn_start` (0x800C54F0) starts a respawn from other code (the reset button, the
respawn trigger faces, the stuck reset). It does nothing before 5.0 s of race clock. In stunt
mode it ends the stunt combo; in battle it resets the player's battle state (0x8038CA24). It
re-places the car with `car_place_on_path` mode 2 and sets record +0x358 = 2 and +0x359 = 0 or
-1.

## Stuck and fallen cars

`race_car_reset_check` (0x800CF69C, `game/race/race_car_reset_check.c`) runs every frame for
every car (`num_cars`, 0x80152744):
- a car that falls below y = -190 is re-placed on the road;
- a tracked car whose speed stays below 25 (and whose catch-up scale is above the value at
  0x80124124) is timed from car+0x7D8; after 6 s (12 s when its input flag is set) it is
  reset: record +0x358 = 2, +0x359 = -1, car+0x6CC = 1, and the car update respawns it with
  no crash and no explosion;
- a car going the wrong way for long enough is also re-placed.

On Track 1 with no input at all, the stuck reset fires at car clock 11.03 and places the car
at (1864.03, 534.00, 1868.60). In attract demos idle cars are reset this way too.

## Car select setup screen

The car select screen shows stat bars and, on the setup rows (TRANSMISSION, ENGINE and so
on), an exploded view of the car's parts (ENGINE01G1, FRAME02G1, SHOCK01G1, TIRE01G1,
TRANS01G1). The stat bar code `fe_car_stats` (0x8039E444) creates its header object through
0x800AB70C, which returns the new scene node's index (60 on the first setup row). Treating
that function as returning nothing makes the bars use object 0 instead, and draws a long
blue-green band (the BAR_FGG1 object with a part's matrix) over the turntable. On a car
change, the shown car's model resource is released and its scene node subtree (root node 46
for car 2) is unlinked. The rest of the screen is in `front-end-screens.md` and the car models
in `cars-and-models.md`.

## Misleading names

| address | name in the function list | what it does |
|---|---|---|
| 0x800FBC30 | `controller_missing_ticker` | scrolls a "controller not connected" message; not the countdown |
| 0x80107AF4 | `hud_place_counter_draw` | draws the place/total counter for each car |
| 0x800BE7BC | `text_ellipsize_to_width` | shortens a text string to fit a pixel width |
| 0x800F54C0 | `race_distance_stats_commit` | adds distance driven to the track statistics |
| 0x800F4FEC | `race_stats_commit_mode2` | records race results into the best-time tables |
| 0x800FE080 | `circuit_code_apply` | decodes and checks an entered race code |
| 0x800FE5B0 | `stat_race_update` | sizes a stats-screen image |
| 0x800AF06C | `blast_effect_spawn` | starts a car explosion |
| 0x800AF5E0 | `scene_node_create_owned` | allocates a scene node and returns its index |
| 0x800AB70C | `scene_node_create_for_views` | creates a scene node and returns its handle |

## Not known

- Whether any track has a nonzero arming checkpoint; every captured track has 0.
- The full list of track ids in the checkpoint header beyond those captured.
