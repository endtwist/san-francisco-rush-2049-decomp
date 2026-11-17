# Display lists and textures

This file describes what the game sends to the N64's graphics chip: the microcode it uses, how a
frame's display list is built and laid out, the commands, combiners and render modes that occur,
the format of the model display lists stored in the resources, how textures are loaded into TMEM
and sampled, the render state given to each kind of object, and how textures animate.

Where the model display lists come from is in `rom-and-resources.md`; how the scene is walked and
culled is in `tracks-and-roads.md`; car models are in `cars-and-models.md`; HUD and fonts are in
`hud-and-minimap.md` and `front-end-screens.md`.

## Microcode

The graphics microcode is the stock F3DEX2.NoN.fifo 2.08 (text at 0x80028CC0, data at 0x8002DDF0 in
the boot segment). Standard libultra `gbi.h` F3DEX2 encodings apply to every command; there are no
custom commands. "NoN" means the RSP does no near-plane clipping: geometry in front of the near
plane is still drawn, with its depth clamped. The 3D coin icons of the HUD rely on this (their
vertices sit at about z/w = -24).

## Building a frame

Two graphics tasks are double-buffered. The frame record is at 0x80156BE0 + 128 * index (index byte
0x8015F72D); the OSTask inside it is at 0x80156BF0 or 0x80156C70. The main display lists sit at
0x80062390 and 0x80073D50 (frame buffer area + 0x9CC0), the matrix pools at 0x80058xxx and
0x8006Axxx, and the colour buffers at 0x807DDA00 and 0x807BB3C0. The video interface shows the
buffer the previous task finished; the VI's current framebuffer word is at 0x80030A44.

A frame is written in four steps on two threads:

| step | function | thread | writes |
|---|---|---|---|
| begin | `attract_or_transition` (0x800EDDC0, `game/frontend/attract_or_transition.c`) | graphics, on the VI event | picks the frame record, points the command, matrix and 2D-list cursors (0x8015B250, 0x8015B260, 0x801497C8) into it, writes the opening RDP setup (colour image, z image, viewport, screen clear), and starts the 2D list |
| prep | `Effects_UpdateEmitters` (0x800B811C) | game | finishes each view's camera record (0x80150B70), HUD elements and text into the 2D list |
| draw | `ui_frame_draw` (0x800A04C4, `game/frontend/ui_frame_draw.c`) | game | per view: lights and `render_view` (the 3D scene, `tracks-and-roads.md`); then the screen objects, textured and filled rectangles and the HUD sprite slots |
| end | `world_collision_response` (0x800EDACC, `game/track/world_collision_response.c`) | graphics | closes the 2D list, appends `G_DL(2D list)`, FULLSYNC and ENDDL, fills the OSTask (flags 0 or 2 from 0x80114730, reply queue 0x8002ECF8), and posts it to the scheduler queue 0x8002E960. It increments the in-flight task count 0x8002EB70 |

The 2D list is a separate buffer, 0x80124FE8 + 19200 * index, opened by `ui_dl_begin` (0x800A4934)
and closed by `ui_dl_end` (0x800A48C8). Its write cursor is at 0x80149438.

### Layout of a race frame

| part | commands |
|---|---|
| header | `DB060000 00000000` (segment 6), `DE000000` calls to static set-up lists |
| clears | two G_SETCIMG: a fill into the z buffer, then the colour buffer |
| viewport | 320x220, centred at (160, 110) (G_MOVEMEM at 0x80062438). The VI stretches it to full height |
| camera | `DA380007 P` (load projection), `DA380005` (multiply projection), `DA380003` (load model-view), `DA380000` (push and multiply) |
| sky | the sky model, first |
| each object | `D8380002 00000040` (pop), `DA380000 Mobj` (push and multiply the object matrix), then `01` G_VTX of 8 bounding-box corners, `03` G_CULLDL, `DE` call of the object's display list |
| between objects | optional `DE01` branches over disabled blocks |
| end | `G_DL` to the 2D list, FULLSYNC, ENDDL |

