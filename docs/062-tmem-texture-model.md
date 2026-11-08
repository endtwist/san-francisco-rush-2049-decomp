# 062 — TMEM texture model for extracted assets (multi-tile fix)

Status: done (2026-11-08). Owner: content/extract lane. Ground rules: docs/040;
asset policy: docs/056 sec. 9 (extracted textures/models are first-class, keyed
per tile, one resources folder).

## 0. Summary

* **Bug:** the docs/050 walker (`tools/content/f3dex2.py`) bound "one texture
  per `G_DL` call" and always decoded **tile 0** of the called texture program.
  Every car's wheel program loads ONE block into TMEM that holds two textures —
  tile 0 (+ mip tile 1) = 32×32 CI4 hubcap with palette 0, tile 2 (+ mip tiles
  3, 4) = 32×8 CI4 tire tread with palette 1 — and the wheel stream draws the
  faces with `G_TEXTURE` tile 0 (`D7000802`) and then the 96 tread triangles with
  tile 2 (`D7001202`). All 13 cars shipped the hubcap on the tread.
* **Fix:** a real RSP/RDP texture-state interpreter with an emulated 4 KB TMEM
  (`tools/content/rdp.py`, `tools/content/dlwalk.py`). Every triangle now gets
  the tile the RDP samples. Cars, all 6 tracks, 8 battle arenas, 4 stunt arenas
  and OBSTACLE1 were regenerated (mesh JSON, `.rgba`, manifests, PNG, GLB).
* **Keys:** textures are keyed by a content hash per tile (sec. 3; C reference
  `tools/content/texkey.c`, bit-identical to the Python), so the future Metal
  renderer computes the same key from its TMEM cache and finds
  `packs/<key>.png`.
* **Validation:** Rice dumps (pixel compare, 0 mismatches on 2 188 exported
  tiles; the 13 tread tiles are Rice-exact), per-object crops of frame replays
  vs emulator screenshots (tread MAE 3.8–10.3 vs 20.7–45.8 for the old model, in
  all 21 frames that show treads), a census of every venue/prop/car stream, UV/tile
  fit, and a re-extraction-equals-export check from the archived dumps.
* **Other objects affected:** none uses a non-zero tile or a multi-texture load
  besides `WHEELWHEEL1_LOD` LOD0 (sec. 6). The hardware model did change other
  venue output in three ways (sec. 6.2): untextured ("SHADE") triangles are now
  kept in tracks/battles, 2^mask wrap periods larger than the tile are decoded
  as the RDP samples them, and identical images share one key.

![stunt1: ours (TMEM) | emulator | legacy model; bottom: zoomed wheels](062-stunt1-wheels.png)

## 1. Diagnosis (car 3, MAGNUM, dump `dumps/m64-content/car_03_race.bin`)

Frame DL before the wheel draw: `DE000000 8037DAD8` (texture program), then
`DA` push wheel matrix, `DE000000 8037F8C8` (`WHEELWHEEL1_LOD` LOD0).
Program 8037DAD8:

```
FD100000 00378FB8  SETTIMG 16b               F2000000 0007C07C  tile 0 = 32x32
F5100000 07000000  tile 7 (load)             F5400400 00014050  tile 0 CI4 line 2 tmem 0 pal 0 mask 5/5
F3000000 07197000  LOADBLOCK 408 texels      F2000000 0103C03C  tile 1 = 16x16 (mip of 0)
FD100000 003792E8 .. F5000100 .. F0 ..       F5400240 01010441  tile 1 tmem 0x40
   LOADTLUT 16 entries -> TMEM 256 (pal 0)   F2000000 0207C01C  tile 2 = 32x8
FD100000 00379308 .. F5000110 .. F0 ..       F5400450 0210C050  tile 2 CI4 line 2 tmem 0x50 PAL 1 maskt 3
   LOADTLUT 16 entries -> TMEM 272 (pal 1)   F2.. tile 3 16x4, F2.. tile 4 8x2 (mips of 2)
E3001001 00008000  TEXTLUT RGBA16
```
Wheel stream: `D7000802` (tile 0, 1 mip level, on), `FC26A003 1F0C93FF`
(2-cycle LOD blend × shade), `E3000F00 00010000` (TEXTLOD on), 20 tris,
`D7001202` (tile 2, 2 mip levels) 24 tris (= 96 for 4 wheels), `D7000002`,
`E3000F00 0`. LOD1 of the wheel draws everything with tile 0 (correct).

## 2. The model (`rdp.py`, `dlwalk.py`)

`dlwalk.Walker` interprets F3DEX2 in two modes, with `rdp.RDPState` holding the
texture state:

