# Input and controls

How a controller press reaches the car: controller start-up, the pad read on the sim thread,
the game-side poll with auto-repeat, the player bindings, and the conversion into steering,
gas, brake, gears and the reset request. The physics that uses these values is in
`car-physics.md`. Controller Pak and Rumble Pak access is in `controller-pak-and-saves.md`.

## Two threads, one path

Two threads touch the controllers:

```
sim thread (entry 0x800E7808, scheduler client)
  pad_init 0x800E7710         once: osContInit
  every tick:
    pad_read 0x800E73D8       osContGetReadData, remap to game bits
    pad_process 0x800E7134    sticks, calibration, held / pressed words
    if the sim run flag (0x801525F0) is set:
      race_sim_step 0x800E6AF8 -> car_controls 0x800E681C

game thread, once per rendered frame
  process_inputs 0x800C997C -> controller_poll 0x800C95DC
```

There are two sim ticks per rendered frame (60 ticks a second, 30 frames a second). So in
one frame the order is: read (tick 1), car controls, the game-side poll, read (tick 2), car
controls. Gear changes happen on the first read's press edge.

The input sources are in `game/input/`: `pad_init.c`, `input_init.c`, `pad_process.c`,
`controller_poll.c`, `process_inputs.c`, `pad_stick_scale.c`, `car_controls.c`,
`car_steer_input.c`, `car_pedal_input.c`, and `input.c` (a hand-written version of the whole
path on the RDRAM mirror, including the part of `pad_read` after `osContGetReadData`).

## Controller start-up

`pad_init` (0x800E7710) creates the SI message queue 0x80035458, takes the pak lock (the
queue at 0x801497D0), calls `osContInit` (status at 0x80149440, bit pattern at 0x80111950),
releases the lock and clears the rumble flag of the four pad records.

`input_init` (0x800E7038) runs on its first call (when 0x80111954 is 0):
- it sets every player's state and mode to 1;
- it sets the stick calibration ranges to 70;
- it creates the input mutex (queue 0x801497A8);
- it waits while the bit pattern byte at 0x80111950 is 0x80, a byte compare, and only
  another thread can end that wait;
- it runs `controller_poll`.

`osContInit` sleeps until 500 ms after power-on. On real hardware nothing waits: the CPU's
COUNT is already far from 0 when the game starts (PIF and IPL3 time), and the main thread
spends about 22 video fields inflating the game's code image first. In an emulator capture
`osContInit` runs at field 22, the first pad read at field 23, and the game thread's first
frame at field 24. Before the game thread first runs, the game state word 0x801174B4 still
holds its static value 0xFFFFFFFF.

## Button bits

`pad_read` remaps each libultra button through the table at 0x8011FAD4 (19 entries) into the
game's own bit layout:

| game bit | value | button |
|---|---|---|
| 0 | 0x00001 | START |
| 1 | 0x00002 | A |
| 2 | 0x00004 | B |
| 7 | 0x00080 | Z |
| 8 | 0x00100 | L |
| 9 | 0x00200 | R |
| 10..13 | 0x00400, 0x00800, 0x01000, 0x02000 | D-pad up, down, left, right |
| 14..17 | 0x04000, 0x08000, 0x10000, 0x20000 | C up, down, left, right |
| 18 | 0x40000 | the reset combination (hardware bit 0x0080): recalibrate the sticks |

## Pad state

| address | contents |
|---|---|
| 0x80156CF0 + 0x10 x port | pad record: s8 connected, u32 buttons (game bits), s8 stick x, s8 stick y, u8 analog trigger bytes at +12 and +13, rumble flag |
| 0x8013FED0 | u32[4] buttons held this tick |
| 0x801403C0 | u32[4] buttons newly pressed this tick |
| 0x80149B30 | u32[4] previous held word |
| 0x80149B10 | u32[4] press latch: presses since the last game-side poll |
| 0x80149B50 | raw stick bytes |
| 0x80149AF8 | s8[4][2] stick calibration range |
| 0x80140620 | f32[4][2] normalised stick, x then y |
| 0x80149B74 | s8[4] per port: the stick also drives the D-pad bits |
| 0x80156978 | u32[4] game side: held |
| 0x80156998 | u32[4] game side: pressed since the last poll |
| 0x80143A00 | u32[4] game side: auto-repeat pulses |
| 0x80156958 | game side: stick values |
| 0x80156944 / 0x8015694C / 0x80149784 | "any port" held / pressed / repeat words |
| 0x80149B90 + port x 0x80 + bit x 4 | tick of each button's last press or repeat |
| 0x80149B64 | ports enabled for the "any port" words |

