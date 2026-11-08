# 069: Dreamcast-only battle arenas DM9 and DM10

**Verdict.** The Feb-2000 and Apr-10-2000 Dreamcast prototypes ship two extra battle
arenas, DM9 and DM10, with all five per-level files. Both are **complete enough to
load and drive**: geometry, textures, collision, the four start positions, and the
drone file are all present and consistent. But **neither is a finished arena**:

- **DM9 is a weapons test map built from DM1.** 98.4 % of its triangles are in the
  Apr DM1 mesh, and 103 of its 115 collision polygons are byte-equal to Feb DM1's. It
  is the DM1 stadium bowl with the centre island removed, plus 18 pickups in two rows,
  one of every weapon / power-up type of that era. Ten of those types are not in the
  shipped game.
- **DM10 is a blockout**: a 1000 × 1000 ft tiered grass field with low stone walls,
  built from two stock track textures. It has collision and four corner start nodes,
  but **no pickups**. Its 156-byte WORLDS file holds only the ground object, which is
  why it is so small.

Both arenas are gone from the Aug-1 build and from every later build. In the Feb and
Apr executables they appear only under the placeholder names "DM 9" and "DM 10".

The Dreamcast formats turn out to be close relatives of the N64 ones:

| file | how it relates to the N64 resource |
|---|---|
| DMn.ROM (and .LZS) | same OBJS container family, but little-endian, with PowerVR textures and strip streams in place of TXLD / F3DEX2 |
| WORLDS | the N64 placement format; older 2-section variant in Feb/Apr, little-endian |
| ROAD | the N64 collision file, little-endian; the LE→BE converter is byte-exact against the ROM |
| PATH | byte-identical to the N64 route resource, stored big-endian on the DC as well |
| .LZS | the N64 ROM's own LZSS |

Tools: `tools/dc/`. Outputs: `assets/dc_cut/`. Checks: `tools/dc/test.py`, all 55 pass.
**This is extra content, outside the ROM-faithful build.**

## 1. Builds and files

`tools/dc/gdfs.py` is an ISO9660 reader for the GD-ROM images. It maps each absolute
LBA to the right track file using the .gdi table. `tools/dc/extract_dm.py` copies the
arena files of every build to `assets/dc_cut/raw/<build>/` and writes `hashes.json`
and `hashes.md`.

| build | arenas on disc | compression | 1ST_READ level tables |
|---|---|---|---|
| feb (RUSH_2049 - feb 2000) | DM1–DM10, 5 files each | raw .ROM | 21 entries: TRACK1–6, DM1–DM10, STUNT1–4, OBSTACLE1; display names "DM 1".."DM 10" |
| apr (Apr 10 2000 prototype) | DM1–DM10, 5 files each | raw .ROM | same 21 entries; also references TRK_D9G1 / TRK_D10G1 icons, which are **missing** from its SELTRK.ROM (that file has D1–D8 and S1–S5) |
| aug1 (Aug 1 2000 prototype) | DM1–DM8, 4 files each (no PATHBACK) | .LZS | 19 entries; final names STADIUM, MELEE, TUNDRA, … GAUNTLET; no DM9/DM10 string anywhere on the disc |
| aug7 (v1.000 white label) | DM1 only (trimmed disc, 125 files) | .LZS | as aug1 |

Hash observations (`assets/dc_cut/raw/hashes.md`):
- DM9PATH, DM9PATHBACK and DM10PATHBACK are identical in Feb and Apr. DM10WORLDS is
  also identical. DM10ROAD differs by 4 bytes.
- Feb and Apr DM10.ROM have the same strip geometry (776 vertices, 448 triangles).
  Feb's LANDTEX_03 is 128² plain VQ; Apr's is 512² VQ with mip-maps.
- One 2748-byte PATHBACK (sha1 082f71d0) is shared by DM1/6/7/8/9/10 in both builds.
  It is a placeholder, and the N64 has no backward routes for arenas.
- **Feb DM9.ROM and Feb DM9WORLDS.ROM are big-endian N64-format files.** The
  container has the IMAG/TXLD/OBHD/PLHD/TXHD/OBJS directory with F3DEX2 lists. The
  objects are DM1L1 + SKYSKY, and the WORLDS level name is "DM1". So in February,
  DM9 was an N64-tools build of DM1 used as a stand-in. Feb DM9ROAD is little-endian,
  has DM1 bounds, and has 412 polygons.

## 2. Formats

