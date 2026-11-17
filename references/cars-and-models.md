# Cars and models

This file describes the game's 13 cars as model data: where each car's model is stored, the model
record format all models share, how a car is put together and drawn in a race (body, environment
map pass and four wheels), its textures and colours, and the more detailed car-select showcase
model.

How cars drive is in `car-physics.md`; unlocking cars and parts is in `unlocks-and-cheats.md`; the
display-list and texture rules are in `display-lists-and-textures.md`.

## The cars

There are 13 cars. The ids `CAR1`-`CAR13` (at 0x8011F9F4) and the 13 display names (at 0x8011FA5C)
follow each other in the game image's data. The game's car index is the id number minus one.

| index | id | name | resource | cartridge range |
|---|---|---|---|---|
| 0 | CAR1 | FORMULA 1 | 88 | 0x414850-0x417880 |
| 1 | CAR2 | 8-BALL | 89 | 0x417880-0x41B178 |
| 2 | CAR3 | ROCKET ZX | 90 | 0x41B180-0x41EB2B |
| 3 | CAR4 | MAGNUM | 91 | 0x41EB30-0x42257C |
| 4 | CAR5 | SUPER GT | 92 | 0x422580-0x42602E |
| 5 | CAR6 | BRUISER | 93 | 0x426030-0x429D80 |
| 6 | CAR7 | LOCUST LX | 94 | 0x429D80-0x42CD88 |
| 7 | CAR8 | GX-2 | 95 | 0x42CD90-0x42FB84 |
| 8 | CAR9 | MINI XS | 96 | 0x42FB90-0x4327CE |
| 9 | CAR10 | VENOM | 97 | 0x4327D0-0x435A59 |
| 10 | CAR11 | CRUSHER | 98 | 0x435A60-0x43960D |
| 11 | CAR12 | EURO LX | 99 | 0x439610-0x43CE73 |
| 12 | CAR13 | PANTHER | 100 | 0x43CE80-0x43FE71 |

Car resources are LZSS-compressed OBJS containers, requested as `0x58 + car`. The ROM has no other
car models: the resource table has exactly 13 car entries and nothing else is shaped like one.
Forcing car index 13 hangs the game.

The selected car is kept in the u8 0x8013A075, the per-player cursor bytes 0x803B9FD0 + player in
the front-end overlay, and the u16 0x803BA018. When car select is confirmed, the player's car slot
(0x80153E88 + 8 * player) gets the car index at +1, 0xA0 at +6, and the colour entries at +2..+4
(the team colour in battle, otherwise from the tables at 0x80111604, 0x80111648 and 0x8011168C).

## Model records (OBHD)

Every model in the game, whether a car part, a level piece, a prop or a HUD icon, is an 88-byte
(0x58) record in an OBHD chunk:

| offset | meaning |
|---|---|
| +0x00 | name, NUL-terminated. Names of 13 characters run into the next word (for example `TRACK2WATER01`) |
| +0x0C | for short names, a format word 0x1007xxxx (0x1007E000 in the car-select parts) |
| +0x10 | float bounding radius |
| +0x16 | s16 level count n |
| +0x0C + 16k | float switch distance of level k (k >= 1) |
| +0x20 + 16k | display list of level k |
| +0x24 + 16k | vertex pool base of level k |
| +0x0C + 16n | cull distance (0 = never culled by distance) |

The two pointers of each level are relative to the container until the loader adds the data
address; the display list is then relocated by `dl_relocate` (`rom-and-resources.md`). The level
entries also serve as "parts": `model_part_set` (0x8008B000, `game/render/model_part_set.c`)
writes a value into a part entry and marks it with 0x8000, and `model_record_f10_get` (0x800ABB58)
reads the float at +0x10.

Model ids encode the slot and the record: list `id >> 10` in the table at 0x801161F4 (one pointer
and count per resource slot, below the list count byte 0x80140BDC), record `id & 0x3FF`.

Models switch levels of detail by distance (`tracks-and-roads.md`). For example the second level of
`CAR3FRAME1` switches in at 600 ft.

## Units and axes

Model vertices are s16 in 1/16 ft. In car space x is the width, y the height and z the length, with
the nose at +z. Like the world, car space is left-handed: a viewer with right-handed axes must negate
one axis (x for cars) and reverse the triangle winding, or the car appears mirrored.

The car's orientation matrix is the 3x3 at car+0x2EC. Row 2 is the nose direction; the heading must
be taken from it, not from the velocity (a car can roll backwards).