The projection matrix holds projection times camera rotation; the model-view holds the object
transform with the camera translation folded in. Matrices are row-vector s15.16 with a 32-deep
model-view stack.

`model_bbox_vertices` (0x800A7E10, `game/render/model_bbox_vertices.c`) writes the eight corners of
a bounding box, times 16 as s16, into the vertex pool at 0x80157248 for the G_CULLDL test.

### Commands the game uses

Across 218 frames (race, battle with split screen, stunt, obstacle, menus, car select, track select,
pause and results), the frame display lists execute these 37 commands and nothing else:

| op | command | notes |
|---|---|---|
| 01 | G_VTX | |
| 03 | G_CULLDL | bounding-box test before each object |
| 05, 06 | G_TRI1, G_TRI2 | G_TRI2 dominates (about 25 to 1) |
| D7 | G_TEXTURE | tile, mip level count, on/off, scale |
| D8 | G_POPMTX | |
| D9 | G_GEOMETRYMODE | |
| DA | G_MTX | |
| DB | G_MOVEWORD | segment 6, light count, fog, clip ratio, perspective normalisation |
| DC | G_MOVEMEM | viewport, lights, look-at vectors |
| DE, DF | G_DL, G_ENDDL | push calls and no-push branches |
| E0 | G_SPNOOP | the enabled optional-block markers |
| E1, E4, F1 | G_RDPHALF_1, G_TEXRECT, G_RDPHALF_2 | 2D rectangles |
| E2, E3 | G_SETOTHERMODE_L/H | |
| E6, E7, E8, E9 | load, pipe, tile and full sync | |
| ED | G_SETSCISSOR | |
| EE | G_SETPRIMDEPTH | |
| F0 | G_LOADTLUT | |
| F2 | G_SETTILESIZE | |
| F3 | G_LOADBLOCK | |
| F5 | G_SETTILE | |
| F6, F7 | G_FILLRECT, G_SETFILLCOLOR | |
| F8, F9, FA, FB | fog, blend, primitive and environment colours | |
| FC | G_SETCOMBINE | |
| FD, FE, FF | G_SETTIMG, G_SETZIMG, G_SETCIMG | |

Never seen: G_BRANCH_Z, G_MODIFYVTX, G_QUAD, G_TEXRECTFLIP, G_LOADTILE, G_RDPSETOTHERMODE,
G_MV_MATRIX, G_DMA_IO and G_LOAD_UCODE.

No frame renders to a texture or reads the colour or depth buffer as a texture. LOD detail and
sharpen are never used.

### Combiners

Fourteen distinct combiner settings occur. Written as cycle 0 | cycle 1, colour then alpha:

| w0 | w1 | formula | typical use |
|---|---|---|---|
| 26A004 | 1FFC93F8 | `(T1-T0)*LOD+T0` both / `CMB*SHADE`, alpha CMB | mip-mapped world (most draws) |
| 127E03 | FF0FF3FF | `T0*SHADE`, alpha T0 / `CMB*PRIM` both | objects |
| 11FE23 | FFFFF3F9 | `T0*PRIM`, alpha T0, both cycles | HUD font |
| 119623 | FF2FFFFF | `T0*PRIM` colour and alpha, both cycles | |
| 127FFF | FFFFF238 | `T0*SHADE`, alpha T0 / CMB | |
| FFFFFF | FFFCF279 | T0 | |
| 26A003 | 1F0C93FF | `(T1-T0)*LOD+T0` / `CMB*PRIM` both | wheels (two-cycle LOD blend) |
| 1217FF | FFFFFE38 | `T0*SHADE`, alpha `T0*PRIM` / CMB | |
| 121824 | FF33FFFF | `T0*SHADE` colour and alpha | |
| FFFFFF | FFFE793C | SHADE | |
| 309661 | 552EFF7F | `(PRIM-ENV)*T0+ENV`, alpha `T0*PRIM` | car SHEEN (environment map) |
| FFFFFF | FFFDF6FB | PRIM | |
| FFFFFF | FFFE7C38 | SHADE, alpha 1 / CMB | untextured geometry |
| 50FE04 | 3FFDF3F8 | `(ENV-PRIM)*T0+PRIM`, alpha T0 / `CMB*SHADE` | |

