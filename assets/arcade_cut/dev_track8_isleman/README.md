# DEV/TRACK8: village circuit (`ISLE_MAN`)

**Extra, non-original content.** In the TE executable this course loads only with debug switch
11 on, which raises the track count to 8 and switches the loader to `/TRACKS/DEV/`
(references/arcade-and-dreamcast-editions.md, "Reachability"). It is not part of the ROM-faithful rebuild and is not used by any
gate.

## What it is

- A complete-looking circuit stored in the SE/TE developer track directory. Its collision
  block is named `ISLE_MAN`. Its art set (`M_*`) shows terraced seafront hotels, pubs (`M_PUB*`),
  a church (`M_CHCH*`), a castle (`M_CAST01`), dry-stone walls (`M_STNW*`), a museum sign,
  sunset sky and sea, plus `START`, `FINISH`, `CKPT` and `CHECKPOINT` banners.
- **Layout.** The terrain is an elongated island about 3.9 × 1.7 miles (principal axes of the
  non-water geometry). Its long axis runs north-north-east to south-south-west, and it rises to
  about 1,160 ft (990 ft on the route). The lap starts on a
  seafront promenade on the south-east coast, climbs inland over the hills and comes back
  (`previews/dev_track8_isleman_top_route.png`).
- **Isle of Man.** The theme is read from the block name, the art and the island outline, so it
  is an interpretation. The outline and the east-coast promenade start fit the island and
  Douglas, but nothing in the files names a place.
- **Lap: 25,069 ft (4.75 mi)**, taken from `/XPATH/xpath8.rwm` points 0..796. The recording
  closes to within 15 ft, and its median height is within 0.2 ft of the collision road.

## Provenance

| item | value |
|---|---|
| image | `sf2049-chd/sf2049se.chd` (SE). Every file listed below is byte-identical in `sf2049te.chd` (checked by `rip_track8.py --te`) |
| `/TRACKS/DEV/TRACK8/objects.rom` | 972,384 B, md5 `5e2201fe60450709d7b42c1ee7e95f17` |
| `/TRACKS/DEV/TRACK8/textures.rom` | 3,866,456 B, md5 `223346288b2f66001be60b8730fcc0c2` |
| `/TRACKS/DEV/TRACK8/worlds.rom` | 62,344 B, md5 `8ffd08deb4078f7a92fef5e3ac843e7a` |
| `/TRACKS/DEV/TRACK8/roaddat.rom` | 605,264 B, md5 `89968811043ed8baf90bbec5203c9921` |
| `/TRACKS/DEV/TRACK8/progress.rom` | 3,216 B, md5 `d31ca87a8005f2372fd54f4e4f8fafe3` (not decoded) |
| `/TRACKS/DEV/TRACK8/dpath.rom` | 384,000 B, md5 `459b5af0028c99d02d44c14bf311c737`. This is a copy of TRACK1's dpath, not this course's |
| `/TRACKS/DEV/TRACK8/dobs.rom` | 2 B, md5 `25daad3d9e60b45043a70c4ab7d3b1c6` (empty) |
| `/XPATH/xpath8.rwm` | 102,400 B, md5 `264dcd295962cf7865e36e18aa39b9b9` (the lap) |
| `/XPATH/dev_xpath8.rwm` | 102,400 B, md5 `e89d68cb1c3927f77f61d2cf45d93613` (an earlier or different recording) |

No raw `.rom` data is stored here. Run `tools/arcade/rip_track8.py` to regenerate this folder
from the CHD.

## Contents

| file | what |
|---|---|
| `dev_track8_isleman.gltf` + `.bin` | all **820 objects**, placed by the 820 `worlds.rom` instances (one world, `TEMP`). LOD0: **9,583 triangles**, 1,070 primitives, UVs, and per-vertex RGBA (`COLOR_0`) |
| `dev_track8_isleman_lod1.gltf`, `_lod2.gltf` | LOD1 (4,161 triangles) and LOD2 (2,532 triangles) of the 53 objects that have them |
| `dev_track8_isleman_collision.gltf` | roaddat block `ISLE_MAN`: **4,935 surfaces** (6,273 triangles) by surface class, plus the 485 PATH nodes as a line strip |
| `textures/*.png` | all **100 textures**, top mip level. 57 are `YIQ_422`, 41 `AYIQ_8422` and 2 `RGB_565` (`M_CLD03`, `M_GRAS02`). All decoded; none failed |
| `paths.json` | roaddat PATH nodes with every field, the lap (xpath8), both XPATH files decoded to positions, the inferred checkpoint-art positions, and the foreign dpath (flagged) |
| `previews/` | `_top.png`, `_top_route.png`, `_oblique.png`, `_street1.png` (seafront start), `_street2.png` (hill section), `_collision_top.png` |
| `report.json` | counts, md5s, per-texture table, parse coverage |

The frame and units are the same as for `../track8_sf`: glTF (X, Y, Z) = (east, up, south),
right-handed, in **feet**. The visual road meshes lie on the collision surfaces (median vertex
distance 0.03 ft).

## What is unfinished or missing (in the data, not in the extraction)

- **No drone path of its own.** `dpath.rom` is TRACK1's. The XPATH recordings exist, but the
  game's XPATH record fields beyond position are not decoded.
- **The roaddat PATH is not one ordered loop.** In file order it has 12 jumps over 150 ft (two
  of them over 1,200 ft), and `pathstart/end/loop` = 481/484/483 point at a 4-node tail. Some of
  this may be the format and not unfinished data, because the PATH table drives road smoothing
  and may be ordered by road piece. So the lap in `paths.json` comes from xpath8. No lap is
  synthesised from the PATH table.
- **Checkpoints are inferred.** There are no `CHK_` objects and no known checkpoint table. The
  three `CKPT`, one `START` and one `FINISH` entries in `paths.json` are the centroids of the
  placed objects that carry that banner art. `progress.rom` probably holds lap-progress data, but
  its format is not known.
- **`dev_xpath8.rwm`** holds 330 continuous points (10,254 ft), then jumps. It sits a median
  94 ft below the collision, so it was recorded on a different version of the terrain.
- No minimap texture, no `vlut`/`vl_zpath`, and an empty `dobs.rom`.

## Decoding notes and uncertainties

These are the same as for `../track8_sf/README.md`: NCC decode from packed registers, alpha mode
read from the data, `doubleSided`, lighting and fog not modelled, Glide S/T convention, identity
instance rotations, and LOD radii in squared feet. Specific to this course:

- The water (`MW00_`, at 5 ft below the shoreline) and the two cloud domes (`M_CLD03`, one above
  and one mirrored below the water plane) are exported as they are. The cloud domes are left out
  of the top-down previews only.
- The 2 `RGB_565` textures use the plain Glide 565 decode, with no NCC table.
