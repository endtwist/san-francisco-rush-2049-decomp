# Battle mode

Battle is the arena deathmatch mode: two to four human players, eight weapons, health,
armour and shields, pickups that respawn, and a kill score. This file covers the battle
arenas, the code overlay that holds the weapons, the player and projectile records, every
weapon's behaviour, damage and scoring, pickups, and the battle HUD. Respawning and the
race state machine are in `race-rules.md`; car-against-car forces in `car-physics.md`.

Code: `game/battle/src/` (`battle_update.c`, `battle_weapons.c`, `battle_core.c`,
`battle_main.c`, `battle_main2.c`, `battle_rules.c`, `battle_hud.c`, `battle_hud2.c`,
`battle_hud3.c`), with production wiring in `game/battle/battle_adapters.c` and
`game/battle/prod/bx_ext_pp.c`.

## Arenas

The N64 game has eight battle arenas, BATTLE 1 to BATTLE 8 in the menus (DM1 to DM8 in the
data). They are venues 6 to 13 in the venue index (s8 0x8014978C). Each arena uses the same
four per-level resources as a race track: geometry 0x65 + level, placement 0x78 + level,
collision 0x8B + level and route 0x9E + level (formats in `tracks-and-roads.md`). The arena
geometry streams sit in the ROM between the race tracks and the stunt arenas: DM1 starts at
0x791700 and DM8 at 0x803510.

An arena's route resource holds exactly four nodes, each on a drivable collision face. They
are the four player start positions and headings; arenas have no separate spawn table and
no backward route.

The pickup types that exist in the shipped game, by their WEPICON names: CANN, GATT, GREN,
MINE, MISS, RAM, ROCK, SONC and POWUP, plus the HEAL, INVS, SHLD and QUES icons. The
Dreamcast prototypes had two more arenas (DM9 and DM10) and ten more pickup types; see
`arcade-and-dreamcast-editions.md`.

A normal race on an arena track (game mode 0) is possible too, with drones. Only game mode 6
runs the battle rules.

## Who can play

- Battle is game mode 6 (s32 0x8014A110) and needs at least two human players. The SELECT
  MODE screen picks its lock row by the player count (s16 0x8014A108, rows of 7 bytes at
  0x803B4679): the one-player row has BATTLE locked, the two-player row unlocks it.
- There are no AI cars in battle. The sim step steps only the human players, and no battle
  function runs for an AI. A game is set up with a point target (for example BATTLE 1 with
  10 points).
- Players can be on teams; damage skips cars of the same team (team table 0x8012E67C).

## The battle overlay (image B)

The battle code lives in a second code image ("image B", the ovl2 overlay):
- stored in the ROM at 0xB6FEC4 as raw deflate (23,639 bytes; the pointer word is at ROM
  0x2BC24);
- inflated to 43,888 bytes at 0x8038A400: text to 0x80393B34, data to 0x80394F70, BSS to
  0x8039B440;
- 49 functions, 10 of them empty (`jr ra; nop`).

The overlay is not battle-only. It is resident in every race, and it also holds the race HUD
helpers and the stunt score text. Its data holds the asset name strings WPR_*, WFX_*, BCOIN_*
and HEALTHBAR (0x80394B80 onward).