### Render modes

Nine values of the low othermode word occur (low 3 bits masked):

| value | blender | depth |
|---|---|---|
| C8112230 | `FOG*SHADE_A + IN*(1-A)` / `IN*IN_A + MEM*MEM_A` (anti-aliased opaque) | test, write |
| C8113278 | same, with alpha-from-coverage texture edges | test, write |
| C8104A70 | fog / `IN*IN_A + MEM*(1-A)`, FORCE_BL | test, write, translucent z mode |
| C8104A50 | fog / `IN*IN_A + MEM*(1-A)`, FORCE_BL | test, no write, translucent z mode |
| 00504A70 | `IN*IN_A + MEM*(1-A)`, FORCE_BL | test, write |
| 00504E50 | `IN*IN_A + MEM*(1-A)`, FORCE_BL | test, no write, decal |
| 00504240 | `IN*IN_A + MEM*(1-A)`, FORCE_BL | none (2D) |
| 0F0A4000 | `IN`, FORCE_BL | none (sky) |
| 00000000 | | fill mode |

Only modes with FORCE_BL and a memory operand actually blend with the framebuffer. With an alpha
compare the threshold is the blend colour's alpha.

The high othermode word takes 16 values: cycle type (1-cycle, 2-cycle, copy, fill), point or
bilinear filtering, TLUT off or RGBA16, perspective correction, and LOD on or off.

Five geometry modes occur: `ZBUF|SHADE|CULL_BACK|FOG|SMOOTH` for almost all 3D, the same with
`LIGHTING|TEXGEN` for SHEEN, `SHADE|CULL_BACK|SMOOTH` and `ZBUF|SHADE|CULL_BACK|SMOOTH`, and 0 for
2D.

### Lighting, fog and texgen

Lights are sent again for every object. One directional light plus ambient is used (G_MOVEWORD
light count, G_MOVEMEM lights at offset (n + 2) * 24). For texgen the game sends both look-at
vectors per object (G_MOVEMEM 0x0A at offsets 0 and 24). Fog is the RSP's shade-alpha fog,
`clamp(z/w * fm + fo)`, with the multiplier and offset set per view from the camera's fog range.
Front faces are counter-clockwise.

## Model display lists

The display lists stored in the resources (OBJS chunks) are plain F3DEX2. A level's model streams
are self-contained: each starts with a full vertex load into slot 0, and every triangle refers only
to vertices its own stream loaded. A typical census of one track's streams: about 1,356 G_VTX,
9,115 G_TRI2 and 548 G_TRI1 across 116 streams, with one G_ENDDL each.

### Vertices

G_VTX:

```
w0 = 0x01 << 24 | n << 12 | (v0 + n) << 1
n  = (w0 >> 12) & 0xFF           vertex count
v0 = ((w0 >> 1) & 0x7F) - n      first destination slot
w1 = address of the vertices
```

The vertex buffer has 64 slots; the game's streams use slots 0-31. Mid-stream loads start at slots
0-31. Vertex pools lie before their command streams in memory.

A vertex record is 16 bytes:

| offset | meaning |
|---|---|
| +0x0 | s16 x, y, z (1/16 ft for models) |
| +0x6 | u16 flag (ignored by the RSP; see below) |
| +0x8 | s16 s, t in 10.5 fixed point (texels times 32) |
| +0xC | u8 r, g, b, a, or a normal (x, y, z) and alpha for lit geometry |

In the ROM the flag field has bit 0x8000 set on every record of a block except the last. At load,
`dl_vtx_records_mark` (0x800966D8, `game/render/dl_vtx_records_mark.c`) sets bit 0x4000 on each
record of the first vertex block of every stream. When the mirror option is on it also replaces s
with `(low 9 bits of the flag) << 5` minus s, so textures are mirrored with the geometry.