## A car in a race

A car's resource holds four named objects: `CAR<n>FRAME1` (the body), `CAR<n>HOOD`, `CAR<n>SHEEN`
(the environment-map shell) and `CAR<n>PALETTE`. The wheel is shared by all cars: `WHEELWHEEL1_LOD` in
resource 80 (with the Expansion Pak, together with the rims RIM01-RIM21 and RIMB1-RIMB3) or
resource 81 (without it, with only RIM14 and RIMB1).

In the frame display list a car is drawn in this order:

1. the paint palette load (G_SETTIMG + G_LOADTLUT; for ROCKET ZX the palette is at 0x80384C60 in a
   race);
2. `DE CAR<n>FRAME1`, the textured body;
3. texgen set-up, then `DE CAR<n>SHEEN`;
4. four times: `DA` push-and-multiply the wheel matrix, call the wheel's texture program, then
   `DE WHEELWHEEL1_LOD`.

The wheel matrices are pushed on top of the body matrix, so `inverse(body) * wheel` gives each
wheel's place in car space. All four wheel matrices share the same rotation rows. `CAR<n>HOOD` is not drawn in any observed race
frame.

Car textures have no palette load of their own: they use the paint palette the frame list loaded
before the body. They are CI8 with a full 256-entry palette (palette indices reach 0xD0-0xDF).

### Wheel positions

Wheel centres in car units (1/16 ft), front then rear, x given as +-:

| index | car | front (x, y, z) | rear (x, y, z) |
|---|---|---|---|
| 0 | FORMULA 1 | (44, 8.02, 62.8) | (44, 8, -62.8) |
| 1 | 8-BALL | (44, 8.03, 62.8) | (44, 8, -62.8) |
| 2 | ROCKET ZX | (44, 7.74, 62.8) | (44, 7.75, -62.8) |
| 3 | MAGNUM | (44, 8.02, 62.8) | (44, 8, -62.8) |
| 4 | SUPER GT | (44, 8.02, 62.8) | (44, 8, -62.8) |
| 5 | BRUISER | (44, 7.42, 70.8) | (44, 8.53, -54.8) |
| 6 | LOCUST LX | (44, 7.74, 62.8) | (44, 7.75, -62.8) |
| 7 | GX-2 | (44, 8.02, 62.8) | (44, 8, -62.8) |
| 8 | MINI XS | (40, 8.25, 48) | (40, 7.36, -62.8) |
| 9 | VENOM | (52, 7.86, 76) | (52, 8.13, -70.8) |
| 10 | CRUSHER | (48, 8.09, 88) | (60, 7.92, -89.6) |
| 11 | EURO LX | (44, 8.63, 54.8) | (44, 7.48, -70.8) |
| 12 | PANTHER | (44, 7.74, 62.8) | (44, 7.75, -62.8) |

### Size

Body triangles and the total with four wheels (each wheel at its first level is 44 triangles):

| car | body | total | car | body | total |
|---|---|---|---|---|---|
| FORMULA 1 | 181 | 357 | MINI XS | 156 | 332 |
| 8-BALL | 168 | 344 | VENOM | 168 | 344 |
| ROCKET ZX | 195 | 371 | CRUSHER | 273 | 449 |
| MAGNUM | 167 | 343 | EURO LX | 274 | 450 |
| SUPER GT | 172 | 348 | PANTHER | 176 | 352 |
| BRUISER | 172 | 348 | | | |
| LOCUST LX | 166 | 342 | | | |
| GX-2 | 158 | 334 | | | |

A few body triangles are untextured, drawn in vertex colour (6 on MAGNUM, 4 on GX-2).

### The wheel

`WHEELWHEEL1_LOD` level 0 is a flat, side-facing disc model of 44 triangles: 20 for the faces and
24 for the tread. Its texture program loads one TMEM block holding two textures: a 32x32 CI4 hubcap
(tile 0, palette 0) and a 32x8 CI4 tire tread (tile 2, palette 1), each with mip tiles. The faces
are drawn with tile 0 and the tread with tile 2; it is the only model in the game that samples a
tile other than 0. The wheel's second level draws everything with tile 0. The details are in
`display-lists-and-textures.md`. The amber streaks seen on wheels in game come from the primitive
colour the frame list sets, not from the texture.

### SHEEN

