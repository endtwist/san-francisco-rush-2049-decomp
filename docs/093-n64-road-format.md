# 093a: The N64 road / collision resource (`NNN_road_<LEVEL>.bin`), fully mapped, and its arcade source

**Lane: xtrack** (opt-in extra tracks, docs/094-xtrack-plan.md). This doc maps the N64 race-track
road resource completely, shows that it is a re-encoding of the arcade `roaddat.rom`, and gives
the measured conversion rules. It corrects docs/069 sec. 2.4 and docs/091 sec. 3, which had the
track layout unmapped.

- Parser: `tools/xtrack/n64road.py` (any road resource, ids 139..157; arenas included).
- Converter: `tools/xtrack/road_convert.py` (arcade roaddat block → N64 road resource).
- Validation: `tools/xtrack/validate_track1.py`, `tools/xtrack/ground_cmp.c`,
  `tools/xtrack/drive_cmp.{c,sh}` (sec. 4, 5).
- Sources: the loader `func_800AB638` (decomp `src/blob/func_800AB638.c`, ported as
  `gamecore/ported/gen/physics/func_800AB638.c`), the decompiled ground query
  (`gamecore/track/track_collision.c`, bit-exact vs the ROM, docs/044), the movers' users
  (`func_800C0294`, `camera_first_person` 0x800BF838, `func_800B2CB4`), and for the arcade side
  the rushtherock `game/stree.h` / `stree.c` (read only, formats and algorithm only).

## 1. Layout (big-endian, as the loader leaves it in RDRAM)

`func_800AB638` sets every table pointer from the header at `D_801526DC`:

| part | size | global | content |
|---|---|---|---|
| header | 16 B | `D_801526F0` | `u16 count[6]`, `u32 polylist_bytes` |
| road segments | `count[0]` × 0x84 | `D_80152034` | sec. 2 (= arcade PATH floats) |
| quadtree nodes | `count[1]` × 0x14 | `D_80124EEC` | s16 parent, u8 0, u8 childmask (bits 0–3) + polylist bit 16 (bits 4–7), s16 xmin, xmax, zmin, zmax, u16 child[4] |
| polys | `count[2]` × 0x18 | `D_801497F8` | u16 flags, u16 attr (nverts low nibble), s16 frame[9] × 2⁻¹⁴, u16 vidx offset |
| vertices | `count[3]` × 8 | `D_8015201C` | s16 x, y, z + u16 5:5:5 fractions (1/32 ft); vertex 0 of a poly is world, the others are local in the poly frame |
| movers | `count[4]` × 0x20 | `D_801525EC`, count `D_8015267C` | u16 tag, u16 poly, s16 rot[9], u16 vertex, s16 pos[3], u16 frac (sec. 2.4) |
| vertex-index lists | `count[5]` bytes | `D_80152568` | per poly: BE u16 start index, optional run byte `0xE0|r`, …; then BE u16 segment index |
| poly lists | `polylist_bytes` | `D_80152460` | per leaf quadrant: u8 n, then BE u16 `(run << 13) | index` |

The sizes add up to the file size exactly for all 19 levels (`n64road.parse` asserts it).

| level | segs | nodes | polys | verts | movers | vidx B | polylist B |
|---|---|---|---|---|---|---|---|
| TRACK1 (139) | 594 | 1,413 | 4,377 | 9,368 | 27 | 25,153 | 38,757 |
| TRACK2 (140) | 541 | 2,265 | 6,051 | 12,309 | 51 | 33,689 | 50,472 |
| TRACK3 (141) | 425 | 3,476 | 6,162 | 14,288 | 52 | 33,903 | 99,492 |
| TRACK4 (142) | 377 | 1,407 | 4,436 | 9,402 | 12 | 26,980 | 27,589 |
| TRACK5 (143) | 494 | 2,241 | 6,076 | 13,650 | 62 | 36,018 | 44,185 |
| TRACK6 (144) | 579 | 1,507 | 7,141 | 13,748 | 33 | 45,432 | 33,708 |
| OBSTACLE1 (157) | 194 | 1,080 | 2,298 | 3,519 | 111 | 15,031 | 11,374 |
| arenas / stunt (145–156) | 0 | | | | 0 | | |

