# Race State RAM Analysis (Track 1)

**Captured:** Nov 6 2024, ~11s into race, lap 1/3, ROCKET ZX car

**ROM:** San Francisco Rush 2049 (USA).z64  
**Emulator:** mupen64plus 2.6.0 headless harness  
**Dump:** `/tmp/m64ctl/rdram_race.bin` (8MB RDRAM, u32 little-endian)

---

## Key Findings

### 1. Segment Descriptor Table

**Location:** `0x80144030` (base), 772-byte entries

The segment table has 40+ entries, each 772 bytes. Entry[0] points to a runtime struct at `0x80035458` containing:
- ROM offset: `0x0030F570`
- File size: `0x000B0000` (720 KB)
- Chunk count: 5
- Chunk size: `0x16000` (89,600 bytes each)

**Entry[0] dump (first 192 bytes):**
```
0x80144040: 80035458 00000000 dbc56697 24446dc0 11e30736 18b5ce4c 3fc07819 5cf6139d
0x80144060: 00010100 fde7020b 00000000 00000000 00000000 00000000 00000000 00000000
0x80144080: 00000000 00000000 00000000 00000010 00000008 00000010 00000018 00000005
0x801440A0: 01000000 00000007 00007b00 00000000 00000000 00000000 00000000 00000000
```

### 2. File Loader (`0x8000A520`)

**Signature:** `file_load(dest, file_id, out_size_ptr)`

The loader:
1. Validates file_id against count at `struct+0x50`
2. Checks flags bit0 at `struct+0x0`
3. Calls `resolver(0x8000F2D0)` to fill ROM base/size at `struct+4/8`
4. DMA-reads chunks from `struct+0x5c` (chunk table)
5. Calls `chunk_proc(0x8000F8D0)` to verify/decompress each 32-byte header

**Loader struct layout (inferred):**
```c
struct FileLoader {
    u32 flags;           // +0x0: bit0 = loaded?
    u32 rom_base;        // +0x4: ROM offset
    u32 rom_size;        // +0x8: size in ROM
    u8  flags2;          // +0x65: chunk flags
    u16 chunk_count;     // +0x50: number of chunks
    u32 chunk_table;     // +0x5c: pointer to chunk offsets
    // ... more fields
};
```

### 3. Minimap Path Table

**Location:** `0x8034A13C - 0x8034A1DE` (11 entries × 16 bytes = 176 bytes)

**Entry format (16 bytes):**
```c
struct MinimapEntry {
    s16 dx;              // X delta from previous point
    s16 dy;              // Y delta from previous point
    s16 dx2;             // Secondary X delta (alternate path?)
    s16 dy2;             // Secondary Y delta
    s16 dx3;             // Tertiary X delta
    s16 dy3;             // Tertiary Y delta
    u32 nxt;             // Pointer into geometry data
};
```

**Extracted path (cumulative):**
```
(  200,   511)  (  229,   766)  (  229,   767)  (  367,  1278)  (  540,  1789)
(  711,  2044)  ( 1028,  2299)  ( 1377,  2810)  ( 1755,  3065)  ( 2302,  3320)  ( 4167,  4794)
```

**Bounding box:** x[200, 4167] y[511, 4794] — ~4000×4300 minimap units

The `nxt` pointers point into the geometry data region (`0x8034B120`, `0x8034B222`, etc.).

### 4. Full Track Geometry Block

**Location:** `0x8039B000 - 0x804DF000` (1.3 MB decompressed)

**Layout:**
```
0x8039B000 - 0x803BB380: Zero/fill data (16 KB)
0x803BB384 - 0x803BC000: Path point header data (12 KB)
0x803BC000 - 0x803C0000: Path points (72-byte entries, 12 floats each)
0x803C0000 - 0x803CF000: Vertex positions (floats)
0x803CF000 - 0x803D0000: Mixed u16/u8 data
0x803D0000 - 0x80402000: Surface definitions (u16 index lists)
0x80402000 - 0x8040D000: CI texture data (u8)
0x8040D000 - 0x80420000: More index/texture data
0x80420000 - 0x8043A000: Surface definitions
0x8043A000 - 0x80446000: u32 arrays
0x80446000 - 0x80453000: CI textures
0x80453000 - 0x80460000: Surface definitions
0x80460000 - 0x8046A000: CI textures
0x8046A000 - 0x8047C000: Surface definitions
0x8047C000 - 0x8048B000: Mixed surface/texture data
0x8048B000 - 0x8049C000: More surface/texture data
0x8049C000 - 0x804DF000: Fill data (0xad0bff7f pattern)
```