`CAR<n>SHEEN` has the same bounding box as `CAR<n>FRAME1` and is drawn over it as a reflection
pass. Its vertex colour bytes are normals. The frame list loads a 128x64 I4 environment map right
before it and draws it with lighting and texgen on, the combiner `(PRIM-ENV)*T0+ENV` with alpha
`T0*PRIM`, and the decal render mode 0x00504E50 (blended, no depth write). Its model-view matrix is
the body's. Its texture coordinates are generated from the transformed normals and the look-at
vectors the frame list sends with it.

### Colour and visibility

A car's scene objects are set up and updated by code in `game/render/`:

- `car_draw_cb` (0x80093B20, `game/render/car_draw_cb.c`) is the update callback of the body's scene
  object. It mixes the body colour from four palette entries picked by 5-bit fields at
  car+0x344..0x34A (blended towards another entry once the value at +0x5F4 passes 20), steps the
  car's alpha at car+0x360 by 25 towards 255 (or towards 0 while car+0x35A is set), writes the
  colours to the six part objects with `car_parts_color_set` (0x80092FE0), picks the texture with
  `car_model_texture_get` (0x80092B80; table 0x801427C0, entry `player * 3`, or a fixed hulk
  texture), shows or hides two companion objects by game mode and player count, and sets the
  translucency bit (bit 31) of the object.
- The car record has 21 visual slots of 24 bytes at car+0x110 (`car_slots_clear` 0x800B27E4,
  `car_visuals_hide` 0x800B1F30), five part slots at car+0x12C (`car_part_slots_init` 0x800AC8D4),
  trail slots at car+0x290 (`car_trail_slot_init`) and extra animation slots at car+0x2C0
  (`car_anim_slot_init`).
- `car_matrix_frame_scale` (0x800E8CB8) poses the car's scene node from its matrix and can squash
  the y axis by a per-value factor from the table at 0x801106C0.

The player record at 0x80139320 + 64 * player holds the ids of the car's scene objects.

## The car-select model

The car-select screen shows a more detailed model than the race. The front end builds it from a
table of named parts, 19 records of 0x58 bytes (OBHD records) at 0x8028DF50 in a car-select session,
from the garage resource 56:

| parts | contents |
|---|---|
| ENGINE01G1-ENGINE05G1 | engine pieces |
| FRAME01G1-FRAME03G1 | chassis |
| SHOCK01G1-SHOCK03G1 | suspension, modelled on the +x side and drawn mirrored for the left |
| TIRE01G1-TIRE04G1 | four cylindrical tires, 144 vertices and 96 triangles each |
| TRANS01G1-TRANS02G1 | transmission |
| TURNTABLEBASE, TURNTABLEG1 | the turntable |
| BLACK | backdrop quad |

The garage resource also holds the `SHEEN0`-`SHEEN10` models. The body is the same shell as the race
model. The tires have a sidewall profile: radius 15-17 units, width +-6 to +-11. For ROCKET ZX they
sit at x = +-46, y = 16, z = +73 and -70. The engine, frame, shock and transmission parts store
normals in their vertex colours and are lit.

The part display lists share small texture programs (at 0x8028DD70, 0x8028DDE8 and 0x8028DED8 in
that session). They use LOADBLOCK dxt values of the form 2^n - 1 (15, 31, 511) and declare the
palette with a trailing `FD10`, `E8`, `F0 0703C000` group. The tire texture is 2048 bytes with its
palette right after it.

## ROCKET ZX details

ROCKET ZX is a narrow land-speed car with thin exposed wheels, red panels on both sides of a silver
ribbed canopy, one central orange thruster nozzle and four round taillights.

- Its body has 20 textures, all CI8.
- The rear thruster bay uses two textures with mirrored repeat in s: the housing walls (32x64,
  u from 0 to 2 across the bay, mirrored at u = 1) and the nozzle (16x32, u from about 0.07 to 1.82,
  mirrored at the tile seam). The mirror makes the two halves of the bay one round nozzle; with plain
  repeat it shows split and repeated halves.
- The "2049" decal on the tail fin is a 32x16 CI8 texture. It reads correctly on both sides once the
  world's left-handed axes are respected.
- Some UVs run slightly past their texture (v up to about 38 on a 32-texel texture) and rely on
  repeat.

## Not known

- When, if ever, `CAR<n>HOOD` and `CAR<n>PALETTE` are drawn.
- The full car-select part placement for cars other than ROCKET ZX.
- What the per-value y-squash table at 0x801106C0 is used for.
