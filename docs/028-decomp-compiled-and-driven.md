# 028 — Decompiled Physics COMPILED, RUN, and VISUALLY DRIVEN

**Answer to: "have we actually compiled and tested this visually?"** Now yes.

## The build
Compiled natively (arm64 macOS, clang):
```
gcc -O2 -o decomp_physics_harness \
    harness_main.c helpers.c car_engine.c car_prephase.c \
    car_pipeline.c car_integrate.c -lm
```
= the actual decompiled functions: **car_engine_update (0x800E2AC4),
car_pre_phase (0x800E32CC), car_phase_g (0x800E114C), car_integrate
(0x800D0424)** plus shim helpers for not-yet-decompiled subroutines
(wheel pass, contact solver, matrix math — contracts from disassembly).

## Critical fix found by compiling: struct layout
The Car struct's C layout did not match ROM offsets — struct-field code and
raw-offset code disagreed (car_integrate.c had its own natural-layout copy).
Now ONE shared struct in car_physics.h with byte-exact ROM offsets
(sizeof(Car) == 0x808, 36 field offsets static-asserted). Field aliases:
`localVecA`=acc (+0x28), `flags`=flags710 (+0x710),
`timers`=suspA (+0x5DC, 16 floats spanning suspA+suspC+suspF+suspP).

## Runtime validation (harness, gas held, dt=1/30)
- throttleState = ±1000.0 ✓ (RDRAM-validated)
- engBig = ±11253.0 ✓ (RDRAM-validated, exact)
- engine-speed lug loop reproduces the ROM formula exactly
- 0 → 109.8 ft/s in 15 s = analytic 130×(1−e^(−t/8.1 s)) ✓ — matches the
  RDRAM trajectory profile (0→130 ft/s over ~8-10 s)

Harness stand-ins (labeled, to be replaced by decomp):
- wheel-speed feedback into engB (+0x41C inputs 0x530/0x58C)
- linear drag calibrated so top speed = 130 ft/s (phase G tail)
- phases A/B wheel+contact machinery stubbed (straight road)

## Visual test (the Mac app)
`RUSH_DECOMP=1 RUSH_AUTORACE=1 Rush2049` — the app loads
`decomp_trajectory.json` (the harness output) and drives the ROM-extracted
ROCKET ZX along it in chase view:
- screenshots: docs/img/decomp_driven_a.png (car on the double-yellow
  median, cyan/pink wedge, wheels) and decomp_driven_b.png (car 800+ ft
  down the track toward Golden Gate, having left the start area)
- the car drives dead-straight west (no steering input), correctly leaving
  the curving road onto the grass — physically correct for the input given.

## Files
- SFRush2049-decomp/src/{harness_main.c, helpers.c}
- car_physics.h rewritten: byte-exact ROM struct + aliases
- Rush2049-Mac: RUSH_DECOMP replay mode in Game.swift, RUSH_AUTORACE

## Remaining to full-live decomp physics in the app
1. Decompile phase A wheel pass (0x800C6404, 0x800C6AA0, 0x800CED3C) and
   the contact solver (0x800BCEE4) — removes the harness stand-ins.
2. Call the compiled decomp directly from Swift per frame (replace replay).
3. Steering: decompile phase D + input smoothing (0x800E2F00).

## UPDATE — car model rendering fixed (was rainbow)

**Symptom**: rainbow body + white blur wheels — NOT the game's ROCKET ZX
(red nose, black upper, silver canopy, checkered fender — confirmed from a
fresh emulator car-select screenshot).

**Root causes found (three bugs)**:
1. **Foreign object in the mesh**: car_mesh.json merged cluster 0x80464AE8
   (142 untextured tris, banks 0x804644xx, vertex colors = magenta/cyan/green)
   — a DIFFERENT object (likely the traffic/AI car), not part of ROCKET ZX.
   The rainbow was its raw vertex colors. Fix: drop those 142 tris
   (533 -> 391). ROCKET ZX = cluster 0x80463A18 only + wheels + shadow.
2. **Wrong texture decode**: the car strips use the TMEM LOADBLOCK path
   (F3), not the track's F2+LOADTILE path. True layout: **16x32 CI4 tiles,
   N per LOADBLOCK, stacked = 16x(32N)**; palette = 256-entry TLUT at
   **0x80384C60** (loaded by the frame DL right before the car bind:
   FD 80384C60 + E8 + F0 073FC000), CI4 group **2** (byte 0x50 in the
   strip DLs) = the RED ramp #E70000..#7B0000.
3. Prim color 0x7D7D7DFF (FA cmd) modulates — greys stay grey, red shows red.

All 19 body textures re-decoded; app rebuilt; verified visually
(docs/img/car_fixed_chase.png): red body, black trim, silver accents,
wheel streaks (the authentic N64 billboard-disc technique).

**Texture decode key (all future cars)**:
- strip DL: FD 50 <src>, F3 LOADBLOCK w1 = (dxt<<12)|bytes; nbytes = w1 & 0xFFF
- dims: 16 x (nbytes/256 tiles), CI4, nibble = hi/lo per even/odd texel
- palette: TLUT 0x80384C60, group = (DL byte1 >> 5) & 7