**Corrections.** docs/069 sec. 2.4 reads `count[0]` as "always 0" and `count[4]` as the segment
count, and puts the segments after the vertices. In fact `count[0]` is the segment count, the
segments come first, and `count[4]` is the mover table, which docs/091 called the "unidentified
32-B table". On arenas both counts are 0, so `tools/dc/road.py` still works there.

Details:
- The last poly's trailing segment u16 can lie past `count[5]`, in the first poly-list bytes.
  On TRACK1 it reads 2 bytes into them. The vidx count does not include that last u16.
- Poly-list offset 0 means "no ground". Lists start at offset 1, and byte 0 is not used by any
  leaf on TRACK1. Offsets are 17 bits (child u16, plus bit 4+q of the childmask byte).
- A child index of 0 under a set childmask bit means "no node" (`trk_grid_descend` returns 0).
  TRACK1 has 218 of these.
- The quadtree split is `mid = (a + b) >> 1` with +1 when negative. Quadrant q has bit 0 for
  x ≥ mid and bit 1 for z < mid, the same rule as arcade `downleaf` (h = N64 x, v = N64 z).

## 2. Field meanings, and the arcade source of each

### 2.1 Segments = arcade `PATHTYP` floats

The 0x84-byte segment is the arcade 2049 PATH record (164 B) without its trailing s32 pos[3],
s16 uvs[9] and s16 width. That leaves 33 floats, **in the same order**: `fpos[3], fuvs[9], ve[3],
vl[3], vr[3], fwidth, w, m0, m1, wl, ml, wr, mr, m0l, m0r, m1l, m1r`. The N64 smooth-road
routine `0x800ACC18` (`trk_road_smooth`) is the arcade `fPathInterp`, term for term:

| N64 offset | arcade field | role in 0x800ACC18 = fPathInterp |
|---|---|---|
| 0x00 | fpos | segment origin |
| 0x0C | fuvs | frame: N64 local L = M·(p − origin); L0 lateral, L1 height, L2 along |
| 0x30 | ve | lateral axis: road position = origin + ve·(u − ½)·fwidth |
| 0x3C / 0x48 | vl / vr | normals, lerped by u and then along t; cross product with ve gives the frame |
| 0x54 | fwidth | width used with u |
| 0x58 / 0x5C / 0x60 | w / m0 / m1 | `len = L0·(m1 − m0) + w`, `t = (L2 − L0·m0) / len` (the tube routine uses 0x60 as its length) |
| 0x64..0x70 | wl, ml, wr, mr | `u = ½ ± ½·L0 / (wl/wr + L2·ml/mr)` |
| 0x74 / 0x78 | m0l / m0r | crown (loft) cubic, lerped by u |
| 0x7C / 0x80 | m1l / m1r | not read by the N64 code (0 on TRACK1, as in the arcade) |

The next segment is `seg + 1`, or 0 after the last. The arcade uses `p0 + 1`, or `pathloop` after
the last.

### 2.2 Polys = arcade `SURFTYP`; vertices = arcade `SVERT`

- **frame:** the arcade `uvs` (S16, 1.0 = 0x4000), re-arranged by the frame change (sec. 3).
- **vertices:** in both games, vertex 0 is a world position and the others are offsets in the
  surface frame. Arcade units are S32/40 ft; N64 units are s16 + 1/32-ft fractions.
- **vertex-index lists:** the arcade `vlist` is `count, indices…, [PATH index]`, with the PATH
  index present **only for smooth (0x1000) surfaces** (the `vli` stride is count + 2 for exactly
  those: 1,270 on TRACK1, 121 on TRACK8, 804 on DEV/TRACK8). The N64 always writes the trailing
  u16 and reads it only for 0x1000 (smooth) and 0x2000 (tube).
