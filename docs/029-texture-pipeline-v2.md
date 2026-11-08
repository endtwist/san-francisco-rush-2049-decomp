# 029 — Texture Pipeline v2: dims from dxt, palette from DL (root cause of the stripes)

## The user-visible problem
Exported track texture PNGs (`assets/png/track1_textures/`) showed horizontal
"venetian-blind" striping; the same artifacts appeared on close surfaces in the
Mac app.

## Root causes (three stacked bugs in the v1 decoder)

1. **Wrong palette selection.** v1 searched for the TLUT by address range
   *after* the texture data. The game declares the palette **in the texture's
   own DL** (trailing `FD 10 <palsrc>` + `E8` + `F0 <count>` word), and the
   TLUT frequently sits *before* the texture data in memory. v1 therefore
   paired many textures with foreign palettes.

2. **Wrong dims for LOADBLOCK (FD 50-family) textures.** v1 used the F2
   (SETTILE_SIZE) fields as the memory layout. For LOADBLOCK textures the
   F2 gives the *tile* size, which can differ from the *storage* layout.
   The true storage layout comes from the LOADBLOCK `dxt` field
   (bits 0-11 of the F3 word):
   ```
   line = (2047 + dxt) // dxt     # TMEM words per storage row
   bpl  = line * 8                # bytes per storage row
   w    = bpl / bytes_per_texel
   h    = total_bytes / bpl
   ```
   Validated exactly on canonically-proven textures:
   - dxt=0x100 → bpl=64 → CI4 128×16 over 1024 B (`Rush 2049#9089B84D...C0FEFF8B`)
   - dxt=0x200 → bpl=32 → CI4 64×64 over 2048 B (`Rush 2049#0DE9959F...`)

3. **bpp cannot be taken from the TLUT size.** CI4 textures can load a
   256-entry TLUT (they use the first 16 entries). v2 decides bpp with a
   nibble-histogram test on the data: ≤16 distinct nibbles → CI4.

## Ground-truth method: canonical equality-pattern search
To prove (address, dims, bpp) without trusting any parser, we search the
same-session RDRAM for the byte window whose *equality pattern* (texel[i] ==
texel[i+1] as a bit string) matches a Rice PNG dump's pattern — invariant to
palette permutation. Full canonical-form comparison confirms the match.
This located 74 archive textures + fresh-session sets and proved:
- Rice PNGs are **plain row-major, high nibble first** (no TMEM un-swizzle
  in the dump path).
- The same content can be dumped at different dims across sessions
  (16×128 vs 128×16 for CRC C0FEFF8B) — the dxt layout is the true one.

## Session stability warning
The TXLD region is **re-paged mid-race and across sessions** — DL→src
mappings and texture data move around. Extraction must always use one
consistent RAM dump (we use `rdram_race2_true.bin`). A fresh-session
harness captured `fr_600..1800.bin` + 1,624 same-session Rice PNGs for
cross-validation.

## What the game actually renders (stripes are real)
The emulator (Glide64mk2) screenshot of the start line shows the same
grey/white/yellow striped blocks as the fixed app: the start-line road
surface is a fine stripe/checker pattern seen at N64 texel resolution.
The "venetian" artifacts were from mis-paired palettes + transposed dims,
not from a TMEM de-swizzle. Rice's LOADBLOCK TMEM simulation
(UnswapCopy + odd-row DWordInterleave, `RDP_Texture.h`) was tested against
the canonical data and made it *less* coherent — the game's DLs as Rice
renders them use the plain storage layout; mesh UVs may wrap (v up to 2×
the storage height) with repeat addressing.

## v2 decoder
`/tmp/m64ctl/decode_textures_v2.py` + the deployed run (v2d):
- resolve each mesh DL key to its **loader DL** (same src, contains F3),
- dims from dxt (fallback: F2 when dxt = 0, i.e. cache-hit DLs),
- palette from the DL's own TLUT (16 or 256 entries; CI4 uses first 16),
- plain row-major decode **for dxt>0**, and for **dxt==0** the unswizzle:
  `unswap4` + odd-row `DWordInterleave` at `bpl = w*bytes_per_texel`.

## The fourth bug (found from tex_802A7278): dxt==0 textures are DMA-swizzled