Triangles: `05 a b c` for G_TRI1 and `06 a b c 00 d e f` for G_TRI2, where each index byte is twice
the vertex slot.

### Texture binds and untextured parts

A stream binds a texture by calling a texture-load display list with a pushing `DE000000`. Geometry
drawn before the first bind of a stream is untextured: those streams turn texturing off
(`D7000000`) and set the combiner `FCFFFFFF FFFE7C38` (shade colour, alpha 1).

### Load-time relocation

`dl_relocate` (0x80096734, `game/render/dl_relocate.c`) runs over every model display list when its
resource loads. It walks the list with its own ten-entry return stack and adds the resource's base
address to the low 24 bits of every address word: vertex loads, the 0xDA, 0xDC, 0xDD and 0xDE
commands, 0xE1 pairs and the image commands from 0xFD up. With a segment argument below 0 it keeps
the segment nibble, otherwise it replaces it.

It also handles optional blocks. A command `E001xxxx target` marks a block for configuration bit
`xxxx`. If bit `1 << xxxx` is not in the load mask, the command is rewritten into `DE010000 target`,
a G_DL branch that jumps over the block; otherwise it stays as a no-op and the block is drawn. The
mask comes from the player count and the BACKWARD option (`tracks-and-roads.md`).

### Mirror mode

When the mirror flag 0x80140A04 differs from the mode a slot's models were last set to,
`res_models_mirror_apply` (0x800965BC) walks the display lists of every model of the slot with
`display_list_traverse` (0x800963E8) and the callback `dl_tri_winding_flip` (0x8008AD6C), which swaps
two vertex indices of every triangle command. `render_view` also flips the look-at matrix in mirror
mode. Together these draw the whole world mirrored with correct winding.

`display_list_traverse` follows 0xDE calls (recursing unless flag 4) and branches, follows an 0xE1
address followed by an 0x04 command when flag 1 or 2 is set, can replace a called address (flag 8),
and hands every other command to the callback.

## Textures

### Texture records

A resource's TXHD chunk holds 0x24-byte texture records:

| offset | meaning |
|---|---|
| +0x18 | image pointer, relocated against IMAG. For a texture flagged as a display-list image, the address of its texture-load display list |
| +0x1C | flags. Bit 27 (0x08000000) tells the flipbook animation to swap this pointer instead of patching G_SETTIMG |

PLHD palette records are 0x18 bytes with the palette address at +0x14. `render_display_list`
(0x80099BFC) builds the load commands for a texture record at run time (used for HUD and 2D
textures) and `tex_tlut_load` (0x80099B30) appends its palette load.

### Texture-load display lists

Level and model textures are loaded by small display lists in the TXLD chunk. A typical one:

```
FD10....  SETTIMG 16-bit, address of the texels
F5100000 07000000   SETTILE 7 (the load tile)
F3000000 07xxxyyy   LOADBLOCK: texel count and dxt
F5......  SETTILE 0: format, size, line, TMEM address, palette, clamp/mirror, masks, shifts
F2......  SETTILESIZE 0
F5/F2 ... more tiles for the mip levels
FD100000 <palette>  E8 (tile sync)  F0 ... LOADTLUT
DF        ENDDL
```

The palette is declared in the texture's own display list (the trailing `FD10 <palette>`, `E8`,
`F0` group). Palettes often sit before the texels in memory. A CI4 texture can load a 256-entry
palette and use only the first 16 entries.

### Formats

Seven texel formats are sampled:

| format | palette | share of sampled tiles |
|---|---|---|
| CI4 | RGBA16 | 65% |
| CI8 | RGBA16 | 16% |
| I4 | - | 13% (fonts, environment maps) |
| IA8 | - | 6% |
| RGBA32 | - | rare |
| RGBA16 | - | rare |
| I8 | - | rare |

The TLUT type comes from G_SETOTHERMODE_H (`E3001001 00008000` sets RGBA16). With TLUT on, every 4-
and 8-bit format indexes the palette.

