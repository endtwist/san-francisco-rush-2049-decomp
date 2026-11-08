# 030 — ROCKET ZX Car-Select Model: The Real Wheels Found

## User report
The GLB (and app) showed the ROCKET ZX with **flat paper-thin billboard wheels**
and some textures mirrored. Emulator car-select comparison requested.

## Emulator ground truth (exported frames, not screenshots)
- **m64play now exports frames directly**: `M64CMD_READ_SCREEN` →
  640×480 RGB (3 B/px, bottom-up), written raw via the `cmd` file, converted to
  PNG in Python. No more desktop screenshots.
- Navigation is deterministic: `navigate.py` (screen-index polling) +
  `live.sh` (press/shot/save/load) + **savestate**
  `/tmp/m64ctl/states/carselect.sav` → resume to car-select in ~15 s.
- Car-select ROCKET ZX shows:
  1. **Wheels = true 3D cylinders** with silver multi-hole rims, tread wrapping,
     noticeable tire width — NOT flat discs.
  2. **ONE central thruster** nozzle (not two — my GLB's 2.2× u-wrap
     duplicated it).
  3. "2049" decal reads correctly on the left rear tailfin; checkered flag
     decal along the side.

## The car-select model format (new discovery)
The front-end loads the car as a **named modular part table** at
`0x8028DF50`, 19 entries × 0x58 bytes:

    ENGINE01G1..ENGINE05G1   (engine pieces)
    FRAME01G1..FRAME03G1    (chassis)
    SHOCK01G1..SHOCK03G1    (suspension; pre-positioned +x side)
    TIRE01G1..TIRE04G1      (4 cylinder tires, 144 verts / 96 tris each)
    TRANS01G1..TRANS02G1    (transmission)
    TURNTABLEBAS(E)/G1      (pedestal)
    BLACK                   (backdrop quad)

Entry layout: name[0x0C] + fmt(1007E000) + bounding-radius float + 3× 0x10
flags + **DL pair at +0x20** (DL = commands, B = vertex-pool base) + more flags.
Each part DL = standard F3DEX2 (VTX/TRI2/DE-tex-branch/DF); parts share small
texture sub-DLs at 0x8028DD70/0x8028DDE8/0x8028DED8 (FD50/F3-LOADBLOCK/FD10/E8/F0).

Tire geometry: radius 15–17 units (1/16 ft), width ±6–11, ring structure at
y/z = ±17,±15,±11,±10,±8,±6,0… = sidewall profile. **The race's 48-tri flat
discs are the in-race LOD; the cylinders are the showcase model.**

## Extraction result
`SFRush2049-decomp/data/rocketzx_carselect_mesh.json` — 4,613 tris:
- body clusters 0x802C3998 (195) + 0x802C4A68 (142) — same shell as race model
- all 17 mechanical parts (mirrored copies for the left side)
- 4 cylinder tires placed at wheel spots (x=±46, y=16, z=+73/−70)

Flat-shaded validation render matches the emulator geometry: wedge body,
canopy spine, 4 cylinder wheels at the corners, mechanical parts between body
and wheels (see `assets/png/renders/cs_model_front2.png`).

## Remaining (next steps)
1. **Part texture decode** — new format variant: LOADBLOCK dxt values
   15/31/511 (2^n−1), TLUT declared via trailing FD10+E8+F0 0x0703C000.
   Tire = 2048 B @0x8028DD28, TLUT @0x8028DD48. Then the wheels get their
   silver rim + tread, and the body its red/black/silver palette.
2. **Thruster fix**: verify one central nozzle after textures (u-wrap 2.2×
   on 80461670 may compress the two draws into one).
3. Replace car_mesh.json wheels with cylinders in the app + GLB v3.

## Final fixes (GLB v3 shipped)

1. **GLB index bug (root cause of "no textures")**: the builder computed each
   triangle's base vertex index as `len(pos_list)` where pos_list = FLOATS, not
   vertices — indices jumped by 9 per tri, scrambling every bucket after its
   first triangle. Fix: `len(pos_list) // 3`.
2. **Missing sampler**: without `samplers`, glTF viewers default to
   CLAMP_TO_EDGE; the N64's wrapping UVs collapsed to edge pixels = no visible
   texture. Added `REPEAT` wrap + NEAREST filtering sampler.
3. **"2049" decal mirrored**: the texture (80461478, 32×16 CI8) is stored
   v-flipped; the left tailfin tris render h-mirrored. Fix: u → −u on the
   left-side decal tris (REPEAT wrap handles negatives). Verified: reads
   "2049" left-to-right.
4. **Body2 dark shell occluding the textured body**: dropped the untextured
   802C4A68 cluster (its vertex colors are encoded normals, lit at runtime)
   — the textured body shell now shows through.
5. **Interior parts (ENGINE/FRAME/SHOCK/TRANS) excluded** from the ship model:
   their vertex "colors" are encoded normals too; they muddied the shell.
   They remain extracted in `rocketzx_carselect_mesh.json` for future work.

**Shipped**: `assets/models/rocket_zx.glb` — 587 tris (195 textured body +
384 cylinder-tire + 4 shadow + 4 misc), 20 materials, embedded PNG textures
with REPEAT/NEAREST sampler. Body red/black with checkered + "2049" decals,
silver canopy, dark cylinder wheels. Verified against emulator car-select
frames side-by-side (`assets/png/renders/cmp_final.png`,
`ship4_front34.png`).