* **stream mode** (object streams): geometry + RDP state; `G_MTX`, `G_POPMTX`,
  `G_MOVEWORD`, `G_MOVEMEM` and unknown opcodes raise (plan 040 B.5). `G_DL`
  push is a real call (the game's texture programs are called this way);
  `G_DL` nopush is a forward branch, the skipped block is walked on a state copy
  and reported (`*_branch_skipped.json`, unchanged from docs/050).
* **frame mode** (the frame DL left in RDRAM): also matrices (projection /
  modelview stack, segments), all RDP commands; object calls are intercepted to
  snapshot the state an object inherits.

`RDPState` implements (encodings from gbi.h F3DEX2, behaviour per the N64
manual / angrylion-rdp-plus):

| command | modelled |
|---|---|
| `FD` SETTIMG | fmt, siz, width, address |
| `F5` SETTILE | fmt, siz, line, tmem, palette, cms/cmt, masks/maskt, shifts/shiftt per tile 0–7 |
| `F2` SETTILESIZE | uls/ult/lrs/lrt (10.2) |
| `F3` LOADBLOCK | `(lrs-uls+1)` texels; word *i* on an odd line (`(i·dxt)>>11` odd) stored half-swapped; 32-bit texels split RG→low 2 KB, BA→high 2 KB |
| `F4` LOADTILE | rectangle, odd rows half-swapped |
| `F0` LOADTLUT | entries quadricated into TMEM words `tmem+i` |
| sampling | byte `tmem·8 + t·line·8 + s·bits/8`, XOR 4 on odd *t*; TLUT entry (CI4: `pal·16+idx`, CI8: idx) = TMEM word 256+e; with TEXTLUT on, every 4/8-bit format indexes the TLUT (RDP en_tlut) |
| `D7` G_TEXTURE | tile, level (mip tiles tile+1..tile+level when TEXTLOD on), on, scale |
| `E2/E3/EF` othermode | cycle type, TEXTLUT, TEXTLOD (masked field updates) |
| `FC` combiner | texel dependence per cycle (1-cycle: cycle-1 equation; 2-cycle: cycle 1 + cycle 0 through COMBINED) |
| `FA/FB` prim/env, `D9` geometry mode | colour constants for SHADE alpha, `G_LIGHTING`/`G_TEXTURE_GEN` flags |

A triangle is **textured** when `G_TEXTURE` is on and the combiner reads TEXEL0
or TEXEL1; otherwise it is exported with key `SHADE` (vertex colour; alpha =
the combiner's constant alpha when its alpha equation does not read shade alpha).

**Initial state.** Venue streams are walked from the frame DL's state at its
first venue-object call (cycle type 2-cycle, TEXTLUT RGBA16, combiner …) with
TMEM marked **empty and zeroed**: a triangle that samples TMEM its own stream
did not load inside its tile rectangle is dropped and counted
(`stale_tmem_tris`; 0 in every export). `report.json → state_dependence` walks
every stream the frame actually calls from the state *it* inherited there and
compares per-triangle keys/tiles/flags: 0 differences in all 19 venues.
Car parts are walked from the snapshot taken at their call (the paint TLUT and
the wheel program are loaded by the frame DL itself).

**Effective image of a tile** (per axis): clamp (`cm & 2` or `mask == 0`, RDP
clamp-enable rule) → the tile size, sampler clamp; else the wrap period `2^mask`
(mirror if `cm & 1`), which may be larger than the tile: the RDP then samples
on past the tile rectangle (stunt1 8×32 tile with masks 6 — s runs on into the
next TMEM row; track5 64×24 CI8 with maskt 5 — rows 24–31 are the mip chain of
the same LOADBLOCK). Texels outside the tile rectangle that the tile's **own**
load(s) did not write are defined as **value 0** (`foreign_texels` /
`unknown_texels` in the manifest), so an image never depends on what an
earlier draw left in TMEM. (A first version kept those texels — track4 then
split into 305 keys for 261 textures because the leftovers differ by stream
order; zeroing restores 261.)

**UVs.** Exported UVs are tile-relative 10.5 values:
`s · scale(G_TEXTURE, 0xFFFF = 1) · 2^-shift − uls·8` (same for t). In the
current exports scale, shift and uls are all identity (no exported UV changed
value), but the rule is applied.

**Mips.** When a draw has TEXTLOD on, the tiles tile+1..tile+level are decoded
too: manifest `mips` lists their keys, PNGs are in
`assets/{cars,tracks}/<name>/textures/<name>_mip_<KEY>.png` and
`<name>_mips.json` (assets only; the app samples the base tile).

## 3. Texture key (shared spec for the renderer)

`key = first 8 bytes of SHA-256(canonical bytes)`, as 16 upper-case hex digits.

```
"R2049TEX1"            magic/version (9 bytes)
u8  fmt, u8 siz        tile G_IM_FMT / G_IM_SIZ
u16 w, h (BE)          effective image size (sec. 2)
u8  mode_s, mode_t     0 wrap, 1 mirror, 2 clamp (effective)
u8  tlut               0 none, 2 RGBA16, 3 IA16 (TEXTLUT in force and siz 4/8-bit)
texels                 h rows × w texel VALUES as sampled (odd-row swap undone,
                       mask/mirror applied, non-own period texels = 0):
                       siz 0/1 -> 1 byte, siz 2 -> u16 BE, siz 3 -> u32 BE RGBA
if tlut: u16 n (BE), n × u16 BE palette entries (CI4: the 16 of `pal`, CI8: 256)
```

* Python: `rdp.texture_key(decoded)`, `rdp.key_bytes(decoded)`.
* C: `tools/content/texkey.c` — `r2049_texture_key(const r2049_tex *, char out[17])`,
  self-contained SHA-256, no dependencies. `test_content.py` compiles it with
  `-Wall -Werror` and checks it reproduces the Python key on every texture of a
  real car plus synthetic RGBA16/RGBA32/CI4/CI8/IA8/I4/IA16 cases.
* Renderer usage: at draw time take the render tile (G_TEXTURE tile, or
  tile+LOD), build the texel values from the TMEM cache with the rules above
  (it must track, per TMEM word, which load wrote it — needed for the
  "non-own texels = 0" rule), hash, look up `packs/<key>.png`, else upload the
  decoded image. The same image used with a different address mode is a
  different key by design (the sampler is part of the identity).

## 4. Output formats (app-compatible; no Swift change needed)

Unchanged schema: `<name>_mesh.json` triangles `{p, c, uv, tex}`;
`<name>_textures/<name>_textures.json` = `{KEY: {file, w, h, cms, cmt, …}}`;
`<name>_tex_<KEY>.rgba`; `SceneAssets.swift` groups by `tex`, divides UVs by
32·w/h, picks the sampler from `cms/cmt`, treats unknown keys (`SHADE`) as
untextured. What changed:

* `tex` = 16-hex per-tile key (was the texture program's RDRAM address);
  untextured = `SHADE` everywhere (cars used `""`).
* manifest `cms/cmt` are the **effective** modes (0 wrap, 1 mirror, 2 clamp);
  raw G_SETTILE bits are `tile_cms/tile_cmt`. New fields: `tile`, `pal`,
  `tile_w/tile_h` (SETTILESIZE rectangle), `masks/maskt/shifts/shiftt`,
  `src` (RDRAM source of the TMEM load), `tmem` (tile's word offset in that
  load), `line`, `dxt`, `tlut`, `tlut_type`, `tlut_first`, `mips`,
  `foreign_texels/unknown_texels`, `key`, `rice`, `rice_note`.
* track1/track4 are written straight to the app resources (they were staged
  under `assets/tracks/track{1,4}/rgba` before; staged copies removed).
* Side effect outside my files: the legacy `Renderer.loadTrackMesh` path
  (`track1_textures/textures.json`, address keys, only used when
  `useScene == false`) no longer finds textures for track1's mesh. The active
  `SceneAssets` path is unaffected.

## 5. Validation

Run: `tools/content/test.sh` (stdlib suite `test_content.py`: 440 checks;
`glb_compare.py`; `test_frames.py`: 94 checks) and `tools/content_stunt/test.sh`
(100 checks incl. game-camera render diff + ROM provenance). Regenerate:
`python3 tools/content/export_all.py` (31 assets, ~70 s on 8 cores);
`validate_frames.py` and `tile_census.py` refresh the fixtures.

**Rice texture dumps (pixel compare).** Every exported tile is compared with
the Rice dumps (user archive + the private session dirs): content match →
`exact`; Rice filed the same RDRAM bytes under larger power-of-two dims and our
image is its top-left → `crop`; Rice's CRC (reproduced) says it dumped these
bytes but the image differs → `mismatch`; never dumped → `none`. Rows narrower
than 4 bytes make Rice's CRC content-free (every 4×4 CI4 mip = `0x00000006`):
such tiles can only be `exact`/`none`. Base tiles: 2 188 exported, 0 mismatch;
all 26 wheel tiles (hubcap + tread × 13 cars) `exact`. Mip tiles: 0 mismatch,
mostly `none` (Rice rarely dumps LOD tiles). Discrimination: row-swapped copies
of every CRC-backed exact texture are caught as `mismatch` (test).

| asset | tris | tiles | exact | crop | indices | none | mismatch |
|---|---|---|---|---|---|---|---|
| track1 | 19309 | 278 | 276 | 2 | 0 | 0 | 0 |
| track2 | 18597 | 248 | 237 | 4 | 0 | 7 | 0 |
| track3 | 17740 | 214 | 186 | 9 | 10 | 9 | 0 |
| track4 | 20369 | 261 | 239 | 10 | 0 | 12 | 0 |
| track5 | 20236 | 213 | 198 | 7 | 2 | 6 | 0 |
| track6 | 36391 | 244 | 221 | 8 | 0 | 15 | 0 |
| battle1–8 | 885/576/1168/1012/994/976/1049/1022 | 282 | 275 | 7 | 0 | 0 | 0 |
| stunt1–4 | 3172/3446/3412/4035 | 116 | 109 | 6 | 0 | 1 | 0 |
| obstacle1 | 11769 | 52 | 52 | 0 | 0 | 0 | 0 |
| car_00–12 | 332–450 each | 8–27 each (+1 tread) | all | 0 | 0 | 0 | 0 |

**Per-object render vs emulator** (`framerender.py`, `validate_frames.py`,
`test_frames.py`). Each dumped frame with a same-moment emulator screenshot (13
car grids, 12 track/battle frames, 5 stunt/obstacle frames) is re-rendered
from its own frame DL (game projection + modelview, TMEM textures, mip level per
triangle, bilinear with the tile's modes, texture × shade, z-buffer); every
object instance (one OBHD call — e.g. each wheel) is cropped to the pixels it
wins; the tread score uses only pixels drawn by tile-2 triangles. The same frame
is rendered with the legacy model as negative control. Montages:
`assets/{cars,tracks}/<name>/validation/frame_vs_emulator_062.png`; numbers:
`tools/content/fixtures/frame_validation.json`.

| frame | frame MAE | wheels | tread px | tread MAE (TMEM) | tread MAE (legacy) |
|---|---|---|---|---|---|
| car_00 … car_12 | 17.5–18.5 | 3–7 | 435–3261 | 5.6–10.3 | 20.7–42.5 |
| track5 | 19.4 | 4 | 1648 | 4.1 | 42.3 |
| battle3 / 7 / 8 | 9.4 / 4.0 / 4.9 | 4 | ~2250 | 5.5 / 7.7 / 4.1 | 42.8 / 45.3 / 43.9 |
| stunt1–4 | 6.2–12.9 | 4 | ~2250 | 3.8–7.1 | 43.3–45.8 |

(Track2/3/6, battle1/2/4/5/6, obstacle1 frames have no tread in view.) Criteria:
every wheel with ≥ 100 tread pixels TMEM ≤ 15 and ≤ legacy; weighted TMEM ≤ 12
and legacy ≥ 2×; the legacy render must fail. Whole-object crops of flags,
smoke and coins have high MAE in both models (animation phase between
screenshot and dump, translucency not modelled) — they are not texture-decode
signals and are not gated.

![car_10 grid: ours | emulator | legacy; zoomed AI-car wheels](062-car10-grid.png)

**UV / tile fit** (`t_uv_fit`): 170 430 textured triangles. Wrap/mirror axes
repeat with the period (220 216 axis spans exceed one period: legal tiling);
clamp axes: 2 755 spans run past the tile edge and 39 triangles lie entirely
outside a clamped tile (one edge texel, as the RDP draws it — game data).
Triangles reaching period texels the tile's own load did not write: 180, all
on 15 textures where that region is one TMEM word (8 texels) — the last word
of a 64×24-in-64×32 CI8 tile the LOADBLOCK stops one word short of — or one
row (stunt4 `A308A46AA96A3CE4`, 64 texels). Gated: ≤ one TMEM row.

**Re-extraction**: every asset re-extracted from the archived dumps equals the
export (triangles, texture pixels, keys recomputed), Rice verdicts current.

## 6. Report: venues and objects affected

### 6.1 Multi-tile / multi-texture use (census, `tile_census.py`, fixture `tile_census.json`)

* Frame replays of 32 dumps (all venues + 13 car grids): triangles sampled
  through a tile ≠ 0 occur only in `WHEELWHEEL1_LOD` LOD0 (player and AI cars),
  and the only TMEM load sampled through more than one (tile, palette) is the
  wheel program.
* Catalog walk: every object stream of every resident OBHD catalog (≈ 120–280
  streams per dump, all LODs: venue pieces, shared props GOLDCOIN/CONE1/flags/
  windmills/start gantries, car parts) — 0 triangles on a tile ≠ 0, 0
  multi-texture loads.
* Objects that inherit their texture from the caller (cannot be judged in
  isolation, judged by the frame replay instead — all tile 0): `CAR<n>FRAME1`
  (paint TLUT), `CAR<n>HOOD`, `CAR<n>SHEEN` (texgen), `WHEELWHEEL1_LOD`,
  `FIREFIRE`, `SPARKG1`, `FLAG2O1–10` (2 dumps), `WFX_RIPSMOKE`, `WPR_MINECAP`.

So **besides the wheels no venue, prop or car uses multi-tile texturing.**

### 6.2 Other changes the hardware model made to existing exports

| change | where | effect |
|---|---|---|
| untextured triangles kept as `SHADE` (combiner reads no texel / G_TEXTURE off) instead of dropped | track1 9, track2 35, track3 6, track4 162, track5 36, track6 45, battle4 1, battle5 1 tris (stunts/obstacle already did this; cars: 6 body tris car_03, 4 car_07 now `SHADE` instead of `""`) | previously missing geometry is drawn in vertex colour |
| wrap period 2^mask > tile decoded as sampled | track1 4, track2 6, track3 13, track4 13, track5 11, track6 11, battle3/4/6 1, battle5/7 4, stunt1 6, stunt2 1, stunt3 3, stunt4 2, obstacle1 1 textures (mostly 64×24 CI8 tiles with maskt 5 → 64×32; T4/T6 `89BB25AF345E5B19` 12×128 → 16×128) | repeat now has the RDP's period (tiling previously restarted at 24 rows); stunts already decoded 2^mask |
| identical images share one key | e.g. track2 262 → 248, battle5 75 → 61, battle8 32 → 28 programs → tiles | no visual change; packs override once |
| effective clamp when mask = 0 | 0 textures | rule in place, no current export affected |
| UV scale/shift/uls | 0 triangles | rule in place |

### 6.3 Resolved follow-ups (2026-11-08, second pass) — see sec. 7–11

The first-pass open items (blend state, SHEEN, archived captures, animated
textures, props/sky, mip tests) are done in sec. 7–11. Still open: sec. 12.

## 7. Materials: blend / translucency per draw (`material.py`, `observe.py`)

**Finding.** Venue and prop streams almost never set their own render mode:
the game's draw driver sets othermode / combiner in the frame DL before the
object call. In the race frames, `C8104A50` (fog + `IN·A + MEM·(1−A)`,
FORCE_BL, ZMODE_XLU, z compare without update) is given to coins
(`GOLDCOING_COIN`, `SILVERCOINS_COI`, `COIN_GLOWG1`), smoke (`SMOKEG*`),
flames (`ROKTFLAMEG*`), flags, weapon icons and some venue pieces
(`TRACK1L53580`, `TRACK1L54132`, `DM3L51`…); `C8104A70` (same with z update)
to car bodies and wheels; `C8104A51` + blend alpha 0xBE (alpha compare) to
`CONE1G1`; the coin body streams (`GOLDCOING_COIN`, `SILVERCOINS_COI`) set
their own `C8113278` (ALPHA_CVG_SEL texture edge = cut-out 0.5) after the
call, so a coin is a cut-out disc inside an alpha-blended glow (`COIN_GLOWG1`); `00504E50` (decal, no z update) to `CAR<n>SHEEN`. A stream walked
from the venue default state is therefore opaque even where the game blends.

**Model.** `dlwalk` snapshots `rdp.RDPState.render_state()` (othermode H/L,
combiner, geometry mode, prim/env/fog/blend colours, G_TEXTURE scale) on
every triangle; `material.decode` turns it into a record: blend
(`opaque | alpha | add | alpha_zero`, src/dst factors, alpha source
IN_ALPHA/SHADE_ALPHA), `translucent`, alpha compare + cutoff (threshold =
blend-colour alpha; ALPHA_CVG_SEL without FORCE_BL = 0.5 cut-out), depth
(test/write/zmode/source), cull, fog, lighting, texgen, filter, cycle type,
combiner formulas `(A−B)·C+D` per cycle, blender formulas, colours and the raw
words. Classification as docs/065 sec. 4.3 (only FORCE_BL with a MEM operand
blends with the framebuffer).

**Inherited state = observed state.** For each object the inherited render
state is taken from a frame-DL call of that object: in the export dump, else
in another archived dump of the same venue (`observe.venue_dumps`: dumps whose
track byte 0x8014978C and placement header match; render fields injected into
the export walk, accepted only if the textures are unchanged), else the venue
default (`observed: false` in the material). Observations are cached in
`tools/content/fixtures/observations/<venue>.json` (up to 24 dumps per venue;
the dump index rescans when the archived set changes).

**Driven captures (2026-11-08).** To observe more objects, `capture.py drive
<idx> <name> [--battle]` enters a race on the private emulator copy, holds A
(gas, docs/023) with a slow left/right sweep and dumps RDRAM + a screenshot at
6/14/24/36/50/66 s into `dumps/content/drive/` (tracks 1–6, battles 1–8;
`<name>.json` records frames and input). These dumps feed only observations
(render states, prop mapping); the exported geometry still comes from the
export dump.

**Output.** `meshes/<name>_mesh.json` gets `materials` (list) and every
triangle `m` (index); same for props/sky meshes, cars and `car_NN_sheen.json`.
GLBs get one primitive per (texture, material): `alphaMode` BLEND for
translucent, MASK + `alphaCutoff` for cut-outs, else OPAQUE, and the full
record in `material.extras.rush2049`. The app ignores the extra keys
(no Swift change); a renderer that wants blending reads `materials`.

**Coverage** (`report.json → materials`, per venue: tris whose object was
never drawn in any archived frame keep the venue default): | venue | tris | material records | alpha-blended tris | cut-out tris | tris with observed state | unobserved (venue default) | dumps observed |
|---|---|---|---|---|---|---|---|
| track1 | 19309 | 502 | 1550 | 17759 | 17662 | 1647 | 24 |
| track4 | 20369 | 525 | 1189 | 19180 | 15641 | 4728 | 7 |
| track2 | 18597 | 427 | 358 | 18239 | 8537 | 10060 | 8 |
| track3 | 17740 | 398 | 277 | 17463 | 11366 | 6374 | 8 |
| track5 | 20236 | 350 | 443 | 19793 | 16627 | 3609 | 8 |
| track6 | 36391 | 413 | 1572 | 34819 | 12810 | 23581 | 8 |
| battle1 | 885 | 20 | 0 | 885 | 885 | 0 | 8 |
| battle2 | 576 | 24 | 10 | 566 | 576 | 0 | 8 |
| battle3 | 1168 | 31 | 18 | 1150 | 1168 | 0 | 8 |
| battle4 | 1012 | 26 | 104 | 908 | 1012 | 0 | 8 |
| battle5 | 994 | 62 | 0 | 994 | 994 | 0 | 8 |
| battle6 | 976 | 51 | 4 | 972 | 976 | 0 | 8 |
| battle7 | 1049 | 58 | 0 | 1049 | 1049 | 0 | 7 |
| battle8 | 1022 | 28 | 28 | 994 | 1022 | 0 | 7 |
| stunt1 | 3172 | 27 | 0 | 3172 | 3172 | 0 | 8 |
| stunt2 | 3446 | 26 | 0 | 3446 | 3446 | 0 | 5 |
| stunt3 | 3412 | 27 | 126 | 3286 | 3412 | 0 | 5 |
| stunt4 | 4035 | 40 | 0 | 4035 | 4035 | 0 | 6 |
| obstacle1 | 11769 | 76 | 16 | 11753 | 1459 | 10310 | 6 |

(Tables: `tools/content/doc062_tables.py materials`.)

**Validation.** `t_reextract` re-extracts every asset with the same
observations and requires every triangle's material record to equal the
exported one. `t_material_units` decodes gbi.h render modes (AA_ZB_OPA_SURF2
+ FOG_SHADE_A, AA_ZB_XLU_SURF, additive, alpha compare, SHEEN decal/texgen
and its combiner `(PRIM−ENV)·T0+ENV`, which is the docs/065 census formula);
`t_extras` requires, in every venue's props, every `COIN_GLOWG1` triangle
alpha-blended and every coin body triangle cut-out or blended, all from
observed states (a material pipeline that drops the inherited state makes the
glow opaque and fails); `glb_vs_mesh` checks alphaMode/cutoff/extras of every GLB
primitive against the mesh materials. Across the 28 Track 1 dumps, every
object first defaulted (opaque) and later observed kept its classification
(1 550 alpha tris either way) — the default is not contradicted by any
observation, but it remains unobserved data for those objects.

## 8. Animated textures: `<name>_aliases.json` (`texanim_alias.py`)

The game rewrites texture DLs every frame (`tex_anim_update` 0x800BD2C8,
tables 0x8011A840[track] / 0x8011A31C[track], docs/045 sec. 5,
`gamecore/objects/texanim.c`). `texanim_alias.build` reads both tables from
the dump, ports `tex_dl_scroll` / `tex_dl_set_image` onto a patched copy of
RDRAM, enumerates every state (all reachable scroll offsets `cur >> 2`, all
flipbook frames), re-walks every venue/prop stream that calls the animated DL
from the exact state the export used, and records the key each triangle gets.

* **UV scroll (types 9/10: BRI_WATER2 bay water, AROWGRN, VAPORS, MAGMA,
  flames): the key never changes** over all offsets (the enumerated offsets
  include `offset_at_export`; `keys[i]` is the key at `offsets[i]`) (the scroll moves the
  tile origin ULS/ULT, not the TMEM image; mask-wrapped axes). The group
  records step, ticks (2), rate, period, `offset_at_export` and the speed;
  exported UVs are tile-relative at that offset, so
  `uv(offset) = uv_export + (offset_at_export − offset)·8` on the scrolled
  axis. The renderer keeps one key and animates the UV origin.
* **Flipbooks** (AL_BARRIER lights, LIGHT*_GRN/RED signals, fire): one key per
  frame. `aliases` maps every frame key to the group's canonical key (frame 0);
  a pack overrides `<canonical>.png` for all frames. All state images are in
  `assets/tracks/<name>/anim/`.
* TLUT animations (types 0–8) and TXHD pointer-swap flipbooks are listed in
  `report.unused` (no captured venue uses palette types; the swap flipbooks are
  the shared fire FX, not drawn by exported streams).

**Renderer table.** `export_all.py` merges every venue file into
`Rush2049-Mac/Resources/textures/aliases.json` (`{"FRAMEKEY": "CANONICAL"}`,
the format `RHLETextureCache` reads, docs/065 sec. 13.6), and every animation
state image is also written as `textures/<KEY>.png`. The cache resolves
`<KEY>.png` before the alias, so with the shipped folder every frame renders
exactly; a pack that wants one asset per animated group replaces
`<CANONICAL>.png` and deletes the frame PNGs, and the alias then routes every
frame to it. `t_global_aliases` checks the file equals the merge, has no
conflicts, and that every aliased key and target has a PNG.

| venue | groups (uv scroll / flipbook) | frame keys -> canonical | state PNGs | unused entries |
|---|---|---|---|---|
| track1 | 7 (2 / 5): AL_BARRIER1, AL_BARRIER1BN, AL_BARRIER1CN, AL_BARRIER1DN, AL_BARRIER1N, BRI_WATER2, ROKTFLAME | 5 | 8 | 6 |
| track4 | 3 (1 / 2): AL_BARRIER1N, ROKTFLAME, WARN90ON | 4 | 7 | 6 |
| track2 | 24 (3 / 21): AL_BARRIER1, AROWGRN, BRI_WATER2, LIGHT10_GRN_OFF, LIGHT10_RED_OFF, LIGHT1_GRN_MED, LIGHT1_RED_MED, LIGHT2_GRN_ON, LIGHT2_RED_ON, LIGHT3_GRN_MED, LIGHT3_RED_MED, LIGHT4_GRN_OFF, LIGHT4_RED_OFF, LIGHT5_GRN_OFF, LIGHT5_RED_OFF, LIGHT6_GRN_OFF, LIGHT6_RED_OFF, LIGHT7_GRN_OFF, LIGHT7_RED_OFF, LIGHT8_GRN_OFF, LIGHT8_RED_OFF, LIGHT9_GRN_OFF, LIGHT9_RED_OFF, ROKTFLAME | 6 | 12 | 6 |
| track3 | 6 (4 / 2): AL_BARRIER1, AROWGRN, LIGHT1_RED_MED, MAGMA, ROKTFLAME, VAPORS | 4 | 10 | 6 |
| track5 | 4 (3 / 1): AL_BARRIER1, AROWGRN, BRI_WATER2, ROKTFLAME | 2 | 6 | 6 |
| track6 | 11 (0 / 11): AL_BARRIER1, LIGHT10_PURP_OF, LIGHT1_PURP_MED, LIGHT2_PURP_ON, LIGHT3_PURP_MED, LIGHT4_PURP_OFF, LIGHT5_PURP_OFF, LIGHT6_PURP_OFF, LIGHT7_PURP_OFF, LIGHT8_PURP_OFF, LIGHT9_PURP_OFF | 4 | 6 | 7 |
| battle1 | 1 (0 / 1): AL_BARRIER1 | 2 | 3 | 6 |
| battle2 | 0 (0 / 0):  | 0 | 0 | 6 |
| battle3 | 2 (1 / 1): FIREWALL01, VAPORS | 9 | 11 | 6 |
| battle4 | 3 (1 / 2): AL_BARRIER1, FIRETORCH01, VAPORS | 11 | 14 | 6 |
| battle5 | 22 (1 / 21): AL_BARRIER1, AROWGRN, LIGHT10_GRN_OFF, LIGHT10_RED_OFF, LIGHT1_GRN_MED, LIGHT1_RED_MED, LIGHT2_GRN_ON, LIGHT2_RED_ON, LIGHT3_GRN_MED, LIGHT3_RED_MED, LIGHT4_GRN_OFF, LIGHT4_RED_OFF, LIGHT5_GRN_OFF, LIGHT5_RED_OFF, LIGHT6_GRN_OFF, LIGHT6_RED_OFF, LIGHT7_GRN_OFF, LIGHT7_RED_OFF, LIGHT8_GRN_OFF, LIGHT8_RED_OFF, LIGHT9_GRN_OFF, LIGHT9_RED_OFF | 6 | 10 | 6 |
| battle6 | 5 (1 / 4): AROWGRN, LIGHT1_PURP_MED, LIGHT2_PURP_ON, LIGHT3_PURP_MED, LIGHT4_PURP_OFF | 2 | 4 | 13 |
| battle7 | 0 (0 / 0):  | 0 | 0 | 6 |
| battle8 | 11 (0 / 11): AL_BARRIER1, FIRETORCH01, LIGHT1_GRN_MED, LIGHT2_GRN_ON, LIGHT3_GRN_MED, LIGHT4_GRN_OFF, LIGHT5_GRN_OFF, LIGHT6_GRN_OFF, STEAM01, STEAM05, STEAM08 | 22 | 26 | 6 |
| stunt1 | 2 (2 / 0): AROWGRN, ROKTFLAME | 0 | 2 | 5 |
| stunt2 | 2 (2 / 0): AROWGRN, ROKTFLAME | 0 | 2 | 5 |
| stunt3 | 6 (3 / 3): BRI_WATER2, BRI_WATER3, ROKTFLAME, STEAM01, STEAM05, STEAM08 | 9 | 13 | 5 |
| stunt4 | 1 (1 / 0): ROKTFLAME | 0 | 1 | 5 |
| obstacle1 | 5 (2 / 3): AL_BARRIER1, AROWGRN, FIREWALL01, FIREWALL07, MAGMA | 11 | 15 | 7 |

`Resources/textures/aliases.json`: 43 entries (merge of the venue files).

(Tables: `tools/content/doc062_tables.py aliases`.)

**Validation.** `t_extras`: every alias target is a canonical key, every state
has an image, UV-scroll groups have one key, every group's export key is in
the exported manifests. `t_aliases_vs_other_session`: the aliases are rebuilt
from a SECOND session (Track 2 `track2rice_race.bin`, Track 1
`car_03_race.bin`) and every flipbook key that session actually had must be one
of the states enumerated from the export dump — including groups caught at a
different frame (the docs/065 sec. 9 observation that program 0x8028C578
points at different images in two sessions).

## 9. Shared props and sky per venue

**Props.** Placement records whose name is not in the venue catalog
(`unplaced_instances`, docs/050) are drawn from shared catalogs under other
names. The mapping is observed, not guessed: an object of the frame DL whose
drawn transform `MV · C⁻¹` (C = the frame camera solved from venue objects
with one placement, eye-scale k removed) puts it within 0.5 ft of a record is
drawn there. Results: GOLDCOIN → GOLDCOING_COIN + COIN_GLOWG1, SILVERCOIN →
SILVERCOINS_COI + COIN_GLOWG1, CONE1_FW → CONE1G1, FLAG2_*_OFF* → FLAG2O1..10
(animation frames: per record the frame drawn in the export dump, else the
most frequent), METER → METERG2, NOPARK/STOPHIT/SLOWHIT/THINKHIT/MPH45HIT/
GETOFF → <name>G1, GASPUMP → GASPUMPG1, WEPICON_x → WEPICON_xL1_. The camera C is
solved scale-invariantly: far objects are drawn with the whole MV scaled toward
the eye by a per-object k ≤ 1 (docs/053; on Stunt 2 every object near the
start has k between 0.57 and 1), so candidates are compared after dividing out
their scale and the agreeing candidate with the largest scale (k = 1) is used —
before this fix Stunt 2 had no camera consensus, so no prop resolved and the
sky check failed. An object drawn only in another dump of the venue (Track 3
FLAG2O2/O4) is walked in that dump from that call's full state when its stream
bytes are identical (TMEM included), instead of from the venue default with an
empty TMEM (which gave 38 stale triangles). Records
never seen drawn stay unresolved and listed (trigger volumes COLLISION /
CURVEHIT / RAT, and props out of view in every archived frame: CONE1,
GUARDRAIL, WINDMILL, SHATPANE, WEPICON_POWUP). Each resolved record gets its
objects at the record placement (`w = m·(v/16) + pos`, like venue objects),
walked from the object's own frame-call state (TMEM included: FLAG2O* take
their texture from the caller). Output: `meshes/<name>_props_mesh.json` +
`<name>_props_textures.json` (loadable as a venue named `<name>_props`), GLB
in `assets/tracks/<name>/props/`. Pose = placement record; coins spin, flags
and windmills animate at runtime (docs/045).

| venue | resolved records -> tris | unresolved records (never drawn in an archived frame) |
|---|---|---|
| track1 | CONE1_FW 7, GASPUMP 4, GOLDCOIN 8, SILVERCOIN 8 -> 1146 | CONE1_BW 8, SHATPANE 2, TROLLEY2 1 |
| track4 | CONE1 54, GOLDCOIN 8, SILVERCOIN 8, STOPHIT 6 -> 2932 | - |
| track2 | CONE1 9, CONE1_FW 8, CURVEHIT 2, FLAG2_GRN_OFF1 3, FLAG2_GRN_OFF2 2, FLAG2_RED_OFF1 4, FLAG2_RED_OFF2 3, GETOFF 5, GOLDCOIN 8, METER 32, MPH45HIT 2, NOPARK 4, RAT 6, SILVERCOIN 8, SLOWHIT 1, STOPHIT 2, THINKHIT 4 -> 2246 | COLLISION 88, GUARDRAIL 2, GUARDRAIL_FW 4, RATCONE 1, SHATPANE 4, WINDMILL 1, WINDMILL2 1 |
| track3 | CONE1 3, FLAG2_BLU 1, FLAG2_RED_OFF2 1, GOLDCOIN 8, SILVERCOIN 8 -> 1022 | - |
| track5 | GOLDCOIN 8, MPH45HIT 2, SILVERCOIN 8 -> 848 | - |
| track6 | GOLDCOIN 8, SILVERCOIN 8 -> 832 | CONE1 14 |
| battle1 | WEPICON_CANN 1, WEPICON_GATT 1, WEPICON_GREN 1, WEPICON_MINE 1, WEPICON_MISS 1, WEPICON_POWUP 8, WEPICON_RAM 1, WEPICON_ROCK 1, WEPICON_SONC 1 -> 1866 | - |
| battle2 | - -> 0 | WEPICON_CANN 1, WEPICON_GATT 1, WEPICON_GREN 1, WEPICON_MINE 1, WEPICON_MISS 1, WEPICON_POWUP 6, WEPICON_RAM 1, WEPICON_ROCK 1, WEPICON_SONC 1 |
| battle3 | WEPICON_CANN 1, WEPICON_GATT 1, WEPICON_GREN 1, WEPICON_MINE 1, WEPICON_MISS 1, WEPICON_POWUP 7, WEPICON_RAM 1, WEPICON_ROCK 1, WEPICON_SONC 1 -> 1702 | - |
| battle4 | WEPICON_GATT 1, WEPICON_GREN 1, WEPICON_MINE 1, WEPICON_POWUP 6, WEPICON_RAM 1, WEPICON_ROCK 1, WEPICON_SONC 1 -> 1390 | WEPICON_CANN 1, WEPICON_MISS 1 |
| battle5 | WEPICON_CANN 1, WEPICON_GATT 1, WEPICON_GREN 1, WEPICON_MINE 1, WEPICON_MISS 1, WEPICON_POWUP 9, WEPICON_RAM 1, WEPICON_ROCK 1, WEPICON_SONC 1 -> 2030 | - |
| battle6 | WEPICON_CANN 1, WEPICON_GATT 1, WEPICON_GREN 1, WEPICON_MINE 1, WEPICON_MISS 1, WEPICON_POWUP 6, WEPICON_RAM 1, WEPICON_ROCK 1, WEPICON_SONC 1 -> 1538 | - |
| battle7 | WEPICON_CANN 1, WEPICON_GATT 1, WEPICON_GREN 1, WEPICON_POWUP 6, WEPICON_ROCK 1, WEPICON_SONC 1 -> 1386 | WEPICON_MINE 1, WEPICON_MISS 1, WEPICON_RAM 1 |
| battle8 | WEPICON_CANN 1, WEPICON_GATT 1, WEPICON_GREN 1, WEPICON_MINE 1, WEPICON_MISS 1, WEPICON_POWUP 7, WEPICON_RAM 1, WEPICON_ROCK 1, WEPICON_SONC 1 -> 1702 | - |
| stunt1 | GOLDCOIN 8, SILVERCOIN 8 -> 832 | - |
| stunt2 | GOLDCOIN 8, SILVERCOIN 8 -> 832 | - |
| stunt3 | GOLDCOIN 8, SILVERCOIN 8 -> 832 | CACTUS 8 |
| stunt4 | GOLDCOIN 8, SILVERCOIN 8 -> 832 | - |
| obstacle1 | - -> 0 | - |

(Tables: `tools/content/doc062_tables.py props`.)

**Sky.** `SKYSKY` is called first in the frame DL and `MV = (local/16 + (camera.x, 0, camera.z)) · C` — verified per venue
(`report.extras.sky`: linear part = I/16 to 0, world-y offset 0): the sky is
anchored to the camera horizontally at its authored world height. Exported
in local feet as `meshes/<name>_sky_mesh.json` for every venue whose frame DL
draws a sky object. The depth state is the stream's own: most skies set
`0F0A4000` (no z test/write), Stunt 1's SKYSKY sets `C8112230` (z test and
write) — the export carries what the ROM sets. A sky object that is in the
catalog but not called by the frame DL (Battle 8 `SKYSKY`, Stunt 4
`STUNTSKYSKY`: not drawn in any archived frame) is reported and NOT exported:
exporting it would add a sky the game does not show. Battles 2–7 and the
obstacle course have no sky object.

| venue | sky object | drawn | tris | camera consensus | depth (test, write) |
|---|---|---|---|---|---|
| track1 | SKYSKY | yes | 50 | 24 | False/False |
| track4 | SKYSKY | yes | 122 | 11 | False/False |
| track2 | SKYSKY | yes | 50 | 23 | False/False |
| track3 | SKYSKY | yes | 52 | 23 | False/False |
| track5 | SKYSKY | yes | 52 | 24 | False/False |
| track6 | SKYSKY | yes | 120 | 8 | False/False |
| battle1 | SKYSKY | yes | 50 | 6 | False/False |
| battle2 | (none in catalog) | - | - | - | - |
| battle3 | (none in catalog) | - | - | - | - |
| battle4 | (none in catalog) | - | - | - | - |
| battle5 | (none in catalog) | - | - | - | - |
| battle6 | (none in catalog) | - | - | - | - |
| battle7 | (none in catalog) | - | - | - | - |
| battle8 | SKYSKY | no (not exported) | - | - | - |
| stunt1 | SKYSKY | yes | 50 | 29 | True/True |
| stunt2 | SKYSKY | yes | 50 | 33 | False/False |
| stunt3 | SKYSKY | yes | 50 | 33 | False/False |
| stunt4 | STUNTSKYSKY | no (not exported) | - | - | - |
| obstacle1 | (none in catalog) | - | - | - | - |

(Tables: `tools/content/doc062_tables.py sky`.)

## 10. SHEEN environment-map parts (`car_NN_sheen.json`)

`CAR<n>SHEEN` is now walked from the state of its own frame call (the frame
DL loads the environment texture and sets texgen right before it). Before,
it was walked from the body's state and got the body's last texture — wrong:
the SHEEN samples a 128×64 I4 environment map (e.g. `5D8C63B60938E42E` on
car 3). Exported per car (`meshes/car_NN_sheen.json`, also
`assets/cars/car_NN/`): triangles with positions, **normals** `n` (s8 from
the vertex colour bytes, as the RSP reads them under G_LIGHTING), raw ST
(ignored under texgen), texture key (in the car manifest + `textures/`), the
material (texgen sphere, lighting, decal zmode without z update, alpha blend,
combiner `(PRIM−ENV)·T0+ENV` / alpha `T0·PRIM`, prim/env colours, G_TEXTURE
scale), the LookAt X/Y directions of that call (`G_MOVEMEM G_MV_LIGHT`
offsets 0/24, now captured in frame mode) and the MV relative to the body
(identity in every car). The UV generation itself is the RSP texgen (docs/065
sec. 4.1 calibration); this export gives the renderer its inputs.

## 11. Mip levels: tests and emulator / Rice evidence (`mipcheck.py`)

* Re-extraction (`t_reextract`, every asset): the mip chains of every draw
  equal the manifest `mips`; every mip tile is the previous level halved, the
  same size (level 0 repeated as tile 1), shift-scaled (a level skipped: tile
  dims = base dims >> the tile's own shift, e.g. Battle 5 32×48 → tile 2 8×12
  with shift 2) or a degenerate tail of ≤ 4 texels (Battle 5 8×1 → 2×1), all as
  authored in the ROM; anything else fails; halved levels are close to a 2×2
  box filter of the previous level (per-asset median 2.6–6.9 levels) and far from the box filter
  of another texture of the same size (control median 38–67, ≥ 2× in every asset); no mip tile
  contradicts a Rice dump and Rice dumped ≥ 1 mip tile pixel-identically per
  asset (≥ 2 per asset, 1 473 in all over the 32 assets; 0 tiles outside the dims rules).

| asset | chains | mip tiles | halved | same size | shift-scaled | degenerate | median MAE vs box | control | Rice exact/crop mip tiles |
|---|---|---|---|---|---|---|---|---|---|
| track1 | 221 | 1056 | 1005 | 50 | 1 | 0 | 4.34 | 57.16 | 221 |
| track4 | 192 | 889 | 837 | 49 | 0 | 3 | 4.31 | 56.70 | 175 |
| track2 | 193 | 954 | 888 | 66 | 0 | 0 | 4.32 | 58.34 | 190 |
| track3 | 190 | 961 | 886 | 75 | 0 | 0 | 4.58 | 66.55 | 173 |
| track5 | 178 | 893 | 826 | 67 | 0 | 0 | 4.38 | 57.67 | 172 |
| track6 | 179 | 848 | 781 | 64 | 3 | 0 | 4.24 | 58.98 | 163 |
| battle1 | 18 | 94 | 86 | 8 | 0 | 0 | 3.66 | 55.56 | 18 |
| battle2 | 19 | 94 | 89 | 5 | 0 | 0 | 3.89 | 41.62 | 19 |
| battle3 | 22 | 120 | 103 | 17 | 0 | 0 | 3.71 | 52.35 | 22 |
| battle4 | 23 | 121 | 98 | 23 | 0 | 0 | 3.68 | 57.73 | 23 |
| battle5 | 42 | 211 | 188 | 21 | 1 | 1 | 3.81 | 56.55 | 42 |
| battle6 | 36 | 181 | 163 | 17 | 1 | 0 | 3.52 | 60.76 | 36 |
| battle7 | 38 | 187 | 160 | 24 | 3 | 0 | 4.64 | 52.98 | 38 |
| battle8 | 21 | 105 | 93 | 12 | 0 | 0 | 3.50 | 62.10 | 21 |
| stunt1 | 24 | 121 | 101 | 20 | 0 | 0 | 5.65 | 62.88 | 24 |
| stunt2 | 23 | 123 | 104 | 19 | 0 | 0 | 5.16 | 60.52 | 23 |
| stunt3 | 13 | 68 | 58 | 10 | 0 | 0 | 2.64 | 50.12 | 13 |
| stunt4 | 31 | 154 | 130 | 23 | 1 | 0 | 2.64 | 38.52 | 30 |
| obstacle1 | 44 | 231 | 197 | 34 | 0 | 0 | 3.91 | 52.48 | 44 |
| car_00 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |
| car_01 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |
| car_02 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |
| car_03 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |
| car_04 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |
| car_05 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |
| car_06 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |
| car_07 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |
| car_08 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |
| car_09 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |
| car_10 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |
| car_11 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |
| car_12 | 2 | 3 | 3 | 0 | 0 | 0 | 6.90 | 0.00 | 2 |

(Table: `tools/content/doc062_tables.py mips`, from `fixtures/mip_summary_last.json` written by `t_reextract`.)
* Mutation check (`t_mip_mutant`): `RDPState.execute` patched so G_TEXTURE
  level is forced to 0 — the re-extraction of car_03 and battle3 then fails the
  gate (no chains) and no longer equals the manifests; unmutated passes.
* Emulator (`test_frames.py`, `framerender.mip_eval`): every frame is rendered
  with the mip chain (level per triangle) and with the base tile only; over the
  pixels sampled at LOD ≥ 1 the mip render must be at least as close to the
  screenshot: 1 380 456 px at LOD ≥ 1 over 30 frames, MAE 26.39 with mips vs 26.78 base tile only. Weak signal: the Rice plugin makes its own host
  mipmaps from the base texture; the Rice LOD-tile dumps above are the strong
  evidence.

## 12. Not done / open

* Objects never drawn in any archived frame keep the venue default render
  state (`observed: false`; counts in sec. 7) — more captures (different
  positions on each track) would observe them.
* Unresolved prop records (sec. 9) need a frame with them in view: after the
  driven captures still Track 1 CONE1_BW / SHATPANE / TROLLEY2, Track 2
  COLLISION (trigger volumes) / GUARDRAIL / WINDMILL / SHATPANE, Track 6 CONE1,
  Stunt 3 CACTUS, and WEPICON_POWUP (+ some weapon icons) in every arena.
* Track 2 / 3 / 6 and the obstacle course still have 10 060 / 6 374 / 23 581 /
  10 310 triangles whose objects no archived frame draws (venue default state).
  More driven captures (other lines through the course) observe them;
  `capture.py drive` produces them.
* Props GLBs: the same-camera pixel comparison covers only the few props in the
  venue validation camera (coverage ≤ 1 %); the tri-by-tri GLB checks are the
  real evidence for them.
* TLUT colour animations (types 0–8) are not enumerated (no captured venue
  uses them); runtime palette dimming (the Rice 'indices' verdicts) is not
  aliased.
* SHEEN UVs are generated at render time (texgen); no GLB for SHEEN (the
  car GLB holds body + wheels only).
* `tools/content/f3dex2.py`, `textures.py`, `framedl.py` and
  `tools/content_stunt/lib/` remain only as legacy (negative-control test,
  matrix helper, stunt game-camera renderer); no exporter uses them.
* Captures the tests use are archived under `dumps/content/` (Rice sessions:
  `rice/{user,content,stunt}`, emulator screenshots `shots/{content,stunt}`);
  `tools/content/paths.py` resolves them (archive first, /tmp fallback).
* Resources moved (by the app lane) to the single folder
  `Rush2049-Mac/Resources`: the exporters now write `meshes/<name>_mesh.json`,
  `meshes/<name>_textures.json` (entry `png`) and `textures/<KEY>.png` there.