- **flags:**
  - low nibble = type: 0 pave, 1 dirt, 5 wall. Types 5, 6 and 15 are skipped by the wheel
    query; types 3, 4 and 7 trigger the special-surface stub.
  - bits 4–7 → `car+0x61C` (visual / sound class).
  - bits 8–11 → `car+0x624`, a bank/slope code, negated when 0x8000 is set. On the arcade these
    bits are the boost mask: same position, different meaning.
  - 0x1000 = smooth road (arcade `INTERP_BIT`); 0x2000 = tube (N64 only).
- **attr:** the low nibble is nverts. The upper bits are N64-only:
  - `attr & 0x30` disables skid marks (frontier_skid_marks group) and stores the surface poly
    (`car+0x648`);
  - `& 0x7FF` → `car+0x62C`.
  - On TRACK1, 78% of polys have 0 there. The arcade `snd_flags` / `cut_flags` do not map onto
    it: 0x3140 and 0x7000 both sit on polys with attr 0.

### 2.3 Quadtree and poly lists

The arcade has the same quadtree (`STREETYP`: parent, minh, maxh, minv, maxv, child[4]; leaves
are negative slist indices), but with S32 1/40-ft bounds. The N64 rules measured on TRACK1:
- child bounds are exactly the parent's quadrant (1,412 of 1,412);
- a leaf's list holds the polys whose xz footprint meets the closed quadrant (exact convex
  polygon / rectangle test): equal on 3,933 of 4,022 leaves, a superset on 4,009 of 4,022;
- splitting stops at 10 polys per leaf for quadrants of 37 ft and up, at 20 below that, and at
  ~4–5 ft regardless. No leaf list is empty.

### 2.4 Movers (the 32-byte table)

Each record points one poly (`poly`) and one vertex (`vertex`) at a rest orientation (`rot`) and
rest position (`pos`/`frac`):
- `camera_first_person` 0x800BF838 (a historical name) rotates them by an object's matrices and
  writes the poly frame and the vertex.
- `func_800C0294` translates them.
- `func_800B2CB4` sets the poly flags to 15 (skipped) by tag.

This is how N64 moving collision works: TRACK1 has 27 records, with tag 11 near (2924, 633, 921).
The arcade keeps moving collision in separate roaddat blocks (BARGE, PORTCULLIS, …). The two cut
courses have no such blocks.

## 3. The frame change (measured, exact)

```
N64 world = T · roaddat,  T = [[0,1,0],[0,0,-1],[1,0,0]]   (roaddat x north, y east, z down;
                                                         N64 x east, y up, z north; no offset)
N64 segment frame = T · fuvsᵀ · Tᵀ          N64 poly frame = T · uvsᵀ · Tᵀ
arcade vertex k   = v0 + uvs · v_k   (so arcade local = uvsᵀ (p − v0), N64 local = T · that)
```

- **Translation 0.** Of the 594 N64 TRACK1 segment origins, 500 equal an arcade TRACK1 PATH
  origin after T within 0.01 ft (the mode of all pairwise differences is exactly (0, 0, 0)).
- **Transposed frames.** The arcade stores both frames transposed relative to the N64 frame
  (`frwtobod` in `surfpos`). T is a signed permutation, so the re-arrangement is exact.
- **3.3. `uvs · v` vs `uvsᵀ · v`.** Placing the arcade non-first vertices with `uvs · v` puts
  55% (flat) and 66% (smooth) of them within 0.1 ft of an N64 track1 vertex. With `uvsᵀ · v` the
  figures are 3% and 0.6%.
  **This means `tools/arcade/export_gltf.py` (`parse_roaddat`, used for the docs/092 collision
  glTFs) misplaces every non-first collision vertex.** That covers
  `assets/arcade_cut/*/…_collision.gltf` and the "collision under the road" checks. The tool is
  outside this lane, so it was not changed here. The fix is one line, `U.T @ V[k]` → `U @ V[k]`,
  followed by a re-rip.

## 4. Conversion rules and the TRACK1 ground truth