Each battle frame, `race_frame_update` (0x800FA9B4) calls `battle_frame` (0x8038FCE0) and
then `battle_pickups_frame` (0x80390F60). Before that, in the same frame, the physics and the
car update have already run (the car update turns last frame's hits into score, below), and
after it the per-player HUD callbacks run.

Some main-image functions belong to battle too: the pickup handler 0x8010D3C0, the contact
mine 0x8010C7F4, the dropped bomb 0x8010C974, and the scoring rules 0x800F7E30, 0x800F7E70 and
0x800C55E4.

## Player battle fields

Battle state lives in the race record (0x80152818 + player x 0x3B8; the count is s16
0x801543CA):

| offset | type | meaning |
|---|---|---|
| +0x2F0 | | HUD record (argument of the HUD callback) |
| +0x304 | | HUD callback, installed by `battle_hud_attach` (0x8038C910) |
| +0x34C | u32 | player colour |
| +0x35C / +0x35D | u8 | viewport index / viewport flag |
| +0x380 | ptr | input block (fire uses the binding at +0x3C, Z by default) |
| +0x384 | s8 | weapon kind, 0..7 (8 = none) |
| +0x385 | s8 | ammo (-1 = none) |
| +0x386 | s16 | health, 800 = full |
| +0x388 | | last hit (damage taken this frame) |
| +0x38C | | status: bit 0 armour, value 2 shield bubble (phases 8 grow, 4 hold, 0x10 shrink) |
| +0x3A0 | | HUD flash counter |
| +0x3A1 | u8 | armour flash alpha |
| +0x3A4 | | mine arm state |
| +0x3AC | f32 | refire timer |
| +0x3B0 / +0x3B4 | f32 | auto-aim pitch / yaw |

`battle_player_reset` (0x8038CA24) sets weapon 8, ammo -1, clears the status and frees the
player's HUD and lock-on slots. A respawn in battle calls it.

## Weapons

Pickup object types 350..360 give these (handler `battle_pickup`, 0x8010D3C0):

| pickup type | gives | ammo |
|---|---|---|
| 350 | weapon 0 | 20 |
| 351 | weapon 1 | 100 |
| 352 | weapon 2 | 20 |
| 355 | weapon 3 | 3 |
| 356 | weapon 4 | 3 |
| 357 | weapon 5 | 5 |
| 358 | weapon 6 | 20 |
| 360 | weapon 7 | 5 |
| 353 | health back to 800 | |
| 354 | armour: 30 s, damage x 0.2 | |
| 359 | shield bubble | |
| other | weapon 1 | |

The ammo counts come from the table at 0x80121D60. Picking up the weapon you already have adds
its ammo. A player with flag 0x10 at +0xE8 only marks the pickup as touched.

Behaviour of each weapon kind (projectile update `battle_weapons_update`, 0x8038E114). The
pickup names in the last column follow from the behaviour; the code itself only has numbers.

| kind | life / radius / speed | behaviour | damage | pickup |
|---|---|---|---|---|
| 0 | 4 s / 0.5 / 1000 ft/s | straight shot | 400 | CANN |
| 1 | - / 0.25 / 2000 ft/s | rapid gun that ejects shell casings | 114 | GATT |
| 2 | fuse | lobbed: 2.5 g gravity, bounces x 0.9, explodes on its fuse | 800 | GREN |
| 3 | | mine: held on the car, dropped on fire, x 0.9 drag, settles (speed below 10) into a WPR_MINE object | 960 | MINE |
| 4 | | homing missile, speed tends to 100 | 960 | MISS |
| 5 | | ram: no projectile; raises the car's top speed and hurts cars it hits | | RAM |
| 6 | | rocket: thrust 800 ft/s^2 | 520 | ROCK |
| 7 | | sonic ring: an expanding ring that hits every car inside once | 800 / 400 / 200 | SONC |
| other | - / - / 2000 ft/s | | 80 | |

Details:
- Homing (`battle_homing_steer`, 0x8038DDDC): the missile turns by up to +/-0.04 and
  +/-0.03 rad per step toward the nearest enemy inside a 45 degree pyramid in front of it,
  closer than 2000.
- Ram (weapon 5): taking it raises the car's top speed by 3.0 from the per-model table at
  0x8011F844; dropping it restores the value. In the car-to-car contact
  (`setFBCollisionForce`, `car-physics.md`), a car carrying weapon 5 that hits a car of
  another team, with its charge timer at or below zero, sets the timer to 1/3 s, uses one
  charge and calls the damage function.
- Sonic ring (`battle_sonic_ring`, 0x8038D498): the ring's radius comes from 0x8012E70C.
  A car inside takes 800, 400 or 200 damage by tier, with an impulse of 330,000 plus 66,000
  upward. The projectile table's damage value for kind 7 (66) is not the ring's.
- Auto-aim (`battle_auto_aim`, 0x8038F568): steers the player's aim angles toward the
  nearest enemy in view, leading the target.
- Swept hits (`battle_sweep_hit`, 0x8038DA78): each projectile tests the segment from its
  previous to its current position against the enemy cars; a world ray cast (0x800ADD58)
  then bounces it, explodes it or leaves a wall decal (HIT_WALL).

`battle_frame` (0x8038FCE0), per frame: move the shell casings; for each player run the status
effects, auto-aim, weapon drop, refire timer and firing (mines are armed instead of fired);
clear the decal list; run the projectile update and the smoke-trail pass (0x8038CB20).

### Projectile record

Projectile (weapon) records are 0x68 bytes, from a pool of 24 at 0x80399B60 (pool header
0x8039A520), with the active list head at 0x8039A530:

| offset | meaning |
|---|---|
| +0x00 | next |
| | owner car, hit mask, kind, flags |
| +0x08 | life |
| +0x0C | age |
| +0x10 | radius |
| +0x14 | velocity |
| +0x20 | position |
| +0x2C | previous position |
| +0x38 | 3x3 orientation |
| +0x5C | spark (effect) pointer |
| +0x60, +0x64 | scene objects |

Flags: 0x10, 0x20, 0x40 are the spawn phases in order; 0x80 impact; 2 landed; 1 deflected.

### Dropped bombs

The bomb object handler (0x8010C974) keeps a 4-slot table per owner at 0x80151528 + 20 x
player. A new bomb takes the first free slot; with three already placed the oldest is forced
to 121 s. It is oriented to the ground and gets two team-coloured lights that pulse in rings.
It explodes when its state says so or when its age passes 120 s; an age-out explosion does
radial damage with magnitude 400 and radius squared 1600.

### Contact mines

`battle_mine_trigger` (0x8010C7F4) is the contact trigger of a laid mine object: when a car
touches it, it applies the blast to that car with the mine's owner as the source.

## Damage

`battle_apply_damage` (0x8038D3A4, in `battle_core.c`):
- skips a dead target, the same car, and a car of the same team;
- subtracts the damage from health (s16 +0x386); armour scales it by 0.2;
- the health wraps through s16 before the "at or below zero" test (a ROM detail a port must
  keep);
- writes the last-hit field;
- on a kill it sets the target car's crash byte (car+0x640 = 1) and calls the kill credit
  `battle_kill_credit(source car, target car, 1)` (0x800C55E4).

`battle_radial_damage` (0x8038D798): every live player inside the radius takes
((r^2 - d^2) / r^2)^2 x magnitude. A target with a shield up, hit from the front
(|angle| < 1.35), takes 0.35 of it. The radius squared is 900 for projectile explosions and
400 for the main-image caller at 0x8010D2C4. A deflected direct hit also does 0.35 of its
damage.

In battle the speed, spin and impact checks of the crash detection are off
(`car-physics.md`), so a car is normally wrecked by losing its health; code that sets the
crash byte directly (water faces, for example) still applies. A dead car's wreck timer runs 2.25 s instead of 3.5 s before the respawn, and the
respawn point is the main road node farthest from the other cars (`race-rules.md`).

## Score

- Kill matrix. `battle_score_add` (0x800F7E30) adds c to the s8 cell
  0x80149428[scorer][victim] of a 4x4 matrix; the byte wraps. Its callers are the kill in
  `battle_apply_damage`, the hit event and the scoreboard.
- Reset. 0x800F7E70 (named `audio_update_c` in the function list) clears the matrix and the
  word 0x8015256C.
- Kill credit. `battle_kill_credit` (0x800C55E4) forwards (s8 source, s8 target, s8 c) to
  the hit event only in game mode 6 or 4.
- Hit event. `battle_hit_event` (0x803914B4) adds c to the matrix and pushes a 24-byte entry
  (a, b, c and four screen coordinates) into a 4-slot ring at 0x80395E70 for the hit markers.
  The water face and the crash detection also call it in modes 4 and 6.
- Damage to standings. Each frame the car update `update_model` (0x800E56F8), which runs
  before the battle code, adds last hit x 100,000 / 800 to the player's standings value (plus
  100,000 in one more case), compares the total with the 36-entry table at 0x801163F8, and
  clears the last-hit field.