### 2.1 .LZS (Aug builds): `tools/dc/lzs.py`
This is the N64 ROM's method-1 LZSS (`tools/census/restable.py`, a port of N64
0x80004AFC):
- flag byte read LSB-first; a 1 bit is a literal;
- otherwise two bytes `b0 b1`: `dist = (b0 & 0xF0) << 4 | b1` (counted back from the
  output end) and `len = (b0 & 0xF) + 2`;
- `00 00` terminates;
- there is no size header.

Every Aug arena file decodes to a self-consistent container. ROAD and PATH decode to
exactly the N64 sizes where the content is unchanged.

### 2.2 DMn.ROM: OBJS container, DC variant (`tools/dc/dcobjs.py`)
The header is `u32 dir_offset, u32 n`. The directory is `n × {tag, u32 offset,
u32 count}`, and the tags are stored byte-reversed. The sections are:
- **IMAG** at +8: the texel pool;
- **OBHD**: 0x48-byte object headers;
- **PLHD**: always empty;
- **TXHD**: 0x30-byte texture headers;
- **OBJS**: the strip streams.

Compared with the N64 container (docs/045 sec. 4, `tools/census/objs.py`), there is
no TXLD and everything is little-endian.

**OBHD (0x48 B).**

| offset | field |
|---|---|
| +0x00 | name[16] |
| +0x10 | f32 radius |
| +0x14 | u32 0x00010000 |
| +0x18 | 0 |
| +0x1C | LOD records of 16 B: f32 switch distance, u32 stream offset, 2 × u32 (2 slots; only LOD0 is used by any DM) |

This is the same LOD layout as the N64 OBHD (docs/050 Finding 2).

**TXHD (0x30 B).**

| offset | field |
|---|---|
| +0x00 | name[16] |
| +0x10 | u16 w, u16 h |
| +0x14 | u16 fmt |
| +0x16 | s16 palette (always −1) |
| +0x18 | u32 byte offset into IMAG |
| +0x1C | u32 w24 |
| +0x20 | u32 w28 |
| +0x24 | 12 × 0 |

The decoding rule below was confirmed visually on DM1/DM2/DM9 and by the N64
comparison in sec. 4:
- pixel format: `fmt 0x0102` = RGB565 (opaque), `fmt 0x0002` = ARGB4444 (cut-outs:
  glows, crane);
- `w28 & 0x2000` = **VQ**: a 2048-byte codebook of 256 twiddled 2×2 RGB565 blocks,
  then a twiddled index map;
- otherwise the texture is twiddled 16-bit;
- `w24 & 0x04000000` = mip-mapped, stored smallest level first; the top level is the
  last w·h/4 bytes for VQ, or the last 2·w·h bytes otherwise, before the next
  texture. The sizes add up exactly; for example 512² VQ with mips is
  2048 + 87 381 + 1 bytes.

The other w24 bits (0x20000, 0x30000, 0x140000, 0x880000, 0x900000, 0x8001) and the
w28 bit 0x20000 are not decoded. They do not change the texel layout. The decoder is
`tools/dc/pvrtex.py`, and twiddling is (y0 x0 y1 x1 …) over min(w, h) squares.

**OBJS strip stream (one per OBHD LOD).** The stream is a sequence of 32-bit
little-endian words with flags in the top byte:
- **Header** `u16 tex (0xFFFF = untextured), u8 0, u8 0xA0`, followed by a mode word
  (always 0 in every DM). It starts a new texture group.
- **End of object**: `u8 flags = 0xE0`, followed by one word.
- **Vertex** `u8 colour_slot, u8 uv_slot, u8 pos_slot, u8 flags`. Fields follow in
  this order:

  | flag bit clear | field read | stored in |
  |---|---|---|
  | `flags & 0x10` | f32 xyz | `pos[pos_slot]` |
  | `flags & 0x08` | f32 u, v | `uv[uv_slot]` |
  | `flags & 0x04` | u32 colour (PVR ARGB; bytes B, G, R, A) | `colour[colour_slot]` |

  When a bit is set, the value comes from that slot instead. `flags & 0x20` ends a
  triangle strip.

So vertices are de-duplicated through three 256-entry caches. Strips use alternating
winding. Some U values carry an exporter offset of about 5.24e6 (float granularity
0.5). The exporter rebases them per triangle.

Validation: in all 30 little-endian DM containers (Feb, Apr, Aug), the streams end
exactly at the OBJS section end. There are 1348 strip headers in total, all
`0xA0` / mode 0.

### 2.3 WORLDS: placement (`tools/dc/dcworlds.py`)
This is the same container as the N64 placement resource (`0x78 + level`). The N64
version is big-endian with WHDR/WOBJ/GTLD/GDAT, 104-byte records, and header
`(dir, 4, 1, 0x20)`.
- Aug DC files are the little-endian copy of that format.
- **Feb/Apr files are an older variant**: header `(dir, 2, 1, 0x20)`, only WHDR and
  WOBJ, 100-byte records.