Arcade TE TRACK1 (= SE, same md5) is the course of N64 track1, but **the N64 data is a
consumer re-work, not a straight conversion**:
- 594 segments against 841 PATH records;
- 4,377 polys against 6,227 surfaces;
- segments 0–49 are N64-only (the tube section);
- the arcade PATH runs 470..528, 531..556, 561..568, 431..469 and 589..754 are used **in
  reverse order** (N64 segments 325–456 and 519–593), with their fields re-derived for the
  reversed direction;
- 44% of N64 poly vertices sit within 1/32 ft of an arcade vertex, 73% within 0.1 ft.

So validation compares the rules on the parts that are the same: the 261 "forward pairs" (N64
segment i and i+1 equal to arcade PATH j and j+1), the shared polygons, and the ground the
physics sees.

### 4.1 Segment rules (`road_convert.convert_path`)

Residual = |N64 − converted| over the 261 forward pairs (`validate_track1.py`):

| field | rule | source | max residual (p99) |
|---|---|---|---|
| origin | T·fpos | data | 0 (one value 0.007 ft) |
| frame | T·fuvsᵀ·Tᵀ | data | 2·10⁻⁴ (1.2·10⁻⁷) |
| ve | T·ve | data | 0 |
| vl, vr | normalize(T·lerp(vl, vr, ¼)), normalize(T·lerp(vl, vr, ¾)) | data + measured rule | 1.4·10⁻³ |
| fwidth | fwidth / 2 | data + measured rule | 0 |
| w, m0, m1 | unchanged | data | 1.8·10⁻³ / 6·10⁻⁵ |
| wl, wr | / 2 | data + measured rule | 0.087 ft (0.032 ft) |
| ml, mr | / 2 | data + measured rule | 6·10⁻³ (1·10⁻⁴) |
| m0l, m0r | lerp(m0l, m0r, ¼), lerp(¾) | data + measured rule | 5.8·10⁻⁴ |
| m1l, m1r | lerp(¼), lerp(¾) | data + measured rule | 0 |

**Why "halve and take the ¼/¾ points" is the same road.** With half widths, the N64 `u` runs
from −½ to 1.5 across the road where the arcade's runs from 0 to 1. Normals and crown taken at the
arcade's ¼ and ¾ points and linearly extrapolated give the arcade's linear interpolation. The
road position term `(u − ½)·fwidth` is unchanged. The only real difference is the
re-normalisation of vl/vr (0.5% in length). The rule is measured, not assumed: it reproduces
N64 track1 to the residuals above.

### 4.2 Poly rules (`road_convert.convert`)

| item | rule | status |
|---|---|---|
| frame | T·uvsᵀ·Tᵀ (s16, exact) | data |
| vertices | v0 world (T·), others local = frame·(p − v0), 1/32-ft rounding (arcade 1/40) | data; ≤ 1/64 ft rounding |
| vertex pool | identical quantised triples shared | encoding choice |
| flags | type kept; walls `0x55 → 0x05`; water `0x2_ → 0x22`; 0x1000 kept | measured (crosstab of polys that are the same polygon on both: (5, 5) 1,036, (0x1000, 0x1000) 783, (0, 0) 333, (0x11, 0x11) 69; water 16 = 16) |
| flags 0x0F00 | dropped | **SYNTH**: arcade boost ≠ N64 bank code (DEV/TRACK8: 2 surfaces) |
| attr upper bits | 0 | **SYNTH**: no arcade source; 0 is the commonest N64 value |
| surfaces < 3 vertices or > 30,000 ft | dropped | **SYNTH**: degenerate arcade records (6 on TRACK1, 0 on the cut courses) |
| surfaces > 15 vertices | fan-split into ≤ 15 | **SYNTH**: N64 nibble and `idx[16]` limit (TRACK8: two 53-vertex surfaces) |
| segment index | arcade trailing PATH index, remapped | data |
| segment order | arcade order; if pathloop > 0, rotated to start at pathloop with one copy of that record inserted after the last | **SYNTH** (re-indexing only): keeps every arcade p0 → p1 pair under the N64 wrap-to-0 |
| quadtree, poly lists | rebuilt with the sec. 2.3 rules | **SYNTH**; control in sec. 4.3 |
| movers | none | **SYNTH**: the courses have no moving collision blocks |