- Display. The scoreboard and hit markers are `battle_scoreboard_hud` (0x803936A8), the
  ammo counters `battle_ammo_hud` (0x80393518). The end-of-game standings and kills tables
  are `results_standings_battle_draw` (0x80101904) and `results_kills_table_draw`
  (0x80102980).

The order inside one frame matters: a shot fired in frame n hits in frame n+1 (health 800 to
400 for a kind 0 shot), and the last-hit field is cleared at the start of frame n+2 by the
car update, before the battle code runs.

## Pickups

- Pickup objects are 0x70-byte records. BATTLE 1 has 16 at 0x8014D280. Fields: +0x04 flags
  (4 = touched this frame), +0x0C model handle, +0x38 position, +0x50 type (350..360), +0x5C
  the touching player.
- `battle_pickup_setup` (0x8039133C) builds the pickup table from the object list entries
  flagged 0x20. During the venue set-up each pickup's handler bumps the pickup counter (s8
  0x80399AE0, `battle_counter_inc` 0x80391490), which reads 8 on BATTLE 1. If the count were
  0, the respawn search would loop forever; the ROM has no guard for that.
- `battle_pickups_frame` (0x80390F60) runs after `battle_frame`: it respawns pickups and
  flashes armour. Health and shield pickups come back after a random delay
  (`battle_health_respawn` 0x80390D38, `battle_shield_respawn` 0x80390B10).

