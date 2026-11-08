# Track Geometry Extraction (Track 1 - San Francisco)

**Date:** Nov 6 2024  
**Source:** `/tmp/m64ctl/rdram_race.bin` (mid-race RDRAM dump)

---

## Summary

Successfully extracted the following track geometry data from the live RAM dump:

| Component | Location | Count | Notes |
|-----------|----------|-------|-------|
| Minimap path | `0x8034A13C` | 11 points | 2D delta-encoded, bounding box ~4000×4300 |
| 3D path points | `0x803BC000` | 42 points | 72-byte entries, 8.1 mile track |
| Vertices | `0x803C0000` | 758+ | Local coordinates (relative to path) |
| Surfaces | `0x803D0000` | TBD | u16 index lists |
| Textures | `0x80402000` | TBD | CI (Color Index) format |

---

## gTrackDataB Structure

**Location:** `0x8014A250`

```c
struct gTrackDataB {
    float unknown0;      // 0x8014A250: -7feef730
    float unknown1;      // 0x8014A254: -7feee930  
    float param0;        // 0x8014A258: 1527.0 (track length?)
    float param1;        // 0x8014A25C: 1636.0
    float param2;        // 0x8014A260: 1000.0
    float scale0;        // 0x8014A264: 0.001
    float scale1;        // 0x8014A268: 0.001
    float scale2;        // 0x8014A26C: 0.001
    float unknown3;      // 0x8014A270: -3600.0
    float unknown4;      // 0x8014A274: -3600.0
    // ... more fields
};
```

**Pointer 0x801108D0 (track parameters):**
```
1527.000  1636.000  1000.000  0.001    0.001    0.001    -3600.000  -3600.000
```

**Pointer 0x801116D0 (scaling factors):**
```
0.000     1.000     1.000     1.001    1.000    1.000     1.000     0.000
```

---

## Data Structures

### Minimap Entry (16 bytes)

```c
struct MinimapEntry {
    s16 dx;              // X delta from previous point
    s16 dy;              // Y delta from previous point  
    s16 dx2;             // Secondary X delta (alternate path?)
    s16 dy2;             // Secondary Y delta
    s16 dx3;             // Tertiary X delta
    s16 dy3;             // Tertiary Y delta
    u32 nxt;             // Pointer to surface/vertex data
};
```

**Location:** `0x8034A13C - 0x8034A1DE` (11 entries = 176 bytes)

**Extracted path (cumulative):**
```
(  200,   511) → (  229,   766) → (  229,   767) → (  367,  1278) → (  540,  1789)
→ (  711,  2044) → ( 1028,  2299) → ( 1377,  2810) → ( 1755,  3065) → ( 2302,  3320) → ( 4167,  4794)
```

### Path Point (72 bytes)

```c
struct PathPoint {
    float pos[3];        // World position (feet)
    float uvs0[3];       // Orientation matrix row 0 (or next position)
    float uvs1[3];       // Orientation matrix row 1
    float uvs2[3];       // Orientation matrix row 2
};
```

**Location:** `0x803BC000 - 0x803C0000`

**Notes:**
- Entries alternate between "large-y" and "large-x" coordinates
- Width data stored in subsequent entries (typically 20-27 feet)
- Total track length: 42,783 feet (8.1 miles)

### Vertex (12 bytes)

```c
struct Vertex {
    float x;             // Local X (relative to path point)
    float y;             // Local Y (height)
    float z;             // Local Z (relative to path point)
};
```

**Location:** `0x803C0000 - 0x803CF000`

**Notes:**
- Local coordinates (small values like 26.1, 12.9)
- Likely surface vertices for road rendering
- 758+ vertices extracted

### Surface Index List (u16 arrays)

**Location:** `0x803D0000 - 0x80402000`

**Pattern:**
```
0x0240 0x0a9e 0x0ab0 0x04bf 0x04c7 0x0240 0x0240 0x0ac2
0x0ad4 0x04cf 0x04d7 0x0240 0x0240 0x0ae6 0x0af8 0x04df
```

**Interpretation:**
- `0x0240-0x0242`: Vertex index (increments slowly)
- `0x0a9e, 0x0ab0, 0x0ac2...`: Surface indices (increment by 0x0008)
- `0x04bf, 0x04c7, 0x04cf...`: Additional indices (increment by 0x0008)