`pad_process` (0x800E7134), per port:
- a disconnected pad zeroes its raw sticks and resets its calibration to 70;
- a connected pad copies its stick bytes;
- with 0x80149B74[port] set, a stick beyond -56 / +57 also sets the D-pad bits;
- bit 18 resets the calibration;
- each axis range grows by 1 per read (up to 127) while the stick exceeds it;
- it writes the held word, the pressed word, adds the presses to the latch, keeps the
  previous word, and writes the normalised sticks.

The normalised stick is `pad_stick_scale` (0x800C9590): raw x range / calibration, clamped to
the range, which gives values in -1..1. The input layer has no dead zone; dead zones are
applied by the steering and brake code below.

The y axis has its own calibration byte. (A decompilation error once compared and widened the
x byte for the y axis; the ROM uses byte 1 for y.)

## Game-side poll and auto-repeat

`controller_poll` (0x800C95DC) takes the input mutex and builds the game's snapshot:
- it refreshes the last-input tick (0x80111958) when asked;
- it clears the "any port" words;
- while the suppress counter (u8 0x80111960) is nonzero it counts down and zeroes all
  game-side words and sticks;
- otherwise, per port, it scales the raw sticks into 0x80156958, copies the held word,
  copies and clears the press latch, and generates repeats.

A repeat pulse fires when a button is first held, and again whenever it has been held for
0.2 s since its last pulse. 0.2 s comes from 0x80123F94 and the tick rate 60.0 from
0x8002AFB4, so the delay is trunc(0.2 x 60) = 12 ticks. START never repeats. Menus read the
repeat words; for example the SELECT TRACK screen reads left and right as 0x1000 / 0x2000 in
the "any port" repeat word 0x80149784, so the D-pad and the stick both work there.

`process_inputs` (0x800C997C) then copies each local player's pad (held, previous, pressed,
both stick axes) into that player's record. A record whose port is 5 (no pad), or whose
index is at or beyond the number of human players (s16 0x8014A108), gets zeros.

## Player records and bindings

The player (controller binding) records are at 0x8014A118, 0x4C bytes each, four of them.

| offset | meaning |
|---|---|
| +0x00 | car index |
| +0x01 | controller port (5 = none) |
| +0x02 | 0 active, 5 inactive |
| +0x04 / +0x08 / +0x0C | pressed / held / repeat words |
| +0x10 / +0x14 | stick x / y |
| +0x18 | ten bindings, 4 bytes each (map slots 0..9, below) |
| +0x48 | pointer to the player's profile handle |

A binding is either a button mask (tested against the held or pressed word) or a "kind"
code for an analog control. The map slots and the default player 1 bindings seen in a race:

| slot | offset | use | default |
|---|---|---|---|
| 0 | +0x18 | gas | A (0x2) |
| 1 | +0x1C | brake | B (0x4) |
| 2 | +0x20 | steering kind | 0x13, the stick with a cubic curve |
| 3 | +0x24 | gear up | R (0x200) |
| 4 | +0x28 | gear down | C-down (0x8000) |
| 5 | +0x2C | reverse | C-left (0x10000) |
| 6 | +0x30 | pressed this frame -> car+0x732 (reset request) | C-up (0x4000) |
| 7 | +0x34 | not read by the car controls | L (0x100) |
| 8 | +0x38 | not read by the car controls | D-right (0x2000) |
| 9 | +0x3C | held -> car+0x731 (wings; fires the weapon in battle) | Z (0x80) |

Binding kinds for analog controls:

| kind | meaning |
|---|---|
| 19 (0x13) | stick, cubic curve, no dead zone |
| 25 (0x19) | stick, linear with a +/-0.05 dead zone (constants 0x80124498..0x801244A0) |
| 21, 22 (0x15, 0x16) | the analog trigger bytes of the pad record (+12, +13), / 255 |

`controls_map_apply` (0x800D7E88) loads the bindings. For each human player it picks a
ten-byte configuration row: the default row 0x8013C228 when the mode flag is set, else the
player's row at 0x8013C068 + 10 x port. A changed row (flag 0x80139300[port]) is saved to the
player's profile. Each of the ten bindings is then looked up from its configuration byte in
the button table 0x801118E4.

## Car controls

