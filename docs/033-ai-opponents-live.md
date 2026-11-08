# 033 — AI Opponents Live in the Mac App

## What works now (`RUSH_AI=1 RUSH_AUTORACE=1 [RUSH_DECOMP=1]`)
**7 AI opponents race the player on Track 1**, driven by the ROM's own data
and control law (doc 032):

- **Routes**: the 4 racing lines extracted from live RDRAM
  (`SFRush2049-decomp/data/ai_routes_track1.json` → app resource
  `ai_routes_track1.json`) — ~650 nodes each, s16 E/U/S feet +
  per-node target speed. Opponents rotate routes 0-3 with the ROM
  difficulty table {0.8, 1.0, 1.25, 1.5}.
- **Throttle**: the decompiled integral speed controller, now CORRECT:
  gasFlag = **intB (0x80153F68[ai]) clamped [0,1]** — the first port
  wrongly output intA (0x80153F48, the overshoot side-accumulator),
  which pinned gas at 0. Re-reading the disasm tail
  (0x800E5234-0x800E52C0) fixed it: intB += err×0.183; clamp; output.
- **Motion**: ROM dt = 1/30 fixed step; speed model calibrated to the
  RDRAM AI world speeds (~234 ft/s per 0.5 s trajectory steps,
  terminal ≈ 267 ft/s at gas = 1 vs want = 264).
- **Rendering**: per-AI-car MTLBuffers (8 prebuilt in loadCarMesh),
  per-frame transform (heading = atan2(dS, dE) in the world E/S plane,
  +1 ft ride height), drawn through the same texture groups as the player.

## Verified
- `[ai0]` trace: node 638 → 274+, speed 0 → 262 ft/s, positions on
  the route (E 1693→4675, S ~1180, U ~500-576).
- Screenshots `assets/png/renders/ai_opponents_race{,2}.png`: 5
  opponents visible ahead at the start (others just out of frame),
  player's red rocket in chase view.

## Debug notes (heading frame)
First attempt was invisible: heading computed in the E/**U** plane
(elevation leaked into yaw). Correct: direction of travel φ =
atan2(ΔS, ΔE); nose c2 = (cosφ, sinφ, 0), width c0 = (−sinφ, cosφ, 0),
up c1 = (0,0,1). World = (x=E, y=S, z=U).

## Thruster fix ported to the app (follow-up)
The GLB's mirrored-repeat fix (doc 031) was missing from the app's own
car render — the app sampler was plain REPEAT, so both thruster textures
(80461670 housing u 0..2, 80461118 nozzle) rendered as split/repeated
halves. Fixed the same way: a `mirrorRepeat` S-wrap sampler selected per
texture group (`mirroredWrapTextures`) in both `renderCarMesh` and
`renderAICarMesh` (player + all AI cars). Verified: rear now shows one
coherent circular orange nozzle with intact rim.

## Also fixed: AI cars rendered as burnt husks
First AI render used the WRONG local-axis convention: the app's car-local
frame is **(x = nose, y = width, z = up)** (proven by the player's start
orientation col0=(-1,0,0)/col1=(0,-1,0)/col2=(0,0,1)), not
(x=width, y=height, z=nose). The bad transform put the length axis on
the height column — cars rendered lying sideways with scrambled normals
= charred-wreck look (the game's real crash state is a separate ROM
system, car+0x7E0/flags — to decompile later). Correct columns:
c0=(cosφ,sinφ,0), c1=(−sinφ,cosφ,0), c2=(0,0,1).

## Still labeled stand-ins (for the next decomp pass)
- AI engine model: linear accel/drag calibrated to RDRAM speeds (the
  real engine force path = phases A/B of the physics pipeline).
- AI steering: route-following lerp (the ROM's 0x800E398C + atan2
  steering law is disassembled, not yet ported).
- AI collision avoidance: flags 3/5 on route nodes (jump/overtake)
  decoded but unused.
- Race logic (laps/positions): `AICar.rankMetric` = distance;
  the ROM's car+0x7E0 mode + lap tracking still to decompile.