Record layout:

| offset | field |
|---|---|
| +0 | name[16] |
| +16 | f32 rot[9] |
| +52 | f32 pos[3] |
| +64 | u32 0x40 |
| +68 | s16 next, s16 first_child (a scene tree: a world piece lists its pickups as children) |
| +72 | Aug/N64 only: one more u32 |
| then | f32 bbox[6] for world pieces, or the pickup constants (−1, 0, −1, 1, 4, 1) |

GTLD/GDAT (Aug/N64) is a spatial index over the objects: GDAT cells hold float x/z
bounds and child indices, and GTLD lists object indices. It was not decoded further.

### 2.4 ROAD: collision (`tools/dc/road.py`)
This is the N64 road/collision resource (`0x8B + level`; tables in docs/044
sec. 1.2), stored little-endian. Layout:

| part | size | content |
|---|---|---|
| header | 16 B | `u16 0, n_nodes, n_polys, n_verts, n_segs (0 in every arena), vidx_bytes; u32 polylist_bytes` |
| grid nodes | 20 B each | s16, u8, u8, 4 × s16 bounds, 4 × u16 children |
| polys | 24 B each | u16 flags, u16 attr (nverts in the low nibble), s16 frame[9] × 2⁻¹⁴, u16 vidx offset |
| verts | 8 B each | s16 xyz + 5:5:5 fractions |
| vidx lists | byte stream | endian-neutral |
| poly lists | byte stream | endian-neutral |

`road.to_be()` swaps the u16/u32 fields and leaves the byte streams alone.
**Aug DM1/DM3/DM4 convert byte-exact to the N64 ROM resources 145/147/148.** The
other five arenas differ in content and size, but parse.

`world_polys()` ports `trk_vidx_decode`: vertex 0 is in world space, and the others
are in the polygon's plane frame. This gives world-space outlines that line up with
the meshes; see the gameplay previews.

### 2.5 PATH / PATHBACK: drone route (`tools/dc/dcpath.py`)
Stored **big-endian on the DC too**. The Aug DMnPATH.LZS files decode byte-identical
to N64 route resources 156–163 (`0x9E + level`) for all 8 arenas, so the N64 code
reads them unchanged. Partial layout:
- `u16 k` at +0;
- `u16 n_nodes` at +8;
- then `n_nodes × 0x50 B`: f32 pos[3], f32 heading (x, 0, z, 0), u32 0x271, u16
  links;
- then undecoded u16/s16 tables of about k entries.

**Every arena in every build has exactly 4 nodes, and each one sits on a drivable
(type 0) collision polygon.** These are the **four player start positions and
headings**. Arenas have no separate spawn table.

### 2.6 Executables
- Feb/Apr have two 21-entry pointer tables (load base 0x8C010000). The table
  starts are:
  - Feb 0x8C084B48 (display names) and 0x8C084B9C (resource ids);
  - Apr 0x8C092B70 / 0x8C092BC4.
  DM9/DM10 are entries 14/15 (0-based), with the placeholder names "DM 9" /
  "DM 10".
- Pickup name strings per build:
  - Feb lists 10 WEPICON types;
  - Apr lists 18: + AMMO, AUTO, SPED, DAMG, JAM, RAM, SHOC, SONC;
  - Aug lists the shipped set: CANN, GATT, GREN, MINE, MISS, RAM, ROCK, SONC, POWUP
    (+ HEAL/INVS/SHLD/QUES icons).
- Whether the Feb/Apr menus actually let the player pick entries 14/15 needs SH-4
  disassembly. That was not done (open item).

## 3. DM9 and DM10: completeness

| | DM9 (Apr) | DM10 (Apr; Feb same geometry) |
|---|---|---|
| geometry | 1 object DM9L1, 433 tris, placed at (−640, 256, −128), the same placement and bbox as DM1L1 | 1 object DM10L2, 448 tris, 1000 × 1000 ft, y 0–90, placed at (0, 48, 0) |
| textures | 8 (AL_* stadium set, ASPHALT, BR_CONC_3A), 565, mostly VQ | 2: LANDTEX_03 (shared stock track grass, 512² VQ mip) and RK_BLKS_01 |
| sky | none (DM1 has a SKYSKY object) | none |
| collision (ROAD) | 115 polys (65 drivable, 23 wall, 27 type 7 bleachers); 103 equal to Feb DM1 | 253 polys (113 drivable, 140 wall), covers the whole field |
| start positions (PATH) | 4, the same as DM1's | 4, one per corner (±350, 30, ±345) |
| weapon pickups (WORLDS) | 18: GATT CANN INVS MINE MORT ROCK MISS DAMG AUTO GREN HEAL SHLD SONC SHOC RAM AMMO JAM SPED, in two rows on the floor | **none**; WORLDS = header + the ground object + a 2-entry directory = 156 B |
| PATHBACK | the shared placeholder | the shared placeholder |
| menu | name "DM 9"; icon TRK_D9G1 referenced but not on the disc | "DM 10"; TRK_D10G1 missing likewise |