### 4.3 Results on TRACK1 (`validate_track1.py`, output in `/tmp/xtrack-val/validate_track1.json`)

**Structure.**

| | N64 track1 | converted arcade TRACK1 |
|---|---|---|
| segments / polys / verts | 594 / 4,377 / 9,368 | 842 / 6,221 / 13,280 |
| nodes / leaves / mean list | 1,413 / 4,022 / 8.0 | 2,245 / 6,337 / 8.3 |

- Polygons identical to within 0.1 ft: 2,403 of the N64's 4,377, with flags as in the crosstab
  above.
- Quadtree control: N64 track1 with **only** its quadtree rebuilt has 1,407 nodes (N64: 1,413)
  and 38,419 poly-list bytes (N64: 38,757).

**Functional: the decompiled wheel ground query** (bit-exact vs the ROM) on both resources, at
the same points:

| point set | variant | ground found (real / variant) | \|Δh\| < 1/32 ft | < 0.5 ft | normal < 1° | surface type equal |
|---|---|---|---|---|---|---|
| 1,566 road points on the 261 shared segments (±45% of the width, 2 ft up) | requad | 1,563 / 1,563 | **100% (exact)** | 100% | 100% | 100% |
| same | **converted** | 1,563 / 1,549 | **97.5%** | 97.9% | 97.7% (median 0.04°) | 99.1% |
| 5,889 points on every drivable N64 poly | requad | 5,817 / 5,817 | 100% (exact) | 100% | 100% | 100% |
| same | converted | 5,817 / 5,650 | 76.9% | 86.7% | 86.6% | 95.7% |

The second converted row includes everything the consumer version re-modelled: the tube,
reversed and re-derived sections, re-made terrain.

**On the shared road, the converted arcade data gives the same ground as the N64's own data
for 97.5% of points to 1/32 ft.** The rest are where the N64 polys differ from the arcade's (the
same polygon to within 0.1 ft but not to within 1/32 ft, plus re-cut edges).

**Self-check on the cut courses** (points on every converted poly, 0.5 ft up, query on the same
file): ground is found at 99.97% (TRACK8) and 99.99% (DEV/TRACK8). On flat polys, the height
equals 0.5·n_y within 1/32 ft for 97.8% and 90.4%. The rest are non-planar arcade surfaces, up to
1.5 ft out of plane in the source data.

## 5. Driving test (`tools/xtrack/drive_cmp.sh`)

The same harness style as `tools/gate/walls_rom.c` / `SelfTest.walls()`:
- headless app core, the game's own start for TRACK 1 (first race frame, car 0);
- AI on; player at full throttle; 3,600 ticks;
- three variants: `real`, `requad`, and `conv` (the converted arcade TRACK1 put into a free
  RDRAM range and the road globals re-pointed exactly as 0x800AB638 does);
- ground caches cleared at tick 0 in every variant;
- the watched free range is checked to stay zero through the `real` run.

Results are in docs/094-xtrack-plan.md sec. 5. In short:
- requad keeps four of the six cars on the reference path to ≤ 0.2 ft over 3,600 ticks (the
  rest split at one contact on a tie order);
- on the converted arcade collision, all AI cars race the same distance to within 0.1–0.8%,
  with 0 faults and no fall-outs;
- the only fall-out is the circling player in the N64-only tube section, which has no arcade
  collision.

## 6. Cut courses: converted resources

| | TRACK8 `STUNT_TRACK2` | DEV/TRACK8 `ISLE_MAN` |
|---|---|---|
| segments (+1 inserted) | 221 (loop 14) | 486 (loop 483) |
| polys / verts / nodes | 2,589 / 6,555 / 1,123 | 4,935 / 11,484 / 1,659 |
| bytes | 204,022 | 383,385 |
| synthesized | 2 surfaces fan-split (53 vertices) | 2 boost flags dropped |
| limits | all within N64 field ranges (8,192 polys, 64 KB vidx, 128 KB lists, s16 bounds) | same |
