# 092: The two unseen arcade courses: TRACK8 (`STUNT_TRACK2`) and DEV/TRACK8 (`ISLE_MAN`)

**Preservation extraction. Nothing here is used by the rebuild or its gates.** This follows on
from docs/091 ("TRACK8"). The two unfinished courses on the Rush 2049 SE/TE hard disk are
decoded to standard formats: PNG textures, glTF 2.0 geometry and collision, and JSON paths.
The layout and labelling follow docs/069 (`assets/dc_cut/`). This is extra, non-original
content.

- Outputs: `assets/arcade_cut/track8_sf/` and `assets/arcade_cut/dev_track8_isleman/`. Each
  folder has a README covering provenance, contents, what is missing and the uncertainties.
- Tools (`tools/arcade/`):
  - `ncc.py`: Glide texture decoder, including NCC.
  - `export_gltf.py`: parsers for `objects.rom`, `worlds.rom` and `roaddat.rom`, plus the glTF
    writer.
  - `rip_track8.py`: regenerates both folders from `sf2049-chd/sf2049se.chd`. With
    `--te sf2049-chd/sf2049te.chd` it also confirms that the TE files are byte-identical.
- No raw `.rom` bytes go into the repo. Files are extracted to a temporary directory and
  deleted afterwards.
- A full regeneration takes about 1 minute on one core, with previews.

## 1. Results

| | TRACK8 (`/TRACKS/TRACK8`) | DEV/TRACK8 (`/TRACKS/DEV/TRACK8`) |
|---|---|---|
| course | San Francisco circuit from an older Rush game (checkpoints match rushtherock "track 2") | village / island circuit; collision block `ISLE_MAN` |
| objects = worlds.rom instances | 653 = 653 (one world `TEMP`) | 820 = 820 (one world `TEMP`) |
| LOD0 triangles (glTF vertices) | **28,351** (46,233) | **9,583** (14,406) |
| lower LODs | LOD1: 345 objects, 5,164 tris | LOD1 and LOD2: 53 objects, 4,161 and 2,532 tris |
| textures decoded / total | **200 / 200** (150 YIQ_422, 50 AYIQ_8422) | **100 / 100** (57 YIQ_422, 41 AYIQ_8422, 2 RGB_565) |
| collision | `STUNT_TRACK2`: 2,583 surfaces → 4,732 tris; 220 PATH nodes | `ISLE_MAN`: 4,935 surfaces → 6,273 tris; 485 PATH nodes |
| lap | PATH nodes 14..219, closed: **21,247 ft (4.02 mi)** | `/XPATH/xpath8.rwm` points 0..796, closes within 15 ft: **25,069 ft (4.75 mi)** |
| checkpoints | `CHK_01`..`CHK_06` objects (placed) | inferred only: 3 `CKPT`, 1 `START`, 1 `FINISH` banner objects |
| parse coverage | objects.rom 0 unexplained bytes; worlds.rom and roaddat.rom parse to EOF | same |
| failed to decode | nothing | `progress.rom` (format unknown); XPATH fields other than position |

**Nothing in the geometry, texture or collision data failed to decode.** The items not
decoded are `progress.rom` (DEV only), the non-position fields of the XPATH records, and the
grouping of the later paths in `dpath.rom`. Both dpath files belong to other courses anyway.
Lighting, fog and blend state are not modelled.

### TRACK8: San Francisco

![TRACK8 top-down with lap and checkpoints](../assets/arcade_cut/track8_sf/previews/track8_sf_top_route.png)

![TRACK8 start straight](../assets/arcade_cut/track8_sf/previews/track8_sf_street1.png)

- Images: `previews/track8_sf_top.png`, `_oblique.png`, `_street1.png`, `_street2.png`,
  `_collision_top.png`; the textures themselves are in `textures/` (the contact sheet
  `textures_sheet.png` is no longer kept: `rip_track8.py --sheet` writes it on demand).
- **Layout.** The road is a narrow city loop on a peninsula, with water to the west, south and
  east, and textured hills along the northern shore. The sky box is a 56,600 ft wide octagon with its lid at
  19,520 ft.
- **The spur.** It leaves the loop's west side (PATH nodes 0..13) and runs to a large paved pad
  with a walled rectangle (`_collision_top.png`).
- **Scenery is only along the road.** The ground inside the loop has no geometry.
- **Missing data** (all in the files, not in the extraction): no own drone path, no progress
  data, no minimap, no display name, and empty `dobs`/`vlut`/`vl_zpath`.

### DEV/TRACK8: `ISLE_MAN`

![DEV/TRACK8 top-down with lap and banner objects](../assets/arcade_cut/dev_track8_isleman/previews/dev_track8_isleman_top_route.png)

![DEV/TRACK8 seafront start](../assets/arcade_cut/dev_track8_isleman/previews/dev_track8_isleman_street1.png)

- **Layout.** An island about 3.9 × 1.7 miles, with its long axis north-north-east, rising to
  about 1,160 ft. The lap starts on a seafront promenade of terraced hotels on the south-east
  coast, climbs over the hills and returns.
- **Isle of Man.** The block name, the outline and the east-coast promenade start all fit the
  Isle of Man and Douglas. This is an interpretation; no file names a place.
- **The roaddat PATH is not one ordered polyline in file order** (12 jumps over 150 ft), so the
  lap comes from xpath8. That recording lies on the collision road (median height difference
  0.2 ft).
- **`dev_xpath8.rwm`** is a shorter recording made on a different terrain version: it sits a
  median 94 ft below the collision.

## 2. Frames, and a correction to docs/091

docs/091 plotted the roaddat frame with x to the right and y up, and called z vertical. That
is a **mirror image**, and **roaddat z points down**. The evidence:

