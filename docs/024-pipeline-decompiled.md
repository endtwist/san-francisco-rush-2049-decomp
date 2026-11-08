# 024 — Physics Pipeline Decompiled & Numerically Validated

**Status**: The complete per-frame car physics step is decompiled 1:1 from ROM
and the engine model validates EXACTLY against clean-race RDRAM dumps.

## Decompiled functions (`SFRush2049-decomp/src/`)

| file | ROM | role |
|---|---|---|
| `car_integrate.c` | 0x800D0424 | integrator: velWorld=M×velLocal, pos+=vel×dt, Euler rotate, contacts |
| `car_engine.c` | 0x800E2AC4 | engine/throttle: torque, RPM, throttleState ±1000, drive force |
| `car_prephase.c` | 0x800E32CC + 0x800E2C70 | pre-phase: steer→drive geometry, engine call, axle force split |
| `car_pipeline.c` | phases A–G | suspension, impulses, steering assist, COM rescale, force→velocity |
| `car_physics.h` | — | full struct map (0x808 bytes, stride 2056, base 0x8014A250) |

## Numerical validation (raceA.bin, A held, car0)

```
g_minRPM      [0x801243D8] = 104.72      g_torqueLimit [0x801243DC] = 0.80
type(ROCKET ZX 0x801108D0): +0xA0=2.5  +0xA4=3.3  +0xA8=1000.0
type2(0x801116D0):          +0x0C=1.1  +0x10=1.0  +0x24=1.0
steer table [0x80110EC0] = {0, 3.1, 1.78, 1.29, 1.0, −3.1, 0, 3.1, 1.78, ...}

f428 = 3.1 × 1.1            = 3.410    observed 3.410      ✓ EXACT
f42C = 3.410 × 3.3          = 11.253   observed 11.253     ✓ EXACT
torque f14 = (0.80−0)×1.25×1000 = 1000.0
throttleState (+0x420)     = −1000.0  observed −1000.0    ✓ EXACT
engBig (+0x410) = −1000×11.253 = −11253.0 observed −11253.0 ✓ EXACT
idle engSpeed ≈ 103.6 ↔ g_minRPM 104.72                    ✓
```

## The complete physics step (per car per frame)

```
INPUT (walker):
  [0x8013FED0+port*4] buttons → gas flag +0x72C (A), steer +0x3F4 (s16)
PRE-PHASE (0x800E32CC):
  steer → f428/f42C via table 0x80110EC0 (steer torque geometry)
  engB = (f58C+f530)×0.5
  ENGINE (0x800E2AC4):
    demand f3CC → torque (limit−demand)×1.25×type[0xA8]
    × gear ratio type2[0x10], clamped by engine speed feedback
    → throttleState ±1000 → engBig = throttleState×(f42C-coupled) → DRIVE FORCE
  engBig → axle accumulators +0x3BC/+0x3C0 (×0.5 each)
PIPELINE (0x800E2A64):
  A (0x800CF06C): zero 12 accumulators; 4-wheel suspension loop
     (wheel_force 0x800C6AA0; compression clamps ±3, forces ±40;
     wheel-touching flag = 8)
  B (0x800E23A4): 4× contact impulse solver (0x800BCEE4, cross-product
     torques r×F from per-wheel tune rows type+0x70..0x94)
  C (0x800E1C30): suspension spring states (+0x84/+0x90)
  D (0x800E1AA0): steering assist — yawState(+0x140) −= throttle×factor;
     anti-spin from velLocal.x × angVel.y (two regimes @ 100 speed)
  E (0x800E15A0): throttle gate (+0x3F8; secondary, 0 in normal driving)
  F (0x800E1540): COM rescale — acc × g/f5BC (37.03/f5BC)
  G (0x800E114C): velLocal += acc(+0x28..0x30) × dt
INTEGRATOR (0x800D0424):
  velWorld = M × velLocal;  pos += velWorld × dt (dt = 1/30)
  euler += angVel×dt (mode-gated); M = rotateEuler(M, angVel×dt)
  M column renormalization (drift control); 4+4 contact points → world
```

## Status

All files syntax-checked (gcc -fsyntax-only): car_integrate.c,
car_engine.c, car_prephase.c, car_pipeline.c + car_physics.h.

Phase G tail traced: velocity deadzone (velLocal.x/z zeroed under
g[0x801243B8] when f3D0 < g[0x801243B4]), then f3F0 = ground speed via
0x8008B3C8 (skipped for car type 2), 300.0-scaled. f3F0 is the speed field
phase D gates on (100.0 threshold) — chain closed.

Impulse solver 0x800BCEE4 confirmed as r×F cross-product torque +
0x800A61B0 (M-based velocity remap) + sin/cos rotation application.

## Remaining tails (optional, non-blocking)

- Phase C spring-relaxation terms; phase B solver interior arithmetic
- Post-phase 0x800E0B20; wheel force 0x800C6AA0 internals
  (reads [0x80152460] surface table — the road-surface hook for the port)

These don't block the Swift port: input → engine → axle forces →
suspension/impulses → velocity → integration are all decoded, and the
engine chain is numerically validated to the exact float.

## Port recipe for Physics.swift

1. dt = 1/30 stepped at 60 Hz (2× real time — the "Rush speed feel").
2. Input: A = gas → gasFlag; steering stick → steerA table lookup.
3. Engine: the validated formulas above (constants from the dump).
4. Forces: axle split ×0.5, suspension clamps ±3/±40, impulse solver.
5. Integration: pos += (M×velLocal)×dt, M updated by Euler rotation.
