# 022 — Integrator Decompiled & Validated (1:1 from ROM)

**Status**: First fully-validated decomp of the real car physics. The decomp
rule ("every decompiled function validated against ground truth") is now a
working loop: watchpoints → disasm → C port → RDRAM-dump validation.

## What was done

1. **Watchpoint mechanism fixed** (3 failure causes found):
   - memory bps need **physical** addresses (`0x14A47C`, not `0x8014A47C`) —
     `r4300_write_aligned_word` masks to physical before handler dispatch;
   - ui-console + audio-sdl **freezes the game after bp stops** — run with
     `SDL_AUDIODRIVER=dummy`;
   - state load must happen at t=12 s (past title), A held from t=15 s.
2. **Physics chain mapped** (exec-bp $ra sampling, 6/6 consistent):
   `0x800E4B58` walker → `0x800E3724` per-car → `0x800E2A64` pipeline
   (7 phases) → `0x800D0424` integrator. Car objects heap-allocated
   (0x8014A250, 0x8014C270, 0x8014CA78), walked as a linked list.
3. **Integrator decompiled 1:1** → `SFRush2049-decomp/src/car_integrate.c`:
   - `prevPos = pos`
   - `velWorld = M × velLocal` (mat3×vec3, col-major, 0x8009E820)
   - `pos += velWorld × dt`
   - `euler += angVelLocal × dt` (mode-gated on `[gTrackDataA] == 4`),
     `M = rotateEuler(M, angVelLocal × dt)` (0x800D03DC → per-axis
     rotations, sin @ 0x80008730, cos @ 0x800088F0)
   - column renormalization of M (drift control), flag-gated
   - velocity re-map (0x800A61B0)
   - 16-timer clamp + position correction branch
   - 2× 4-element contact arrays → world space (`M × local + pos`)
4. **Validated against RDRAM dumps** (win_*.bin):
   - velLocal z ≈ +130 ft/s mid-race → local +z = forward = car-model frame ✓
   - M column norms = 1.000 (true rotation matrix) in every dump ✓
   - actual 30-frame movement = M×velLocal direction ✓,
     **magnitude = 2.0–2.2× wall-clock** → dt = 1/30 @ 60 fps: the game
     simulates 2× real time. This IS the "Rush speed feel". Our Swift port
     must replicate dt=1/30 at 60 Hz stepping (or the equivalent doubled
     step) to feel identical.

## Car struct map (base 0x8014A250)

| offset | type | meaning |
|--------|------|---------|
| +0x028 | Vec3 | localVecA |
| +0x040 | Vec3 | **velLocal** (body frame) |
| +0x04C | Vec3 | **angVelLocal** (Euler rates, body frame) |
| +0x0F4 | Vec3[4] | contactsLocal set 2 |
| +0x214 | Vec3 | worldVecA |
| +0x220 | Vec3 | **velWorld** = M×velLocal |
| +0x22C | Vec3 | **pos** (E, U, S) |
| +0x238 | Vec3 | prevPos |
| +0x244 | Vec3[4] | contactsWorld1 |
| +0x274 | Vec3[4] | contactsWorld2 |
| +0x2E0 | Vec3 | euler |
| +0x2EC | f32[9] | **M** orientation (col-major 3×3) |
| +0x5DC | f32[16] | timers |
| +0x634 | f32 | **dt = 1/30** |
| +0x710 | u32 | flags (& 0x3FF) |
| +0x720 | Quat | orientation quaternion (spawn path) |

## Pipeline phases (to decompile next, in call order)

| # | addr | instrs | notes |
|---|------|--------|-------|
| A | 0x800CF06C | 193 | zero 12 accumulators (+0xC0..0xEC); constants ±40, ±3 (clamps) |
| B | 0x800E23A4 | 421 | calls 0x800BCEE4 ×2 |
| C | 0x800E1C30 | 211 | uses +0x84/+0x90 (suspension geometry?) |
| D | 0x800E1AA0 | 99 | reads quaternion +0x720; const 100.0 |
| E | 0x800E15A0 | ~419 | |
| F | 0x800E1540 | ~443 | |
| G | 0x800E114C | 696 | largest phase |
| — | 0x800D0424 | 478 | **DONE — integrator** |

Helpers already understood: 0x8009E820 (mat3×vec3), 0x8008B424 (1/|v|),
0x800D03DC (Euler rotate M), 0x800CF290 (flag reset), 0x800C6404,
0x800C6AA0, 0x800BCEE4 (phase B callee).

## How to run the watchpoint harness

```bash
/tmp/m64ctl/watch_session6.sh   # write watch: 0x14A47C + regs samples
/tmp/m64ctl/watch_session7.sh   # exec bp on pipeline fns → $ra = caller
```
(ui-console + /tmp/m64core-dbg debug core; SDL_AUDIODRIVER=dummy mandatory.)

## Next session

1. Decompile phases A–G in call order (validate each: force fields written,
   constants vs RDRAM values).
2. Find the INPUT path (steering/gas entering the car struct) — needed to
   drive the ported physics.
3. Port `car_integrate` + phases into `Physics.swift` behind a flag,
   replace hand-rolled integration; A/B test against hand-rolled feel.
4. The 2× time-scale discovery must be part of the port (dt=1/30).