## Status effects

`battle_status_fx` (0x8038F938) runs the armour timer and the shield bubble. The armour
pickup sets status bit 0 for 30 s with flash alpha 0xFF; the shield bubble sets status
value 0xA with phase timers of 0.0333 and 0.05 s and goes through grow, hold and shrink. The
shield mask is applied as `& -0x1F`, which keeps bit 0 (armour) set.

## Battle HUD

| function | address | what it draws |
|---|---|---|
| `battle_player_hud` | 0x8038AA8C | per-player weapon markers and icon (below) |
| `battle_healthbar` | 0x80392FE4 | health bar (HUD object callback) |
| `battle_status_icons` | 0x80391650 | status icons |
| `battle_weapon_icons` | 0x80391864 | weapon icons |
| `battle_icons` | 0x80391B00 | battle and coin icons |
| `stunt_score_hud` | 0x80392894 | stunt and score text |
| `battle_scoreboard_hud` | 0x803936A8 | scoreboard and hit markers |
| `battle_ammo_hud` | 0x80393518 | ammo counters |
| `battle_scorch_place` | 0x8038A408 | scorch marks on the ground |
| `battle_hud_setup` / `battle_hud_teardown` | 0x803925D0 / 0x8039244C | set-up and release |

`battle_player_hud` is installed at player +0x304 and called with the player's HUD record:
every frame with a1 = 1 by the main-image dispatchers 0x800B047C and 0x800B08A4, and with a1 = 0
at teardown by 0x800B1FB0.
- With a1 = 0, or when the car is dead, it frees the markers, sets weapon 8 and ammo -1, and
  hides the HUD object.
- Every frame it colours the HUD object with the player colour (alpha at least 0x30 while
  armoured) and shows it in the player's own viewport.
- On a weapon change, weapon 0 builds 5 + 1 lock-on markers and weapon 1 builds 5 markers
  (colour FF FF 2B); every weapon 0..7 selects HUD icon 0xD8 + kind.
- In steady state the markers follow the car. One marker state flashes every 1/30 s and,
  while the flash counter is 5 or more, shows two random markers; the second is the next
  index and wraps to index 1, not 0. The other state runs a ring animation with 1/30 and
  1/15 s timers.

Two other battle-only pieces run in the race frame:
- `race_frame_human_visibility` (0x800AEB54) fills a 4x4 line-of-sight matrix at 0x801613C0
  each frame, casting a world ray between each pair of human players' eye points (5.0 above
  each car). The loop tests i == j too and some pairs twice.