Distant sky and backdrop textures are mostly CI8. Car body textures are all CI8 with a full
256-entry palette. A CI8 texture read as CI4 shows alternating-column banding, which is a quick way
to recognise the mistake.

### TMEM layout

TMEM is 4 KB, addressed in 64-bit words.

- **Palettes** are loaded to TMEM word 256 and up. Each 16-bit entry is repeated four times across
  its word. A CI4 tile with palette p reads entries `16*p + index`; CI8 reads entry `index`.
- **LOADBLOCK** loads `lrs - uls + 1` texels as a straight run. The dxt field gives the row stride:
  word i belongs to row `(i * dxt) >> 11`, and words on odd rows are stored with their two 32-bit
  halves swapped. A row is `line = (2047 + dxt) / dxt` TMEM words (`line * 8` bytes).
- **dxt = 0** means the data in RAM is already in TMEM order: odd rows are stored pre-swapped. To
  read such an image, swap the two 32-bit halves of every 64-bit word on odd rows (bytes XOR 4).
  Textures with dxt > 0 are stored plain, row by row.
- **32-bit texels** are split: red and green go to the low 2 KB, blue and alpha to the high 2 KB, and
  a 32-bit tile uses `line * 16` bytes per row.
- **Sampling**: texel (s, t) of a tile is at byte `tmem*8 + t*line*8 + s*bits/8`, XOR 4 on odd t.

### Tile size, wrap and clamp

For each axis the image the hardware samples is:

- clamped (clamp bit set, or mask 0): the tile size from G_SETTILESIZE;
- otherwise wrapped (mirrored if the mirror bit is set) with a period of `2^mask` texels, which can
  be larger than the tile size.

When the period is larger than the tile, sampling runs past the tile rectangle into whatever the
load put there. Examples: an 8x32 tile with masks 6 whose s coordinates run to 64; 64x24 CI8 tiles
with mask t 5 that repeat every 32 rows, where rows 24-31 hold the start of the same load's mip
chain; and 56x32, 32x58, 64x52 and 48x32 tiles that wrap at 64. In STUNT4 one 64x31 texture
(maskt 5) has UVs that pass row 31, so the hardware shows whatever an earlier load left in that TMEM
row. Some stunt texture loads stop one TMEM word short of a whole number of rows (2040 of 2048
bytes).

UVs run past one tile on purpose wherever the art was authored for repeat or mirror. The car
thruster textures, for example, use mirrored repeat in s so that one u ramp from 0 to 2 draws a
symmetric nozzle (`cars-and-models.md`).

### Mip maps

Mip-mapping is used throughout: two-cycle mode with G_TL_LOD and the `(T1-T0)*LOD+T0` combiner.
G_TEXTURE's level field gives the number of extra tiles, so a draw samples tiles `tile` to
`tile + level`. One LOADBLOCK holds a whole chain of up to 6 tiles.

Each mip tile is normally the previous level halved, close to a 2x2 box filter of it. Variations
that occur in the data:

- level 0 repeated as tile 1, so magnification blends a level with itself;
- a skipped level: the tile is the base size shifted by the tile's own shift (for example a 32x48
  texture with tile 2 at 8x12, shift 2);
- degenerate tails of 4 texels or fewer (8x1 to 2x1).

### Multi-tile textures

Only one model in the game samples a tile other than 0 or loads two textures in one block: the wheel
`WHEELWHEEL1_LOD`, level 0. Its texture program loads one block holding:

- tile 0 (+ mip tile 1): a 32x32 CI4 hubcap with palette 0;
- tile 2 (+ mip tiles 3 and 4): a 32x8 CI4 tire tread with palette 1, at TMEM word 0x50, mask t 3.

The two palettes are loaded to TMEM words 256 and 272. The wheel stream draws the faces with
`D7000802` (tile 0, one mip level), sets the combiner `FC26A003 1F0C93FF` and TEXTLOD on, draws 20
triangles, then switches to `D7001202` (tile 2, two mip levels) for the 24 tread triangles. The
wheel's second level draws everything with tile 0.

### Run-time changes to textures and palettes

