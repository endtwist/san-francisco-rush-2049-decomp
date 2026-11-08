# 018 — F3DEX2 Semantics: Mesh Artifacts Root-Caused and Fixed

## The bug that caused shards, mega-tris, and dropped triangles

The OBJS command streams are **standard F3DEX2-family GBI display lists**.
Opcode census (116 streams, static RAM snapshot `rdram_race2_true.bin`):

| op    | count | meaning |
|-------|-------|---------|
| 0x01  | 1,356 | G_VTX |
| 0x05  | 548   | G_TRI1 |
| 0x06  | 9,115 | G_TRI2 |
| 0xD7  | 7     | G_TEXTURE |
| 0xD9  | 2     | G_SETGEOMETRYMODE |
| 0xDE  | 1,737 | TEX bind (RDPHALF_2 slot repurposed; DE01xxxx = UV-scroll) |
| 0xE0  | 27    | state |
| 0xE2  | 231   | G_SETOTHERMODE_L |
| 0xE3  | 745   | G_SETOTHERMODE_H |
| 0xE7  | 76    | G_RDPPIPESYNC |
| 0xFC  | 294   | state (matrix/params) |
| 0xDF  | 116   | G_ENDDL (one per stream) |

### G_VTX encoding (the fix)

```
w0 = 0x01 << 24 | n << 12 | (v0 + n) << 1
n  = (w0 >> 12) & 0xFF            # exact vertex count
v0 = ((w0 >> 1) & 0x7F) - n      # destination slot in 64-slot buffer
w1 = bank address (0x80 prefix omitted)
```

The old parser read `cnt = (w0 & 0xFF) // 2` — that field is actually
`(v0+n)*2 & 0xFF`, i.e. it read the destination-end, not the count. Two failure
modes:
- When `v0 = 0` it accidentally worked (`(0+n)*2/2 = n`) — why fmt=02-style
  full loads validated byte-identically.
- When `v0 > 0` it over-counted by `v0`, reading **command-stream words as
  vertices** → the "shards"/"haze curtains"/mega-tris. Proof: GT-mesh "curtain"
  vert (258, 64, 45) = the words `0x0102 0x0040 0x002d` of the VTX command
  itself; (1574, 10812, 62) = TRI2 words `0x0626 0x2a3c 0x003e`.

The bank-truncation hack (`bank < ptr1 → clamp`) also misfired: banks live in
the vertex pool *before* the stream by design; only over-counted reads crossed
into the stream.

### TRI semantics (validated, unchanged from earlier work)

- G_TRI1: `05 [i0*2] [i1*2] [i2*2]`
- G_TRI2: `06 [i0*2][i1*2][i2*2] 00 [i3*2][i4*2][i5*2]` — w1.b0 always 0 across
  all 9,115 commands; quad-split pattern `(i0,i1,i2)+(i0,i2,i3)` confirms.
- Index = byte // 2 into the persistent 64-slot buffer.

### Self-containment (why static extraction is exact)

All 116 streams start with `v0 = 0` full loads; mid-stream loads use
`v0 ∈ 0..31`. 18,778 TRI references: **0 unresolvable**. No cross-stream
stale-slot simulation needed — every object's geometry is fully determined by
its own stream.

## Results

`/tmp/m64ctl/build_mesh_f3dex2.py` → `track1_mesh_f3dex2.json`, deployed to
`Rush2049-Mac/Sources/Resources/track1_mesh.json`:

- 18,663 tris / 112 track instances / 275 texture keys, 0 decode failures.
- World bbox x[−338,6131] y[306,1697] z[−1226,3428] ft.
- Giants > 20k ft²: 463 → **323, all real geometry** (hillside backdrop slopes
  with stretched gradient textures, e.g. Twin-Peaks-style hills, y 485–1366).
  Largest 241k ft² tri = clean 3-vert hillside (uv −16..2032 gradient).
- The old "haze curtain" hypothesis: right in spirit (the game does draw big
  stretched-texture backdrop tris), but the specific shard artifacts crossing
  the road were **parser over-reads, not game geometry** — now gone.
- Visual validation (describe_image on 3 flythrough screenshots): road solid
  with lane markings, buildings, lagoon, overpass, palms; **no glitched
  triangles, no rainbow noise, no holes**.

Runtime-DL "ground truth" (`track1_mesh.json` pre-fix) carried the same
over-read bug — its garbage verts are stream words. It remains useful for
index-mapping validation but not as position truth.

## Key files

- `/tmp/m64ctl/build_mesh_f3dex2.py` — canonical extractor (F3DEX2 semantics)
- `/tmp/m64ctl/track1_mesh_f3dex2.json` — canonical mesh
- App mesh: `Rush2049-Mac/Sources/Resources/track1_mesh.json` (copy of above)
- Ground-truth artifacts: `gt_dl_params.json`, `crc_args.log` (CRC-level, still
  valid); position-level GT = visual (emulator screenshots) from now on.

## Next steps

1. Decompile `track_render_process` (0x800A377C) — how objects get assembled
   into the frame DL (instance streaming/culling/LOD order).
2. The 323 real giants: render with fog attenuation to match in-game look.
3. Tree billboard alpha (black bounding blocks noted in screenshot).
4. Remaining asset streams: car models (F3DEX2), audio banks, other tracks.