- `rf_car_quad` (0x8008C884) draws each car's ground marker quad, coloured by player, with
  corners from the view's band table in battle.

### Known bug: the battle HUD's stray texture write

`battle_player_hud` can draw with marker handles it has already released. It then writes a
texture address over the list head of the profile / pak-note list, and the console freezes on
the next PLAYERS screen.

- **Trigger.** It needs the resurrect-in-place cheat (`cheat_resurrect_in_place`, 0x801407B0).
  Without the cheat, every battle respawn runs `battle_player_reset` (from
  `respawn_node_select` / `car_respawn_start`), which sets the marker state to 9, so nothing
  can match the old state. With the cheat, `race_respawn_place` drops the car where it is
  without that reset. The sequence:
  1. A player holds weapon 0 (ring) or 1 (lock-on).
  2. The player is killed. The dead path frees the markers (handles -1) and sets weapon 8, but
     leaves the marker state as it was.
  3. In the last dead frame the wreck takes a pickup of the same kind. The pickup handler does
     not check the dead flag.
  4. The first live frame sees weapon == marker state and does not rebuild the markers.
  5. The next fire draws the ring through node -1: `scene_node_tex_set(-1, ...)`.
- **What the original does.**
  - Node -1 is the record before `models[0]`. Its four texture words are
    `ghost_refs_a.count`, `.first`, `.last` (0x8012E6DC..0x8012E6E7) and
    `steady_cam_leg_time[0]`. All four take the ring texture's address (0x802511B0 in the
    run below), again on every fire.
  - At battle end nothing reads the list: the game state goes 0x400000 -> 0x800000 -> 0x10,
    and the walk in `playgame_state_change` that frees pak note images runs only for state
    bit 8.
  - On PLAYERS (state 0x20) the profile list walk follows `ghost_refs_a.first`, i.e. the
    texture. Its first word, the texel bytes 8AABB9AB, is used as the next node's address.
    - The emulated-memory port (c6757b7a) stops with "bad address 0x8AABB9AB" at field 14329.
    - On mupen64plus the game stops delivering frames after the A press on PLAYERS (frozen).
      The control run, where the pickup came one frame late, enters PLAYERS normally.
- **What native does.** `scene_node_tex_set` faults at node -1 with a message naming this
  bug: the owner's decision. The other node -1 uses of the same stale handles (show mode 0,
  hide mode 1) set the hidden bits where the original does (steady_cam_pos[3].z; see
  `scene_node_flags_put`).
- **Reproduction.**
  - Headless runner: `tools/playable/scripts/playthru/u1_battle2p.txt`. Its header gives the
    five `--poke-at` settings (cheat, weapon 0 with ammo, the kill, the pickup in the last
    dead frame). The write happens at field 2628, the reference's PLAYERS fault at 14329.
  - Emulator: `tools/coverage/sessions/_u1_battle2p_emu.txt`, the m64cov session made from
    `tools/coverage/sessions/battle2p.txt` with the same pokes as `pokeb` / `pokeh` steps after
    the battle's first `wait 90`. The kill is followed by 66 frames before the pickup pokes,
    then the battle runs out and A is pressed on PLAYERS (`press 0 0080`).

## Battle set-up

`battle_init` (0x803908D0) sets up the projectile, decal, effect and casing pools and looks up
the resource and sprite handles. The byte at 0x80140BDC is the resource bank count (46 in the
battle captures); every battle name lives in bank 34, and both lookups scan the banks with the
last bank clamped to count - 1. `battle_init_fx_pools` (0x8038D1A8) and
`battle_scorch_reset` (0x8038A8CC, the scorch ring at 0x80399A70..0x80399AD9) reset their
pools at the start.

## Not known

- The battle names of the eight arenas as the N64 menus show them, beyond BATTLE 1..8.
- The extra 100,000 standings case: it depends on a register (s5) compared with player
  +0x358, and its meaning in game terms is not established.
