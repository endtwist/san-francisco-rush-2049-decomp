# TRACK8: unnamed San Francisco circuit (`STUNT_TRACK2`)

**Extra, non-original content.** This course was never playable in a released arcade build
through any normal setting (references/arcade-and-dreamcast-editions.md, "Reachability"). It is not part of the ROM-faithful
rebuild and is not used by any gate.

## What it is

- An eighth arcade track slot that first appears in **San Francisco Rush 2049 Special Edition**.
  Tournament Edition carries it over byte for byte.
- It is a **San Francisco circuit from the older Rush games, rebuilt in the 2049 engine**. The
  six checkpoint objects `CHK_01`..`CHK_06` lie within a median 14 ft of the checkpoint list that
  the rushtherock source uses for its "track 2" (`game/cpinit.c`). Which SF Rush course this is
  by name is not established.
- Lap: roaddat PATH nodes 14..219, closed 219 → 14, **21,247 ft (4.02 mi)**. Nodes 0..13 are a
  short separate segment on a spur. The spur leaves the loop's western side and runs about
  3,000 ft west to a large paved pad, visible at the left of `previews/track8_sf_top.png`. The
  pad's purpose is unknown. (references/arcade-and-dreamcast-editions.md calls this the "southern spur" because its plots were
  mirrored; see references/arcade-and-dreamcast-editions.md)
- The art is San Francisco themed. It includes Golden Gate (`GG*`), `BAYBRIGE`, `COIT`,
  `EMBARC_01`, Presidio (`PRESID*`), Palace of Fine Arts (`POFA*`) and Marina textures, Victorian
  house sets (`HSETOP/HSEBOT`), "RUSH" banners, grandstands and a bay with hills.

## Provenance

| item | value |
|---|---|
| image | `sf2049-chd/sf2049se.chd` (SE). Every file listed below is byte-identical in `sf2049te.chd` (checked by `rip_track8.py --te`) |
| `/TRACKS/TRACK8/objects.rom` | 1,905,832 B, md5 `959b0c20da7efc5f3c0c6c279ab8b58d` |
| `/TRACKS/TRACK8/textures.rom` | 4,970,952 B, md5 `51a3bb086ea0a611ec40c293b26593f7` |
| `/TRACKS/TRACK8/worlds.rom` | 49,652 B, md5 `216c53ded6a47993a60415b28f8adf38` |
| `/TRACKS/TRACK8/roaddat.rom` | 338,944 B, md5 `d68ea88b21bef0aefd16b0f898210379` |
| `/TRACKS/TRACK8/dpath.rom` | 384,000 B, md5 `8a2156b5c0647752e2d6e7ff4499159b`. This is the original-2049 TRACK6 placeholder, not this course's drone path |
| `/TRACKS/TRACK8/dobs.rom` | 2 B, md5 `25daad3d9e60b45043a70c4ab7d3b1c6` (empty) |
| `/TRACKS/TRACK8/vlut.rom`, `vl_zpath.rom` | 6,291,456 B and 8,388,608 B, all zero (md5 `da6a0d09…`, `96995b58…`) |

No raw `.rom` data is stored here. Run `tools/arcade/rip_track8.py` to regenerate this folder
from the CHD. `report.json` lists every md5.

## Contents

| file | what |
|---|---|
| `track8_sf.gltf` + `.bin` | all **653 objects**, placed by the 653 `worlds.rom` instances (one world, `TEMP`). LOD0: **28,351 triangles**, 2,119 primitives (one per object × texture), UVs, and the per-vertex RGBA colours (`COLOR_0`) |
| `track8_sf_lod1.gltf` | LOD1 of the 345 objects that have one (5,164 triangles). No object has LOD2 or LOD3 |
| `track8_sf_collision.gltf` | roaddat block `STUNT_TRACK2`: **2,583 surfaces** (4,732 triangles), one untextured primitive per surface class, plus the 220 PATH nodes as a line strip |
| `textures/*.png` | all **200 textures**, top mip level, RGBA. 150 are `YIQ_422` and 50 are `AYIQ_8422`, all NCC. Every texture decoded; none failed |
| `paths.json` | PATH nodes with every field, the lap, the 6 checkpoints, and the foreign dpath (flagged) |
| `previews/` | `_top.png` (orthographic, north up), `_top_route.png` (lap and checkpoints), `_oblique.png`, `_street1.png` and `_street2.png` (driver-height views on the lap), `_collision_top.png` |
| `report.json` | counts, md5s, the per-texture format/clamp/alpha table, and the parse-coverage check |

**Frame and units.** All glTF files use (X, Y, Z) = (east, up, south), right-handed, in **feet**,
so a viewer that assumes metres shows everything 3.28× too large. The derivation is in references/arcade-and-dreamcast-editions.md The visual and collision files share one frame: road surfaces in the two files coincide
to within 0.01 ft.

## What is unfinished or missing (in the data, not in the extraction)

- **No drone path.** `dpath.rom` is a copy of a placeholder from another course, and no XPATH
  belongs to this track. `/XPATH/xpath8.rwm` traces DEV/TRACK8.
- **No progress data, no visibility data, no dynamic objects.** There is no `progress.rom`,
  `vlut`/`vl_zpath` are preallocated zeros, and `dobs.rom` is empty.
- **No minimap texture** (`TRACK8`), although the executable's slot→minimap table names one.
- **No display name.** The executable's track-name function stops at 7 tracks.
- **Sparse scenery.** Art lines the road, but the area inside the loop has no geometry at all,
  so the top-down view shows background there. Whether that was intended (fog hides it) or
  unfinished cannot be told from the files.
- The checkpoints exist only as placed objects. No 2049 checkpoint or timing table for slot 8
  was found.

## Decoding notes and uncertainties

- **Textures (`tools/arcade/ncc.py`).** NCC tables are decoded from their packed register form
  (16 Y values, 4 I and 4 Q signed 9-bit RGB triples). Every mip chain size matches the
  spacing of `TexBase`, and the decoder was checked by eye on TRACK1 textures (Atari logo,
  signs, brick, minimap). Only the top mip level is exported.
- **Alpha.** Format 9 alpha is exported as is. A material is `MASK` when every alpha value in
  the texture is 0 or 255, and `BLEND` otherwise. That is a reading of the data, not of the
  game's blend state. `ChromaKey` is 0 and `Flags` is 0 for every texture, so no chroma keying
  is applied.
- **Lighting is not reproduced.** The game's Voodoo colour combine, fog and per-track lighting
  are not modelled. The previews show texture × vertex colour with nearest-texel sampling.
- **Culling is unknown.** Every material is `doubleSided`. Triangle winding is kept relative to
  the geometry, which means it is reversed in the index order because the world frame is mirrored
  into glTF.
- **UVs** follow the Glide 2 convention: the longer texture side spans S or T 0..256. Samplers
  use the `TexModeSST` clamp bits (27 of 200 textures clamp).
- **Instance transforms** are all identity rotations plus a translation, so whether the matrix is
  applied as M·v or v·M cannot be confirmed from this course.
- **LOD switch distances** are stored as squared feet (for example 640,000 = 800 ft). They are
  kept in `report.json` and the mesh `extras`, not as a glTF LOD extension.
- **dpath** is decoded only for its first MPATH run, and it is not this course's data anyway.
- The checkpoint ↔ rushtherock match and the reachability analysis are from references/arcade-and-dreamcast-editions.md.