`car_controls` (0x800E681C) runs inside the sim step for every human player with a car,
unless a pause or attract panel is up (0x801170FC nonzero) or game state bit 0x8 is set. It
runs the pedals, the steering and the manual gear step. It then sets:
- car+0x731 = map slot 9 held (off in race kind 2 or when frozen);
- car+0x732 = map slot 6 pressed this frame (off in race kind 6 or when frozen).

While controls are frozen (0x8013FECB) steering, gas and brake are all 0.

### Steering (`car_steer_input`, 0x800E627C)

- s = the normalised stick x of the player's pad.
- Kind 25 cuts out a dead zone and keeps a linear curve. Every other kind uses
  s = |s| x |s| x s.
- The result is rounded to steps of 1/127: trunc(s x 127 +/- 0.5) / 127.
- It only replaces the previous value when it changed by more than 0.01 (0x801244A4 /
  0x801244A8).
- It is negated when the mirror flags (0x80151AD8, 0x80140A04, 0x8013F1D9) call for it.
- The result goes to car+0x720.

### Gas and brake (`car_pedal_input`, 0x800E6460)

Gas (car+0x72C) and brake (car+0x728) each come from their binding:
- stick kinds 19 and 25 read the stick y; the brake reads -y with a dead zone below 0.2
  (0x801244AC);
- kinds 21 and 22 read the trigger bytes / 255;
- otherwise the binding is a button mask tested against the held word, giving 0 or 1.

The reverse button (slot 5) forces the gas to 1. The no-brake flag (0x8013F2FC) forces the
brake to 0. Both values are rounded to steps of 1/15.

### Gears (`car_manual_gear_update`, 0x800E6AE8, called from `car_controls`)

- The reverse button forces gear -1 (and full gas, above).
- An edge on gear down gives max(gear - 1, 1); gear up gives min(gear + 1, 4).
- When reverse is released, or the gear is 0, a gear is picked from the car's speed / 4
  against the thresholds 51, 81 and 111 (0x33, 0x51, 0x6F).

The gear field car+0x730 is also written by the respawn code and the automatic gearbox, so
not every gear change comes from the pad.

### Reset request

car+0x732 is the player's reset request. The sim step acts on it only when all of these
hold:
- the game mode is not 6 (battle), or car+0x640 is set;
- the race is running (state 0x400000);
- the car is driving (car+0x6C4 == -1);
- the race record's +0xEF (finished) and +0x359 are 0;
- 0x8013FECB is 0;
- the elimination rule 0x80142760 is off, or the car is slower than 10 with record +0x358
  at 0.

In stunt mode it first ends the player's stunt combo (`stunt_abort`, 0x800C3578). It then
sets car+0x6CC = 1 and starts a respawn with `car_respawn_start` (0x800C54F0). In ghost races the replay reader can set the
same byte. See `race-rules.md` for the respawn.

### Automatic clutch

`car_auto_clutch` (0x800E5C9C) sets car+0x724 for every local player before the car step;
see `car-physics.md`.

## Game state bits that matter for input

The game state word is at 0x801174B4. A second mask word at 0x801174BC is written with 0x40000
and 0x40 by other code; neither word holds buttons.

| bit | meaning |
|---|---|
| 0x00000008 | controls off and lap counting off (set in attract demos) |
| 0x00200000 | pre-GO grid and countdown |
| 0x00400000 | racing (race clock running) |

## Pause

The in-race panel kind (s32 0x801170FC) is the game's own pause indicator.
`pause_panel_setup` (0x800B4FB0, `game/frontend/pause_panel_setup.c`) stores it. Kind 1 is
the pause panel; the pause sub-screens and attract panels use other values.

- While it is nonzero the game loop runs only the object, effect and pad updates and returns
  before the countdown and the race step. `explosion_flipbook_update` also returns at once.
- It reads 0 while driving, 1 from the frame START opens the pause menu, and 0 again after
  CONTINUE or START.
- The game state stays 0x400000 the whole time, so the state word alone cannot tell a
  paused race from a running one.
- A selects the highlighted pause item, and the pause menu can be navigated with the stick
  alone.

The native apps use this: they send gas and brake from the arrow keys only while racing and
not paused, so Up in the pause menu does not press A.

## Not known

- What map slots 7 (L) and 8 (D-right) do. The car controls do not read them; other code
  (for example the camera view buttons) may.
- The full button table 0x801118E4 (configuration byte to binding) as the CONTROLS menu
  presents it.