The user spotted vertical interleaving lines in `tex_802A7278` (32×64 CI4,
dxt=0). Rendering the candidate un-swizzles proved the correct transform for
**dxt == 0** (the FD10 cache-DL family, 220 of 296 textures):

```
unswap4(data)                     # reverse each 4-byte group (N64 DMA word swap)
then odd-row DWordInterleave       # on odd rows, swap adjacent 32-bit dwords
   at bpl = tile_row_bytes = w * bytes_per_texel
```

This matches Rice's LOADBLOCK TMEM model (`RDP_Texture.h`:
`UnswapCopy` + `DWordInterleave`, and `info.bSwapped = (dxt == 0)`).
For dxt > 0 (FD50 family) the storage is plain (canonical-verified);
for dxt == 0 it is word-swapped + row-interleaved. A 5-pair montage
(old plain vs new unswizzled) picked the new decode 5/5; the deployed app
now renders a crisp checkered start line, continuous lane markings, and
straight-edged buildings.

Note: tinted Rice PNGs (combiner × vertex color, e.g. the road texture
with 227 distinct colors) can never be canonical-matched — only untinted
PNGs work as pixel ground truth.

Results (v2e): **278/296 track-1 textures** decoded (220 unswizzled + 58
plain); 18 failures (16 without palettes in the DL — RGBA/IA-family, old
v1 files retained so the mesh still resolves; 2 tiny bpl<8 textures).
24 textures changed dims vs v1 (the FD50 family, e.g. 64×32→128×16).

## Deployment
- `Rush2049-Mac/Sources/Resources/track1_textures/`: v2e `.rgba` + `.png`
  files, `textures.json` merged (278 new + 18 old).
- `assets/png/track1_textures/`: 296 v2 PNGs re-exported.
- App renders the start-line area matching the emulator screenshot
  (striped crosswalk, coherent building facades) — and after the v2e
  unswizzle, the crosswalk is a crisp checkerboard with continuous lane
  markings and straight-edged buildings.

## Also discovered this session
- The car body strips: the 0x8045D808 strip is **CI8** (256-entry TLUT,
  silver/black streaks). All car strip re-decodes should use the same
  v2e rules (dxt + palette-from-DL + dxt==0 unswizzle).

## Open items
- 16 palette-less textures (RGBA16/IA) — decode directly, no TLUT.
- Track 4 + other tracks: same v2 pass (needs each track's session dump).
- Car strip DLs: CI8 confirmed for the 0x8045D808 strip (silver/black
  streaks, 256-entry TLUT); the full ROCKET ZX re-assembly (5 clusters)
  should use the same dxt + palette-from-DL rules.

## The fifth bug: bpp classification (from the car texture tex_804611A8)

The user spotted vertical banding in `tex_804611A8` (car strip, dxt=0x200,
tile 32×16, stored CI8). v2e's nibble-histogram bpp test was broken (nibbles
can never exceed 16 distinct values) — every texture got CI4. CI8 data read
as CI4 produces exactly the observed alternating-column banding.

Discriminator (validated on canonical ground truths + the user-spotted strip):
compute, on the properly-unswizzled hypothesis data, the byte-adjacency
equality rate vs the within-byte nibble-pair equality rate.
**CI8 iff byte_eq ≥ 0.25 and byte_eq > nib_eq**; else CI4.
(For the gable — a detailed CI4 that fails the naive rule — byte_eq is only
0.186 < 0.25, so it stays CI4.)

Applied to the 61 ambiguous (256-entry-TLUT) textures: 14 flagged as CI8,
**visually verified 14/14** (sunset clouds, sky gradients, foliage,
architectural panels — the CI8 sides won every comparison). These are the
distant-sky/backdrop textures. The remaining 217 with 16-entry TLUTs are
definitive CI4.

v2f = v2e + the 14 CI8 flips. Deployed; app renders the start line clean
(checkerboard crosswalk, lane markings, coherent stadium) with no column
banding. Note the CI8 cloud/sky textures are backdrop elements mostly visible
away from the start-line camera angle.