### CI Texture (u8 arrays)

**Locations:**
- `0x80402000 - 0x8040D000`
- `0x80446000 - 0x80453000`
- `0x80460000 - 0x8046A000`

**Format:** Color Index (CI) - single byte per pixel, palette referenced

---

## File System

### ROM File (Track 1)

| Field | Value |
|-------|-------|
| ROM offset | `0x0030F570` |
| ROM size | `0x000B0000` (720 KB) |
| Chunks | 5 × `0x16000` (89,600 bytes each) |
| Decompressed | ~1.3 MB in RAM |

### Segment Descriptor

**Base:** `0x80144030`  
**Entry size:** 772 bytes  
**Entry[0] struct:** `0x80035458`

```c
struct SegmentDescriptor {
    u32 rom_ptr;         // Pointer to ROM metadata (0x80035458)
    u32 unknown[3];
    // ... more fields
    u32 loader_struct;   // +0x0C: Pointer to loader struct
    // ... 772 bytes total
};
```

---

## Extraction Scripts

### Python Extraction Script

```python
#!/usr/bin/env python3
import struct, json

raw = open("/tmp/m64ctl/rdram_race.bin", "rb").read()

# Extract minimap path
tbl = 0x8034A13C
minimap = []
x, y = 0, 0
while tbl < 0x8034A1DE:
    dx, dy, _, _, _, _, _ = struct.unpack_from("<6hI", raw, tbl-0x80000000)
    x += dx; y += dy
    minimap.append((x, y))
    tbl += 16

# Extract 3D path points
a = 0x803BC000
path = []
k = 0
while a + k*72 < 0x803C0000:
    floats = struct.unpack_from("<12f", raw, a+k*72-0x80000000)
    x, y, z = floats[0], floats[1], floats[2]
    if abs(x) > 100 or abs(y) > 100 or abs(z) > 100:
        path.append([x, y, z])
    k += 1

# Extract vertices
a = 0x803C0000
vertices = []
while a < 0x803CF000:
    x, y, z = struct.unpack_from("<3f", raw, a-0x80000000)
    if abs(x) < 5000 and abs(y) < 500 and abs(z) < 5000 and (abs(x) > 10 or abs(z) > 10):
        vertices.append([x, y, z])
    a += 12

print(f"Minimap: {len(minimap)} points")
print(f"Path: {len(path)} points")
print(f"Vertices: {len(vertices)} points")
```

---

## Next Steps

1. **[DONE] Extract minimap path** — 11 2D points extracted, bounding box ~4000×4300
2. **[DONE] Extract 3D path points** — 42 points, 8.1 mile track length
3. **[DONE] Extract vertices** — 758 local vertices
4. **[DONE] Create Swift structures** — TrackData.swift with all types
5. **[IN PROGRESS] Decode surface format** — u16 index lists at 0x803D0000+
6. **[TODO] Extract CI textures** — decode palette and pixel data
7. **[TODO] Import into renderer** — feed extracted geometry into Metal renderer
8. **[TODO] Verify against original** — compare rendered output with emulator screenshot

---

## Swift Integration

Track data structures created in `Rush2049-Mac/Sources/Core/TrackData.swift`:

- `TrackHeader` — STHEADERTYP equivalent
- `PathPoint` — 3D path point with position and width
- `MinimapPoint` — 2D minimap point
- `Vertex` — Local vertex position
- `Surface` — SURFTYP equivalent
- `SurfaceTreeNode` — STREETYP equivalent (quadtree)
- `TrackData` — Complete track container with loading methods

---

## Files

| File | Description |
|------|-------------|
| `/tmp/m64ctl/rdram_race.bin` | Full 8MB RDRAM dump |
| `/tmp/m64ctl/track1_minimap.json` | 11 2D minimap points |
| `/tmp/m64ctl/track1_path.json` | 42 3D path points |
| `/tmp/m64ctl/track1_vertices.json` | 500 vertex samples |
| `/tmp/m64ctl/track1_geometry.json` | Raw geometry samples |
| `/tmp/m64ctl/track1_complete.json` | Complete extraction (minimap + path + vertices) |
| `/tmp/m64ctl/track1_texture0.json` | CI texture sample with palette |