**Path Point Structure (72 bytes per entry):**
```c
struct PathPoint {
    float pos[3];      // +0x00: World position (feet)
    float uvs0[3];     // +0x0C: Orientation row 0 (or next pos)
    float uvs1[3];     // +0x18: Orientation row 1
    float uvs2[3];     // +0x24: Orientation row 2
};
```

**Extracted Path Data:**
- 42 real path points extracted
- Track length: 42,783 ft (8.1 miles)
- Road widths: 20-27 feet (varies by segment)

**First 10 path points:**
```
(-0.0, 2681.6, 632.3)  width=20.0
(1611.3, 1.0, -0.0)    width=20.0
(-0.0, 2673.6, 627.5)  width=20.0
(1648.1, 0.8, -0.0)    width=20.0
(-0.0, 2649.8, 621.2)  width=20.0
(1673.9, 0.5, -0.0)    width=20.0
(-0.0, 2615.5, 612.6)  width=20.0
(1690.0, 0.3, -0.0)    width=20.0
(-0.0, 2312.1, 546.0)  width=20.0
(110.8, 0.7, -0.0)     width=26.0
```

The path points alternate between large-y and large-x coordinates, suggesting an interleaved storage pattern for rendering optimization.

### 5. Audio Bank Directory

**Location:** `0x80122000 - 0x80122600` (1.5 KB)

Contains 4-char bank names + ROM addresses:
- `Dm1` - `Dm7`: Drum banks at ROM `0x316D44 - 0x386D44` (0x10000 stride)
- `Stun`: Stunt sounds at `0x312054+`
- `TRAC K`: Track sounds at `0x31204B+`
- `k1` - `k6`: Various sound effects
- `NFLA`, `AROW`, `GRN`, `BATT`: Power-up/weapon sounds

### 6. gTrackDataA/B

**gTrackDataA (0x8014A110):** All zeros in race state  
**gTrackDataB (0x8014A250):** Active track data
```
0x8014A250: 801108d0 801116d0 2000100 0102 c22219c0 3f6f7000 c3f54ec4 3fa60800
```
- `+0x0`: `0x801108D0` → float array (surface parameters?)
- `+0x4`: `0x801116D0` → unknown
- `+0x8`: `0x00200010` → scaled value?
- `+0xC`: `0x00000102` → count/flags?

---

## File System Summary

The game uses a chunked file system:
1. **ROM files** are stored as compressed/decompressed blobs
2. **File loader** (`0x8000A520`) reads metadata from segment descriptors
3. **Resolver** (`0x8000F2D0`) fills ROM base/size from a hidden directory
4. **Chunk processor** (`0x8000F8D0`) verifies 32-byte headers (memcmp)
5. **Decompression** happens per-chunk (likely zlib raw-DEFLATE)

**Track 1 file:**
- ROM offset: `0x30F570`
- ROM size: `0xB0000` (720 KB)
- Chunks: 5 × `0x16000` (89,600 bytes)
- Decompressed: ~1.3 MB in RAM

---

## Next Steps

1. **[DONE] Extract minimap path** — 11 2D points extracted, bounding box ~4000×4300
2. **[DONE] Extract 3D path points** — 42 points, 8.1 mile track length
3. **[IN PROGRESS] Decode surface definitions** — u16 index lists at 0x803D0000+
4. **[TODO] Extract vertex positions** — float arrays at 0x803C0000+
5. **[TODO] Extract CI textures** — u8 data at 0x80402000+, 0x80446000+, etc.
6. **[TODO] Map to STHEADERTYP** — reconstruct track header from segment data
7. **[TODO] Extract car models** — F3DEX2 display lists (likely in same block)
8. **[TODO] Extract audio** — use bank directory to pull sample banks from ROM
9. **[TODO] Feed data into Swift/Metal renderer** — import extracted track geometry

---

## Files

- `/tmp/m64ctl/rdram_race.bin` — Full 8MB RDRAM dump
- `/tmp/m64ctl/race_state.st` — mupen64plus savestate
- `/tmp/m64ctl/track1_minimap.json` — Extracted minimap path data (11 points)
- `/tmp/m64ctl/track1_path.json` — Extracted 3D path points (42 points, 8.1 mi track)
- `/tmp/m64ctl/track1_geometry.json` — Raw geometry data samples