## Car textures note
The car body strips (e.g. tex_804611A8, src 0x8045E008) follow the same
rules: FD50 + dxt>0 → CI8 at (bpl, tile_bytes/bpl) with the 256-entry
TLUT 0x80384C60. The old car_textures manifest (16×128 "strips") predates
all of this and should be regenerated with the v2f rules.

## Car textures regenerated (v2, car_v2)

The user re-checked `tex_804611A8.png` in `assets/png/car_rocketzx/` — still
banded, because only the TRACK textures had been regenerated. All 19 body
strips + wheel rebuilt with the v2 rules:

- All strips: dxt>0 (plain), dims = (bpl, tile_bytes/bpl):
  dxt=1024→16×32, dxt=512→32×16 (or 32×64), dxt=256→64×16
- **All CI8** (classifier: byte_eq 0.27–0.82 >> nib_eq), confirmed by the
  data itself: strip indices reach 0xd0–0xdf (208–223) — impossible for CI4
- Palette: full 256-entry TLUT 0x80384C60 (all opaque; the old "group 2"
  CI4 view forced the red ramp onto everything)
- Wheel tex_8041EB30: CI8 32×32; shadow kept as-is

Old-vs-new montage: 7/7 pairs fixed (banding gone; content now visible —
red body panels with twin headlights, vents, tread mesh, mechanical bays).

**Crucial validation**: the app initially looked "skeletal" with the new
textures — but the emulator (Glide64) screenshot of the real ROCKET ZX
shows exactly that car: a narrow land-speed rocket with thin exposed
bicycle wheels, red panels flanking a silver ribbed canopy, twin orange
thrusters, four round taillights. The old full-red-wide-body look was the
CI4-misread artifact. The app car now matches the game 1:1.

UV note: some strips wrap slightly (uvmax v≈38 over h=32 etc.) — repeat
addressing, as authored.

## ROCKET ZX GLB export

`assets/models/rocket_zx.glb` — 57 KB glTF 2.0 binary:
- 387 triangles (verified base mesh: body clusters 80463A18 + 80464AE8 +
  4 wheel discs; shadow excluded), 20 materials
- Textures: the v2 CI8 decodes (dims from dxt, full 256-entry TLUT
  0x80384C60) embedded as PNGs, REPEAT wrap, nearest filtering
- Coordinates: car-local 1/16 ft -> meters (×0.3048/16); Y-up
  (x width, y height, z length, nose +z)
- UVs: GBI 10.5 fixed ÷32, normalized per texture, v flipped for glTF
- Vertex COLOR_0 included (modulates baseColor per glTF semantics)

Validated with a software rasterizer (5 views; preview saved to
`assets/png/renders/rocket_zx_glb_views.png`): red panels with checkered
decals and "2049" numbering, silver ribbed canopy spine, twin orange
thrusters, thin dark wheels — matching the emulator's car.

Note: the extra clusters (8047xxxx/8048xxxx, 332 tris) were NOT included —
they render misplaced (their bind transforms come from the DC-branch
sub-display-lists, not yet decoded). The base mesh already matches the
in-game car; the extras are LOD/interior parts.

## GLB v2 fixes (from user's viewer screenshots)

User reported: "some assets rendered backwards" + wheels looking wrong.

1. **v-flip removed.** The first GLB applied `v_gl = 1 − v/32/h`. The
   app (emulator-verified) uses `uv/32/tw, uv/32/th` with Metal's top-left
   origin — same as glTF's convention. N64 v=0 = texture row 0 = top, so
   NO flip is correct. Regenerated without the flip. (The "upside-down
   2049" seen in the user's viewer = the old flip.)

2. **Wheels verified correct.** Rendered the wheel primitive alone:
   side view = full circles, rear/top = thin edges — the discs are flat
   in x (constant ±1.006 m), i.e. side-facing. They are authentic N64
   billboard wheels: paper-thin discs, mostly-black streak texture (the
   amber streaks in-game come from prim-color modulation at draw time,
   which a static GLB doesn't bake). The app's chase view shows the same
   thin black discs.

3. **Thruster "seam"** = authentic: the 80461670 texture's UVs wrap u
   ≈2.2× with REPEAT by design (the game's vent/thruster housing pattern).

Chase-view render saved to `assets/png/renders/rocket_zx_glb_chase.png`.
