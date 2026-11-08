# 021 — Car Physics Step: DISCOVERED via Watchpoints

**Date**: this session
**Status**: Milestone — the real per-frame car physics update chain is fully mapped.

## Summary

Using the debug core (`/tmp/m64core-dbg`, `DEBUGGER=1`) with ui-console memory watchpoints,
the game's **real car physics step** has been located and scoped. This is the function the
decomp workstream ports 1:1 to replace the hand-rolled `CarPhysics` in the Mac app.

## Watchpoint recipe (finally working)

Three prior failures had causes, all found:

1. **Memory breakpoints use PHYSICAL addresses.** `r4300_write_aligned_word` masks
   `address &= 0x1ffffffc` before handler dispatch, and breakpoint lookup checks
   `address >> 16` (region). A watchpoint registered at virtual 0x8014A47C never matches a
   store dispatched as physical 0x0014A47C. **Use physical: `bp add 0x14A47C 4 4`.**
2. **SDL audio freezes the game after stops.** ui-console attaches audio-sdl; after a few
   bp stops the game stalls (6–12 blocks compiled in 30 s vs 1830 after state load).
   Fix: `SDL_AUDIODRIVER=dummy` env var. (m64ctl never hit this — it attaches no audio.)
3. **State load timing.** Load `race_state.st` at t=12 s (past title screen), hold A
   (0x80) at t=15 s. One session loaded during boot logos and the game rebooted into OS
   code (register snapshots all showed $ra in 0x8000xxxx–0x8002xxxx OS region).

Working harness: `/tmp/m64ctl/watch_session6.sh` / `watch_session7.sh` / `watch_session8.sh`
(ui-console + debug core, feeder script pipes `bp trig` / `pc` / `regs` / `run` cycles).

Note: after a bp fires, the game advances only ~1 write per `run` command — expected,
since the watched address is written every frame. Collect N samples, look at PCs/$ra.

## The physics update chain (per frame, per car)

```
[frame loop]
  └─ 0x800E4B58  car-list walker (recursive, linked list of car objects; ~2023 instrs)
       └─ 0x800E3724  per-car update (612 instrs)
            ├─ jal 0x800E32CC  pre-physics        (277 instrs)
            ├─ jal 0x800E2A64  THE PHYSICS PIPELINE (7 phases + integrator)
            │    ├─ 0x800CF06C  zero force accumulators + phase A  (193 instrs)
            │    ├─ 0x800E23A4  phase B                            (421 instrs)
            │    ├─ 0x800E1C30  phase C                            (211 instrs)
            │    ├─ 0x800E1AA0  phase D                            ( 99 instrs)
            │    ├─ 0x800E15A0  phase E                            (~419 instrs)
            │    ├─ 0x800E1540  phase F                            (~443 instrs)
            │    ├─ 0x800E114C  phase G                            (696 instrs)
            │    └─ 0x800D0424  INTEGRATOR  pos += vel*dt          (478 instrs)
            │         └─ jal 0x8009E820 ×2 (ground/track query, near track_collision)
            └─ jal 0x800E0B20  post-physics                       (394 instrs)
```

Verified by exec watchpoints: 6/6 samples of $ra at 0x800E2A64 entry = 0x800E37A8
(caller 0x800E3724); $ra at 0x800E3724 entry = 0x800E59CC/0x800E5B4C (inside walker
0x800E4B58). Pipeline variant 0x800D11BC (with quaternion init) exists but never fired
during the race — likely first-frame/spawn path.

**Total decomp scope for the physics step: ~2,960 instructions (~12 KB MIPS).**

## Car struct layout (base 0x8014A250 = gTrackDataB)

Confirmed fields (offsets from struct base):

| Offset | Meaning | Evidence |
|--------|---------|----------|
| +0x0C0–0xEC | force/torque accumulators (12 floats zeroed each frame) | zero-init loop in 0x800CF06C, watchpoint hit at 0x800CF0D4 |
| +0x220 | velocity (3 floats) | `mul.s` by +0x634 then added to position |
| +0x22C | **position (E, U, S)** | integrator stores, watchpoint 0x800D04E4 (0x14A47C) |
| +0x634 | dt scalar (multiplies velocity) | integrator math |
| +0x720–0x72C | orientation quaternion (0,0,0,1 init) | caller 0x800D11BC writes 0,0,0,1.0 |
| +0x730 | quaternion-inited flag (byte 1) | same code |

Car objects are heap-allocated; observed bases during the race: 0x8014A250, 0x8014C270,
0x8014CA78 (linked list walked by 0x800E4B58). `gPlayerCarState1 = 0x80152818` array
(952-byte stride, referenced by 0x800E3754 code: `i*952` computed via sll/subu chain, byte
flag at +0x359).

## Key watchpoint results

| Watched (physical) | Writer PC | Meaning |
|--------------------|-----------|---------|
| 0x14A47C / 0x14A480 | 0x800D04E4 / 0x800D04F8 | integrator stores `pos += vel*dt` (2 comps; 3rd at 0x800D0508) |
| 0x14A33C (=0x8014A250+0xEC) | 0x800CF0D4 | zero-init loop of accumulator slot |
| 0x152818 (gPlayerCarState1) | 0x800E8558 / 0x800E8568 | state array init writes (rare, not per-frame) |
| 0x14DF68 | never fired | old attract-mode address — dead during race |

## Validation (ground truth, win_*.bin dumps)

- Car struct @ 0x8014A250 confirmed live: velLocal = (·, ·, +130 ft/s) —
  local +z = forward, matching car model frame (nose = +z).
- M at +0x2EC is a perfect rotation matrix in every dump (col norms 1.000).
- Actual 30-frame movement = M×velLocal direction, **2.0–2.2× wall-clock**:
  dt = 1/30 at 60 fps → simulation advances 2× real time ("Rush speed feel").
- Integrator store PCs (0x800D04E4/E8/F8) match watchpoint hits at 60 Hz.

## Decomp status

`SFRush2049-decomp/src/car_integrate.c` — 1:1 port of 0x800D0424 with
struct map, helpers (0x8009E820 = mat3×vec3 col-major, 0x8008B424 = 1/|v|,
0x800D03DC = Euler rotation applier with sin@0x80008730/cos@0x800088F0),
and validation notes.

1. **Decompile the integrator 0x800D0424 first** (478 instrs, full disasm at
   `/tmp/integrator_disasm.txt`): pos integration + 2 calls to 0x8009E820 (ground query).
   Validate against RDRAM dumps (before/after positions, dt=1/60).
2. Then phases in call order: 0x800CF06C → 0x800E23A4 → 0x800E1C30 → 0x800E1AA0 →
   0x800E15A0 → 0x800E1540 → 0x800E114C.
3. Identify phase roles by constants (e.g. 0x800CF0E8: f30=0x42200000=40.0,
   f28=0x40400000=3.0, f26=0x40400000, f24=0xC0400000=−3.0, f22=0xC2200000=−40.0 —
   clamp ranges?).
4. Map the car struct fields to our `CarPhysics` and port 1:1.