Feb DM9 is not this arena. It is the N64-format DM1 stand-in described in sec. 1.

## 4. Extraction and previews

`tools/dc/export_arena.py <build> <DMn> [name]` writes the following to
`assets/dc_cut/<name>/`:
- `meshes/<name>_mesh.json`: the Rush2049-Mac/Resources venue schema (meta,
  instances, triangles {p, c, uv in GBI 10.5 texel units, tex, m}, materials);
- `meshes/<name>_textures.json` and `textures/<KEY>.png`;
- `<name>.glb` (tools/content/glb.py conventions) and `models/<OBJ>_LOD0.glb`
  (object-local, docs/065 sec. 6 naming);
- `placements.json`, `collision.json` (verts + polys), `ai_path.json` /
  `ai_pathback.json`, `textures_sheet.png`, `report.json`.

Texture keys use their own namespace: the first 8 bytes of
SHA-256("R2049DCTEX1" + w, h + RGBA). They are 16 hex digits but are not docs/062
keys.

Exported sets: `dm9`, `dm10` (Apr), `dm10_feb`, and for validation `dm1_apr` and
`dm1_aug`. `tools/dc/preview.py` renders `previews/<name>_top.png` and
`_oblique.png` with the docs/050 rasterizer. `tools/dc/annotate.py` renders
`previews/<name>_gameplay_top.png`, which shows the mesh plus collision outlines,
start nodes with headings, and pickups.

**Fidelity:** `assets/dc_cut/compare/dm1_n64_vs_dc.png` (`tools/dc/compare_dm1.py`)
shows the N64 battle1 mesh (from the ROM/emulator, docs/050), the converted Aug DC
DM1, and the converted Apr DC DM1. All three use the same cameras and rasterizer.
- N64 vs Aug DC: same layout, texture orientation and vertex colours. 96.4 % of DC
  triangle centroids lie within 1 ft of an N64 centroid; the median distance is
  0.02 ft (`compare/dm1_geometry_check.json`).
- The DC-only roof dome DM1L17 is hidden in that render.
- Apr DM1 is visibly an earlier revision: grey and white walls instead of brown.

## 5. Converter scope: DM9/DM10 as optional extra arenas in the rebuild

Per arena, the decompiled N64 game asks the loader 0x80097798 for four resources
(docs/052): geometry `0x65+L`, placement `0x78+L`, road `0x8B+L` and route `0x9E+L`.
It also reads per-level code tables, all indexed by level and sized for 19 levels:
- names;
- the prop catalog `0x52+track`;
- texture animation (0x8011A840) and flipbooks (0x8011A31C);
- scenery cull masks;
- battle setup.

What maps from the DC data, and how easily:

| N64 resource | from DC | work |
|---|---|---|
| route `0x9E+L` | DMnPATH as-is (same bytes, proven on 8 arenas) | none |
| road `0x8B+L` | `road.to_be(DMnROAD)` (byte-exact on 3 arenas, all parse) | none |
| placement `0x78+L` | WORLDS (Feb/Apr variant) | small: BE swap, widen records 100 → 104 B (the Aug field at +72), synthesize GTLD/GDAT as one root cell holding every object |
| pickups | WEPICON_* names in placement | DM9: remap the 10 cut types (INVS, MORT, DAMG, AUTO, HEAL, SHLD, SHOC, AMMO, JAM, SPED) to POWUP or drop them; DM10: author pickups or reuse a layout (it has none) |
| geometry `0x65+L` | DMn.ROM | the large item, below |
| sky | none in DM9/DM10 | reuse DM1's SKYSKY (DM9 is DM1-based) or any arena sky |
| level tables, menu | none (no names, icons, music, minimap) | host-side tables for levels 19/20; front-end entries; minimap outline from collision |

**The geometry resource has two options.**

