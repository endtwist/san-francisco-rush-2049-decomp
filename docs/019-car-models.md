# 019 — Car Model Extraction (ROM → Metal)

**Milestone: the ROM-extracted ROCKET-class car body renders in Metal, textured, correctly
placed on the real track at the real start line.**

## Source

Player car is drawn as **two mirrored F3DEX2 streams** in RDRAM (frame-DL region 0x80059xxx
drives the pair via matrix pairs):

| Stream | Tris | Verts | Textures | Role |
|---|---|---|---|---|
| `0x80463A18` | 195 | 496 | 19 | right(?) half — 19 CI8 textures + palette binds |
| `0x80464AE8` | 166 | 465 | 0 | mirrored half — reuses bound texture state |

- Merged mesh: **337 tris**, 19 textures, saved as `cars/car_full_1.json`
  (tool: `/tmp/m64ctl/extract_car.py` — same F3DEX2 semantics as doc 018).
- Scale/semantics identical to track: vertices ÷16 → ft; TRI index = byte//2 into
  the persistent 64-slot bank; each 0x01 VTX replaces the bank.
- Wheels are **not** in these streams — drawn separately in the frame DL
  (candidates: 5×5 ft quads @ `0x80353980`/`0x80353A40`; 18×18 ft 48-tri model @
  `0x8041FEE8` drawn 4× with consecutive matrices — follow-up).

## Textures

`/tmp/m64ctl/decode_car_textures.py`: car DLs use the canonical texture-DL shape
(doc 018) with **CI8 + shared TLUT at 0x8045D608** (gray-blue ramp). Decode:
CI8 byte → palette RGBA. 19 textures, sizes e.g. 38×145, 38×81, 37×149.
Exported to `Rush2049-Mac/Sources/Resources/car_textures/` + `manifest.json`
(`{texKey: {file, w, h}}`; renamed from `textures.json` — SwiftPM `.process` forbids
duplicate resource basenames).

## App integration (Renderer.swift)

- `loadCarMesh()`: decode `car_mesh.json` (MeshTriangle shape, `tex` `""` = untextured),
  group by texture, load RGBA, build vertex buffer.
- **Coordinate frame** (identical to track convention): car local (x width, y height,
  z length; nose = +z) → app = `(lx, lz, ly)`, then rotate about app Z, translate.
- **Placement**: real start line = (E 1852.66, S 1864.41). **Road surface U = 532.0**
  (from horizontal-triangle query on `track1_mesh_f3dex2.json`; the 558-level nearby is
  the start gantry — F1FLAG's 543.66 was a prop offset, NOT road height). Car parked
  just behind the line at E 1878, facing **west** (θ = π/2 — driving direction on the
  S=1868 road; verified against flythrough tangent at path[0]).
- `renderCarMesh()` — same textured pipeline as the track; drawn after track pass.

Result log: `[car] 337 tris -> 1011 verts, 20 groups (0 tex failures)`.

## Wheels, shadow, coins — frame-DL decode (0x80062xxx)

Object bind (DE) + matrix (DA) pairs in the live frame DL, car region:

- **Body halves** `0x80463A18` + `0x80464AE8` at matrix `0x800595D0`.
- **AI car #2**: `0x804859C0` + `0x80486D88` at matrices `0x80059B10/0x80059B50`.
- **Coins** (collectibles!): `0x80353980` + `0x80353A40` — 5×5 ft flat quads, 64×64 gold
  emblem textures (`80353670/803536E8/80353760/803537D8`), drawn ×5 in the region.
- **Wheels**: `0x8041FEE8` — 48-tri flat disc (18×18 ft local, radial-streak gradient
  texture `8041EB30` 32×32), drawn **4×** in pattern `disc, disc, shadow, disc, disc`
  at matrices `0x80059D10/D50/DD0/E10` (all four share identical rotation rows =
  billboard-style wheel discs, classic N64).
- **Blob shadow**: `0x8036C770` — 4-tri 20×15 ft quad, texture `80369B70` (32×32,
  dark teal, fully opaque — alpha comes from the RDP blender, not the texture).

App assembly (baked into `car_mesh.json`, 533 tris total): body 337 + 4 wheel
instances (disc plane XY → wheel plane (length, height), radius 9.1→2.3 ft at
(±3.3, 1.0, ±4.5)) + shadow quad (13×9.5 ft, vertex alpha 140/255 at y=0.12).

## Verification (2025-XX-XX)

Parked debug camera (E 1990, U 556) → `/tmp/rush_car_f.png`: car centered on road at
checkered start grid, on pavement, wedge body with pink/cyan panels. Closeup
(E 1916, U 540, ~35 ft behind) → `/tmp/rush_car_h.png`: 4 wheel discs read as tires
(thin billboard planes, authentic to the original technique), shadow cleanly under
chassis, checkered start grid ahead, Golden Gate in background — “reads unmistakably
as a low-slung arcade race car sitting planted on the track at the starting grid.”

## Notes / gotchas

- SwiftPM `.process` **flattens** resource subdirectories — bundle lookups need the
  root fallback (`url(forResource:ext:)` without subdirectory), same as track textures.
- `TrackMeshData` requires non-optional `meta` + `instances` — car JSON includes
  `instances: []`.
- Name `carVertexCount` already existed (placeholder car) — new property is
  `carMeshVertexCount`/`carTextureGroups`.
- The flythrough path starts at J-begin (E 1301, S 1868) — it does **not** pass the
  start line (which lies 551 ft east of path[0]).

## Next

1. Other cars (AI): `0x804859C0` + `0x80486D88` (same merge recipe as body halves).
2. Coins: `0x80353980`/`0x80353A40` + gold emblem textures — ready to instance on track.
3. ~~Make the car DRIVEN~~ → **done in doc 020** (physics + chase cam + real start line).
4. Matrix format (0x40-stride table @ 0x80059xxx) — decode via decomp of the
   object-bind path; needed for exact wheel/shadow placement per frame.
