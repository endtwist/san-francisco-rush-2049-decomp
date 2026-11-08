# 031 — Thruster Nozzle Fix: Authored UVs + Game Wrap Modes

## Outcome
`assets/models/rocket_zx.glb` (v4) — the rear thruster bay now renders as the
game designed it: a single circular orange-glowing nozzle centered in the bay,
dark curved rim caps on the outer flanks, taillights and bumper vents intact.
**Zero manual UV surgery on the nozzles** — the fix is the game's own
authored UVs plus the wrap mode the game itself used.

## Root cause
The rear thruster housing uses TWO textures that the game renders with
**MIRRORED_REPEAT** (mirrored u-wrap), not plain REPEAT:

- **80461670** (32×64, rear housing walls): u ramps 0→2 across the bay
  (x = +40 → −40), mirror point at u = 1.0 exactly.
- **80461118** (16×32, nozzle): u ramps ≈0.07→1.82 across the bay
  (x = −13 → +13), mirror point at u ≈ 1.0 (the tile seam), which lands at
  the bay's vertical center.

With plain REPEAT the bay shows offset/duplicated halves ("split down the
middle, repeated, third sliver"). With mirrored wrap the ramp folds at the
center: the outer edges sample the curved cap region (u ≈ 0.07 / 0.18),
the center hits the tile seam (the flat cut), and the two halves form one
coherent circular nozzle — matching the emulator frame-for-frame.

## The debugging path (and its lesson)
The nozzle texture's mirror point (u ≈ 0.48–1.0 in various attempts) is NOT
at an integer, so a per-texture sampler alone seemed insufficient and several
manual UV-flip variants were tried (ship6–ship10: flip left, shift half
tile, swap inner/outer quads). Each was "annoyingly close" — pieces correct
but swapped or facing wrong — because the ramp's mirror point sits at the tile
seam, which plain per-side flips can reconstruct only approximately.

**The correct fix is nothing at all**: keep the game's authored UVs (ship5)
and declare `wrapS = MIRRORED_REPEAT` (glTF sampler) on both textures.
The game authored those UVs *for its own hardware mirror wrap*; reproducing
the wrap mode reproduces the art. Manual UV math was re-deriving —
imperfectly — what the sampler does exactly.

Also fixed en route: `build_glb_any.py` silently dropped the `samplers` array
(sampler support had lived only in a lost inline build script), so every rebuild
from ship7 onward had lost 80461670's mirror too. Samplers are now permanent
in the builder:

```
samplers: [ REPEAT/REPEAT/nearest,              # 0
            MIRRORED_REPEAT(S)/REPEAT/nearest ] # 1
80461670 -> sampler 1
80461118 -> sampler 1
all other textures -> sampler 0
```

## Retained manual fixes (validated, unrelated to wrap)
- **"2049" tailfin decal (80461478)**: left-side tris u → −u (text reads
  correctly; verified against emulator). Left-side du/dx = +21 vs right-side
  −33 confirms the flip is present in the final mesh.
- **Hub fill**: 168 hub-cone triangles silvered on the outer wheel half
  (the "donut" tires fix).

## Final state
- Mesh: `car_mesh_ship5.json` = game UVs + decal flip + hub silvering.
- GLB: 92.3 KB, 587 tris, 20 materials, 2 samplers.
- Verification render: `assets/png/renders/rocket_zx_rear_final.png`
  (single circular nozzle, curved rim at flanks, taillights, spoiler, vents).

## Key lesson (added to methodology)
When extracted UVs "look wrong" in a new renderer, check the SOURCE wrap
mode before editing UVs. The N64 game authored u-ramps > 1 tile for hardware
mirrored repeat; a glTF `MIRRORED_REPEAT` sampler is the exact equivalent.
Every texture whose UV span exceeds 1 tile is a candidate: verify against an
emulator frame, then set the sampler — don't flip coordinates by hand.