---

## UPDATE: Full-mesh extraction COMPLETE — renders clean (Nov 7)

### The last two bugs (both now fixed)

**1. VTX bank overrun (geometry shards).** The mid-race snapshot has
runtime-rewritten VTX bank pointers; the last banks of several streams overlap
the command stream itself (e.g. TRACK1L53571 VTX#103: bank 0x802D7398, cnt 29 →
end 0x802D7560 > cmds 0x802D74A8). Reading past the stream = command words parsed
as vertices (shard signature: raw coords like (−7680, 32, −14320) = `E2`/VTX
words). **Fix:** truncate each bank at the stream start
(`cnt = min(cnt, (cmds − bank)/16)`). Result: mega-tris (>100k ft²) 564 → **22**
(runtime DL has 28); triangle match vs runtime DL = 96.2%.

**2. Texture export keyed by the wrong address (rainbow noise).** The mesh `tex`
field is a **DL pointer** (a TXLD program address); each DL loads pixels from a
separate **IMAG src** address (e.g. DL 0x802AB3F8 → pixels at 0x80289568).
The 294-texture export decoded pixels AT the DL address — i.e. fed command bytes
into the CI decoder → every texture was rainbow garbage. The old 67-instance
render looked clean only because it used the original 243-file export.
**Fix:** `/tmp/m64ctl/export_app_textures.py` re-runs the verified decode
(decode_all_textures.py logic, keyed by DL pos; 296 exports, pixel-identical to
the rice-verified tex_out decode for src 0x80289568: 0/2048 pixels differ).

### Current state
- `track1_mesh.json`: 18,698 tris / 117 instances / 278 texture keys, 0 load failures.
- Render verified clean: asphalt roads with yellow/white lane markings + barrier
  walls, windowed building facades, Palace-of-Fine-Arts rotunda, lagoon water,
  Golden-Gate-style red bridge with tower + alpha-blended cables, forested hills
  with billboarded trees. No rainbow noise; shards eliminated (camera-clipping
  wedge = flythrough path issue, not mesh).
- Remaining visual issues: 1–2 thin spikes, one terrain seam gap, camera path
  wanders (48,101 ft instance-waypoint chain — 6× a real lap).
- `/tmp/m64ctl/track1_full_mesh.json` = corrected mesh; runtime ground truth
  preserved at `/tmp/m64ctl/track1_mesh.json`.

### PTHD = animated-object path registry (new finding)
PTHD @ 0x803456D0 holds named records with paths into PATH @ 0x80344190:
`TRAPDOOR2`, `1FLAG1`, `2FLAG1`, `BKWARRIER`, `TROLLEY1`, `GONDOLA2`, `TRAINERG`,
`ELEVATOR1` (×3 placements), `GONDOLA1`, `GLASSWALL`, `TOILET2`, `TRAPDOORT1`,
`TRIGGER` (checkpoint triggers ×6+). Each record: name[12], count/flags,
IMAG ptr, PATH-data ptr, runtime-state ptr (0x8038xxxx). Record path-data
ptrs: TRAPDOOR2→0x80344190, 1FLAG1→0x80344218, 2FLAG1→0x803442A0, BKWARRIER→
0x803443B0, TROLLEY1→0x80344438, GONDOLA2→0x80344614/0x803447F0/0x80344878,
TRAINERG→0x80344900, ELEVATOR1→0x80344988/0x80344A98/0x80344BEC, GONDOLA1→
0x80344C74, GLASSWALL→0x80344DC8/0x80344E50, TOILET2→0x80344FE8,
TRAPDOORT1→0x80345070/0x803450F8, TRIGGERs→0x80345180+.
→ future workstream: animated set pieces driven by these paths.

### Runtime PathNode window (road centerline ground truth)
0x803BC010 + k×132 (186 nodes fill 0x803BB000–0x803C1000 exactly): pos[3]
(E/U/S ft), orientation 3×3, roadWidth (+0x50), segLength (+0x5C). ~6.5 ft
spacing; window covers only ~3,000 ft of the lap (streamed; start (2681, 633,
1598) → end (3258, 781, 688), not a loop). Full lap needs windowed dumps at
multiple car positions, or reassembly from PATH/PTHD.