- Texture-load display lists are patched while the game runs (texture animation, below), so the
  same program can point at different images at different times. For example TRACK2's program
  0x8028C578 points at 0x80224750 in one session and 0x80224F30 in another, two frames 0x7E0 bytes
  apart.
- Some palettes are rewritten at run time: on TRACK3 and TRACK5, a few textures are shown with every
  palette entry about 0.82 times darker than stored.
- RAM can hold two copies of a palette that differ slightly (on TRACK4, 0x80282270 holds 0x6319
  where 0x80368548 holds 0x6318 for entry 0).
- A few battle-arena images (on DM8: an RGBA32, two CI8 and three IA8 images) are rewritten in RAM.

## Render state per kind of object

Level and prop streams almost never set their own render mode. The draw driver sets the othermode
and combiner in the frame list before calling the object, so the same stream can be drawn opaque or
blended depending on what it is.

| objects | render mode | effect |
|---|---|---|
| level pieces, by default | C8112230 | opaque, z test and write |
| car bodies and wheels | C8104A70 | blended, z write |
| coins (glow), smoke, rocket flames, flags, weapon icons, some level pieces (for example TRACK1L53580, DM3L51) | C8104A50 | alpha blend, fog, z test without write |
| coin bodies (GOLDCOING_COIN, SILVERCOINS_COI) | the stream sets C8113278 after the call | cut-out at alpha 0.5 inside the blended glow (COIN_GLOWG1) |
| CONE1G1 | C8104A51 with blend alpha 0xBE | alpha compare |
| car SHEEN | 00504E50 | decal, blended, no z write |
| sky | 0F0A4000 (STUNT1: C8112230) | no depth |

`CAR<n>SHEEN` is a second pass over the car body: the frame list loads a 128x64 I4 environment map
and turns on texgen just before it, with lighting on, the combiner `(PRIM-ENV)*T0+ENV` and alpha
`T0*PRIM`. Its vertex colour bytes are normals. The texgen scale is the libultra convention: a normal
component from -1 to 1 spans `scale / 64` texels.

## Texture animation

`tex_anim_update` (0x800BD2C8, `game/objects/texanim.c`, also `game/render/tex_anim_update.c`)
runs once per frame. It returns at once when bit 8 of the game state 0x801174B4 is set and
0x80156994 is zero. Its `ticks` argument is the u32 at 0x8002EB98 at call time (2 in a race).
It works on two per-track tables indexed by the track number (s8 0x8014978C).

### Palette and scroll entries (0x8011A840[track])

20-byte entries, ended by a null owner. Each has a countdown at +0xC, refilled with
`rate * 0.0333333` when it runs out; then the entry's type runs:

| type | action |
|---|---|
| 0, 1 | rotate palette entries first..last right or left by one |
| 2, 3 | swap, or rotate three ways, blocks of entries |
| 4, 5, 6 | step three fixed palette entries through three colour states |
| 7, 8 | chase lights: light a row of entries one by one |
| 9, 10 | scroll the texture in s or t: `cur += step * ticks`, wrapped by the period; tile offset = `cur >> 2` |

Scrolling rewrites the upper-left fields of every G_SETTILESIZE in the texture's display list with
`tex_dl_scroll` (0x800BD104). The first tile's size is remembered and the offset is halved for each
smaller mip tile until it fits. The image in TMEM does not change, only the tile origin. TRACK1's bay
water BRI_WATER2 is type 10 with step -2 and period 0x400 (display list 0x802A49A8), and its seven
mip tiles shift by 0x39, 0x39, 0x1C, 0x0E, 0x07, 0x03, 0x01. GREENFLAME2 and ROKTFLAME are type 9.

### Flipbooks (0x8011A31C[track])

20-byte entries, ended by a zero count: frame count, TXHD index, direction, current frame, timer,
period and a pointer to the frame table (each frame: name, TXHD pointer, image). When the timer runs
out the frame steps up or down with wrap, and the image address is written into the first
G_SETTIMG of the texture's display list (`tex_dl_set_image`, 0x800BD080), or the record's display
list pointer is swapped when TXHD flag bit 27 is set. Entries that use the frame table 0x8011905C
are skipped when 0x80156994 is zero on tracks 0-5. The TRACK1 barrier lights (AL_BARRIER*) change
every 0.25 s.

