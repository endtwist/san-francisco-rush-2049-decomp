# 020 — Driven Car: Physics + ROM Car Model + Real Start Line

**Milestone: the ROM-extracted car is DRIVEN by the physics engine from the real
start line, chase-cam view, on the real track.**

State machine flow (already wired): menu (throttle) → carSelect (steer/brake) →
trackSelect (throttle) → race. Keys: W/↑ throttle, S/↓ brake, A/D + ←/→ steer,
Space handbrake, Ctrl boost (Input.swift).

## Changes

### Renderer.swift
- `loadCarMesh()` now builds **local-space** vertices: ROM local
  (lx width, ly height, lz length, nose = +lz) → **physics local**
  (x forward, y left, z up) = `(lz, lx, ly)` / 16.
- `updateCarMeshBuffer(_ car:)` — per-frame transform:
  `world = pos + c0·x + c1·y + c2·z` (same convention as placeholder
  `updateCarBuffer`; CarPhysics: col0 = forward, col2 = up).
- Chase camera (`cameraMode == .chase`): `pos = carPos − fwd·24 + (0,0,10)`,
  `target = carPos + fwd·30 + (0,0,4)`.
- `loadGroundPath()` / `groundHeight(e:s:)` — **ground_path.json** = the RAW
  user-lap path (267 nodes, true road E/U/S; NOT the camera-envelope flythrough
  path). Nearest-node + segment lerp.

### Game.swift
- `startRace()`: spawn at **ROM start line** — (E 1878, S 1864.41, U 533)
  (25 ft behind F1FLAG (1852.66, 1864.41), road surface U=532), yaw 180°
  (facing WEST along the S=1868 elevated causeway).
- `updateRace()`: hard ground clamp `z = groundHeight(E,S) + 1.0` after
  physicsStep (v1: flat-follow; kills −z velocity).

## Verification

- Race started via synthetic keystrokes (osascript `keystroke "w"` etc.).
- Spawn: car at start gantry (poles beside it = F1FLAG gantry), on the
  **elevated causeway** over the Marina (Palace of Fine Arts + lagoon below —
  the "floating high" impression is correct: the start straight IS an elevated
  highway). `/tmp/rush_race1.png`.
- Driving: W held → car accelerates west; chase cam follows; wheels read as
  thin vertical discs from behind, translucent shadow quad under car
  (`/tmp/rush_race2/3.png`).
- Off-road: car drove ~1500 ft west, off the causeway end (road curves south
  onto J; no steering input), hovering over the bay at the clamped height —
  expected v1 behavior (ground model has no road-bounds).

## Known gaps (next)

1. **Road-bounds ground**: groundHeight returns nearest-node U anywhere —
   off-road should fall to terrain/bay level. Needs lateral distance test
   (roadWidth from master grid = 20 ft) + a real "surface code" (dirt/grass/
   water grip) — maps to decomp `track_collision` (0x8009DC50).
2. **Slope physics**: hard clamp keeps car level on hills; proper = gravity
   along path normal, suspension travel (decomp `track_geometry_process`).
3. **Bay water**: demo green checkerboard plane (z=−2) replaces the bay.
4. AI cars (`0x804859C0`+`0x80486D88`), coins (`0x80353980`/`0x80353A40` ×5).
5. Camera mode should return to flythrough on results/pause.