1. **Native (faithful path).** Emit an N64 OBJS container: F3DEX2 display lists
   (G_VTX in batches of 32 or fewer, TRI1/TRI2, s10.5 UVs, vertex colours), TXLD
   texture-load lists, CI4/CI8 textures with RGBA5551 TLUTs, and OBHD/TXHD/PLHD
   records. The obstacles:
   - The 4 KB TMEM limit forces textures down to about 64² CI4 / 32×64 CI8 (DM10's
     512² grass goes to 64²; the N64 arenas use 32–64² CI4).
   - s10.5 UV range: DM10's 1000-ft field tiles its grass, so long triangles may need
     splitting to keep |ST| < 1024 texels.
   - A new DL encoder and CI quantizer are needed; the repo has decoders only
     (tools/content/f3dex2.py, rdp.py).
2. **Substitution (cheaper).** Emit a minimal BE geometry container with the right
   OBHD names (DM9L1 / DM10L2), a trivial DL, and no textures. The app's model
   substitution (docs/065 sec. 6) then draws `models/DM9L1_LOD0.glb` from
   `assets/dc_cut/dm9/models/` at full DC resolution. In the meantime, the stand-in
   SceneAssets renderer can use `meshes/<name>_mesh.json` as it is.

**The loader needs a host shim.** The resource ids are dense: `0x65 + 19` is already
the first placement id. So levels 19 and 20 need a host-side mapping from (family,
level) to `Resources/extra/dm9_*.bin`. The per-level code tables also need entries
for 19 and 20, either by enlarging them in the port or by aliasing to DM1's entries
(texture animation and flipbooks: none needed; cull masks: all visible).

**Effort estimate.**

| piece | estimate |
|---|---|
| placement / road / route conversion + pickup remap (tool + checks) | ~1 day |
| loader shim + level-table extension + menu entries | 2–3 days (touches gamecore / app lanes) |
| geometry via substitution | ~1 day |
| geometry native (DL encoder, CI quantizer, TMEM-aware downscale, validation through the HLE renderer) | ~1–1.5 weeks |
| DM10 pickups / sky / minimap authoring | ~1 day |

Everything here must stay **labelled as extra content** (`meta.source` already says
so) and be opt-in, kept out of the ROM-faithful resource set and the oracle gates.

## 6. Checks (`tools/dc/test.py`, 55 PASS)
- Raw extraction matches `hashes.json` (149 files).
- For 8 arenas: Aug PATH equals the N64 route resource.
- Aug ROAD → BE is byte-exact with the N64 road resource for DM1/3/4; the other 5
  parse.
- N64 placement resources parse as BE WORLDS.
- All 30 LE DM containers: the strip streams consume OBJS exactly. Feb DM9 is
  detected as N64-BE.
- DM1 fidelity check: more than 95 % of centroids within 1 ft.

## 7. Open items
- TXHD w24/w28 bits beyond VQ/mip/format: probably filter, clamp or flip flags; not
  needed for the decode.
- PATH tables after the 4 start nodes (k entries; patrol/visibility?) are not
  decoded. The bytes are N64-identical, so the N64 code is the reference.
- WORLDS GTLD/GDAT fields are only partly understood.
- Feb DM9 (N64-format DM1 stand-in) was not rendered. Its F3DEX2 lists could go
  through tools/content's walker.
- Whether DM9/DM10 can be selected in the Feb/Apr menus needs SH-4 disassembly of
  1ST_READ around the level tables (sec. 2.6; the tables are at 0x8C084B48 / 0x8C092B70).
- Strip header mode word and vertex colours: the DC blending / colour mode (e.g.
  whether the colour is a modulate or an offset) was assumed to be modulate. It
  matches the N64 render on DM1.

## 8. Addendum: Retailer Demo (2000-06-30)

Disc: `sf2049-chd/San Francisco Rush 2049 (USA) (EnFrDeEsItNl) (Demo).chd` — IP.BIN title "SAN FRANCISCO RUSH 2049 RETAILER DEMO VERSION", product 9707ND V1.000, build date 2000-06-30. It boots through Sega's GINSU kiosk loader into `RUSH/`.

- Playable data on disc: TRACK1–6, DM1, STUNT3, 13 cars (a demo subset).
- `RUSH/1ST_READ.BIN` level table already has **19 levels** (TRACK1–6, DM1–DM8, STUNT1–4, OBSTACLE1); no "DM 9"/"DM 10", no `TRK_D9G1`/`TRK_D10G1`. So DM9/DM10 were cut **between 10 Apr and 30 Jun 2000**.
- `SELTRK.ROM` contains `TRK_S5G1` (the orphan STUNT 5 outline), as in every build from April on; no STUNT5 data.
- `PATHEDIT.ROM` and the debug fonts are still on the disc.