1. **N64 overlay.** The arcade roaddat overlays the N64 meshes with a pure rotation
   (`match_n64.py`, orient 3: N64 raster (x, −z) = road (y, −x)). That raster is itself a mirror
   of the true N64 map, because the N64 world is left-handed as (x, y up, z) (docs/050). The
   true map is east = N64 x and north = N64 z. Combining the two gives road x = north and
   road y = east. A right-handed frame then needs z = down.
2. **Heights.** Taking world y = −road z as up puts the DEV/TRACK8 water plane at −5 ft, the
   course at 0 to +993 ft, and TRACK8's sky lid at +19,520 ft. The opposite sign would put
   both courses up to 990 ft below the water.
3. **Text in the renders.** With this frame, the "RUSH" banners on both sides of the TRACK8 start
   straight read correctly from the road (`track8_sf_street1.png`). The DEV island comes out with
   its east-coast town and NNE long axis. A mirrored frame would read the text backwards and
   flip the coast.

| frame | axes | handedness |
|---|---|---|
| roaddat (physics) | x north, y east, z **down**; S32 / 40 = feet | right |
| objects / worlds (graphics) | x east, y up, z north; feet | left (the same as the N64 port) |
| relation | road (x, y, z) = world (z, x, −y) | |
| **glTF output** | (X, Y, Z) = (east, up, south) = world (x, y, −z) = road (y, −z, −x); **feet** | right |

Corrections that follow for docs/091's TRACK8 section:
- Its "southern spur" runs **west** from the loop.
- Its plots (`/tmp/track8/*_topdown.png`, `/tmp/dawndusk/verts_*.png`) are mirror images.
- The overlap scores do not change, because the 8-orientation search includes mirrors.

Checks in the frame used:
- Road meshes in the visual glTF lie on the collision surfaces (median vertex distance 0.03 ft
  on DEV, 0.01 ft on the TRACK8 road pieces). Scenery has no collision under it, as expected.
- Collision surfaces are planar in their own `uvs` frame (row 2 is the normal; maximum
  deviation 1.5 ft over 7,518 surfaces).

## 3. Format notes added by this work (2049 deltas against the rushtherock headers)

- **objects.rom vertex = 28 bytes**, not the reference's 24. It holds f32 pos[3], f32 S, f32 T,
  s16 PrevPos (0 or −1), u8 R, G, B, A (A is always 255 here), and u16 pad (0xDEAD). Triangles
  are 8 bytes: three u16 vertex indices and a u16 texture index.
  - The parse accounts for every byte of both objects.rom files.
  - `ObjAnimIdx` is 0, and `ObjAnimCount` equals the object count. ObjDef's s16 pair counts
    0, 1, 2, …, so no animation table is present.
  - `LodRad` is a squared distance in square feet.
- **S/T** use the Glide 2 convention: the longer texture side spans 0..256. UV = S / (256·w/max),
  T / (256·h/max).
- **RomTex** is 80 bytes; `TexPal[12]` is the NCC table in packed register form. Each
  `TexBase` is followed by exactly its mip chain (largest first). `TexModeSST` bits 6 and 7 are
  clamp S and clamp T. `ChromaKey` and `Flags` are 0 throughout.
- **NCC decode** (public Voodoo knowledge): Y[16] are four bytes per register in registers 0–3.
  I[4] and Q[4] are signed 9-bit R/G/B packed at bits 18, 9 and 0 in registers 4–7 and 8–11.
  For a texel t, each channel = clamp(Y[t>>4] + I[(t>>2)&3] + Q[t&3]). AYIQ_8422 adds the alpha
  in the high byte.
  - Validated by eye on TRACK1 (Atari logo, signs, brick, minimap) before use. The plain Glide
    formats (565, 4444 and so on) are decoded too. TRACK1–7 minimaps are ARGB_4444.
- **worlds.rom** records are 76 bytes (the docs/091 table says 80; 76 is right). Name bytes
  after the NUL are uninitialised memory. All instance matrices are identity, the list is flat
  (`next` = i+1, `child` = −1), and every object is placed exactly once.
- **XPATH** positions are in the world frame (file x, y up, z), so road = (z, x, −y).
- **dpath.rom** starts with an MPHEADER (24 B) followed by MPATH records (24 B) whose positions
  are in the road frame.

## 4. Uncertainties (also listed in each README)

- Alpha mode per texture (`MASK` or `BLEND`) is chosen from the alpha values present, not from
  the game's blend state. Materials are `doubleSided` because the culling mode is unknown.
- Lighting, fog, the Voodoo combine and the dawn/dusk-style tinting are not reproduced. The
  previews are texture × vertex colour with nearest-texel sampling (`tools/content/render.py`).
- Instance matrix order (M·v or v·M) cannot be confirmed, because every matrix is identity.
- The DEV checkpoint positions are inferred from banner art, and the place identification is
  interpretation.

## Correction (2026-11-11): collision vertex rotation

`tools/arcade/export_gltf.py` rotated each surface's non-first vertices by `uvsᵀ·v`; the correct form is `uvs·v`. This was found by the xtrack lane (docs/093-n64-road-format.md): with `uvs·v`, 55–66 % of arcade TRACK1 collision vertices land on N64 track1 vertices, against 0.6–3 % before. Both courses were re-ripped. Collision vertices now sit on the drawn geometry: median distance 0.05 ft (TRACK8) and 0.03 ft (DEV/TRACK8), with 54 % and 90 % within 0.5 ft. The rest are collision-only surfaces such as invisible walls. The earlier collision glTFs had every non-first surface vertex misplaced.
