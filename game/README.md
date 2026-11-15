# gamecore — native C recomp of Rush 2049 game logic

Plan: `docs/040-full-decomp-and-recomp-plan.md` (Part B). This directory is the
"gamecore" layer of B.1: platform-clean C (C11, builds with clang on macOS and
gcc on Linux), one subdirectory per subsystem.

## Layout contract (parallel workstreams depend on this — do not change it)

```
gamecore/
  core/        platform shim: RDRAM mirror, word-swap loader, os* shims, common types
  physics/     car integrator/engine/pipeline/prephase/AI (validated, docs 020-033)
  frontend/    ovl1 menu screens (docs 027, 035-039)
  race/        lap/checkpoint/position/timer/results
  track/       track_render, collision, surface codes
  objects/     animated level objects, UV scroll, water
  audio/       audio engine decomp + ROM bank/sequence decoders
  battle/      battle mode, weapons, ovl2 HUD
  modes/       stunt scoring, ghost/save (controller pak)
  hud/         race HUD + minimap
  input/       controller mapping
  run_all.sh   builds + runs every subsystem's test.sh (owned by core workstream)
```

Each subsystem directory owns:
- `*.c` / `*.h` — decompiled functions. Header comment per function: ROM
  address, size, source (hand / m2c / ghidra), validation artifact.
- `test.sh` — builds and runs that subsystem's validation harnesses; exits 0
  only if every validation passes. Must run from any cwd. Fixtures that are too
  big for the repo are referenced by absolute path and the test SKIPs (exit 0,
  prints `SKIP: <reason>`) if they are missing.
- `fixtures/` — small ground-truth files (de-swapped RDRAM slices, traces).
- `STATUS.md` — table: function | addr | tier (T1/T2/T3) | validation | state.

Stand-ins are labelled `/* STUB: <why> */` and print once at runtime.
Nothing in gamecore may include Swift/AppKit/Metal headers.