### Animated textures per level

| level | scrolling | flipbooks |
|---|---|---|
| TRACK1 | BRI_WATER2, ROKTFLAME | AL_BARRIER1, AL_BARRIER1BN, 1CN, 1DN, 1N |
| TRACK2 | AROWGRN, BRI_WATER2, ROKTFLAME | AL_BARRIER1, LIGHT1-10 GRN/RED signals |
| TRACK3 | AROWGRN, MAGMA, ROKTFLAME, VAPORS | AL_BARRIER1, LIGHT1_RED_MED |
| TRACK4 | ROKTFLAME | AL_BARRIER1N, WARN90ON |
| TRACK5 | AROWGRN, BRI_WATER2, ROKTFLAME | AL_BARRIER1 |
| TRACK6 | - | AL_BARRIER1, LIGHT1-10 PURP signals |
| DM1 | - | AL_BARRIER1 |
| DM3 | VAPORS | FIREWALL01 |
| DM4 | VAPORS | AL_BARRIER1, FIRETORCH01 |
| DM5 | AROWGRN | AL_BARRIER1, LIGHT1-10 GRN/RED signals |
| DM6 | AROWGRN | LIGHT1-4 PURP |
| DM8 | - | AL_BARRIER1, FIRETORCH01, LIGHT1-6 GRN, STEAM01/05/08 |
| STUNT1, STUNT2 | AROWGRN, ROKTFLAME | - |
| STUNT3 | BRI_WATER2, BRI_WATER3, ROKTFLAME | STEAM01/05/08 |
| STUNT4 | ROKTFLAME | - |
| OBSTACLE1 | AROWGRN, MAGMA | AL_BARRIER1, FIREWALL01, FIREWALL07 |

DM2 and DM7 have no animated textures. No level uses the palette types 0-8 in the captured races.

## 2D drawing

HUD, menu and font graphics are drawn as texture rectangles in the 2D list. `draw_tex_rect`
(0x80087110, `game/render/draw_tex_rect.c`) clips a rectangle against the clip box (left 0x8012E60C,
top 0x8012E668, right 0x8012E610, bottom 0x8012E674), adjusts s and t to match, and appends G_TEXRECT
with its two follow-up words: `E1` carrying s and t (10.5) and `F1` carrying the steps dsdx and dtdy
(in 1/1024). Flag word 0x8012E608 selects mirrored variants (bit 4 horizontal, bit 8 vertical) and
bit 0x8000 doubles the height. In copy mode the rectangle is one pixel larger on the right and
bottom and the step is in 1/1024 or 1/512.

The encoding is the standard one: `w0 = E4 | lrx << 12 | lry`, `w1 = tile << 24 | ulx << 12 | uly`,
coordinates in 10.2.

Fonts are 4-bit intensity (I4) atlases 96 texels wide with glyphs packed edge to edge. Their colour
comes from the primitive colour: the combiner is `T0*PRIM`, so the drawn colour is texel times
PRIM and alpha is the texel. A font's metrics are 12-byte records `[code][bank][x0][y0][x1][y1]` plus
6 padding bytes; the main menu fonts have 68 glyphs (upper case, digits and punctuation, no lower
case). The main-menu background (circuit board and sphere) is drawn as 35 colour-indexed strips sharing
one 256-entry RGBA5551 palette, each loaded with a 16-bit G_SETTIMG and LOADBLOCK and drawn through
a CI tile. The sphere's lime tint comes from G_SETPRIMCOLOR (127, 240, 0) multiplying the texels.

## Not known

- Whether any optional geometry block (the `E001` markers) is enabled in some configuration that was
  never captured, such as two-player or BACKWARD races on TRACK1 and TRACK6.
- The animation phase of TLUT colour animations (types 0-8): no captured level uses them, so they
  are known only from the code.
