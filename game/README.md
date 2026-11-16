# game — the updated version of the Rush 2049 recomp

The updated version (docs/121). It started as a copy of the frozen reference `gamecore/` (tag `reference-v1`,
docs/129) and is organised by subsystem since phase 1 step 1 (docs/133): platform-clean C (C11 / gnu11,
clang on macOS, gcc on Linux), one directory per subsystem of the game.

## Layout (docs/133)

```
game/
  <subsystem>/   the game's code by subsystem: the hand-written sources (built into libgamecore.a, lib.mk),
                 the ported functions (one per file, built into libgamecore_ported.a, runtime/ports.mk),
                 the hand-adapter lane of the subsystem (<key>_adapters.c/.mk), its test.sh, test/, fixtures/
                 ai audio (audio/musyx: the MusyX library) battle boot camera cars crash debugmenu frontend hud
                 inflate input libc libultra math memory modes objects physics race render save track unlocks
  <subsystem>/unshipped/   ported functions production does not run (validation-only; audio/musyx, memory)
  core/          platform shim: RDRAM mirror, word-swap loader, os* shims, common types
  runtime/       the port runtime (pp_rt.h, pp_registry.c, call machinery, mipsi, the oracle driver), the host
                 shims, and the production port library's Makefile and checked-in build lists:
                 ports.mk, registry_prod.c, manifest.tsv, merge.log, hand_discovered.c
  tests/oracle/            the wave-1 port oracle suite (test drivers, case files, coverage captures)
  tests/oracle_<batch>/    the batch port oracle suites (loop, musyx, ui, vehicle, world)
  lib.mk         the sources of libgamecore.a
  run_all.sh     builds + runs every suite (SUITES in the script)
```

Each subsystem directory with hand-written code owns:
- `*.c` / `*.h` — decompiled functions. Header comment per function: ROM
  address, size, source (hand / m2c / ghidra), validation artifact.
- `test.sh` — builds and runs that subsystem's validation harnesses; exits 0
  only if every validation passes. Must run from any cwd. Fixtures that are too
  big for the repo are referenced by absolute path and the test SKIPs (exit 0,
  prints `SKIP: <reason>`) if they are missing.
- `fixtures/` — small ground-truth files (de-swapped RDRAM slices, traces).
- `STATUS.md` — table: function | addr | tier (T1/T2/T3) | validation | state.

Stand-ins are labelled `/* STUB: <why> */` and print once at runtime.
Nothing in game/ may include Swift/AppKit/Metal headers.
