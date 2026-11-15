# gamecore/ported — mechanically ported matched C

Every byte-matched game-image function of `SFRush2049-decomp` that the
transform can handle (917 of 929), translated by `tools/port/port.py` into
host C that runs on the gamecore RDRAM mirror, plus the dispatch registry,
runtime, and a ROM-vs-port oracle. Doc: `docs/058-matched-c-port.md`.
Status/groups: `STATUS.md` (generated).

```
gen/<subsystem>/<name>.c   GENERATED, one per function (ROM addr, size, source, generator in the header);
                           + group CONTEXT functions listed in tools/port/data/context_ports.txt (NOT byte-matched,
                           oracle evidence only; docs/059 sec. 13)
gen/registry.c             GENERATED pp_call dispatch table (sorted by ROM address)
gen/sources.mk             GENERATED build list (generated files minus overridden + overrides)
gen/manifest.json          GENERATED per-function status; gen/groups.txt subsystem counts
overrides/<name>.c         hand fixes; replace the generated body (overrides/README.md)
hand/hand_adapters.c       PPArg adapters for hand-written gamecore ports (hand ports stay primary);
                           every hand/<key>_adapters.c is auto-discovered (hand_<key>_register(), docs/059 sec. 12)
rt/                        runtime: pp_rt.h (mirror accessors on core's gc_rdram, shadow stack,
                           pp_call), pp_registry.c, pp_fallback_stub.c (production, counting),
                           pp_fallback_rom.c + mipsi + oracle.c + survey.c (validation only)
STUBS.md                   GENERATED production stub inventory (stubs.sh; docs/071 sec. 6)
stubs.sh                   rebuilds STUBS.md: tools/port/stubs.py over every real dump
test/cases.txt             GENERATED real call contexts (tools/port/discover.py); ipa_maps.txt
test/test_prod.c           production smoke test
test/regcheck.c            registry conflict check (+ tools/port/regcheck.py; docs/071 sec. 4)
test/stubscan.c            production stub inventory driver (docs/071 sec. 6)
known_failures.txt         oracle FAILs with reasons: NAME (function KFAIL) or NAME@TAG (case lines with xfail=TAG; docs/059 sec. 8)
test.sh                    build + production smoke + oracle over every function (run_all picks it up)
Makefile                   libgamecore_ported.a (production) / oracle / survey / prodcheck / regcheck / stubscan
```

Regenerate everything: `tools/port/regen.sh [--discover] [--test]`.
Never edit `gen/`; fix `tools/port/port.py` or add an override.

## Production = ONE merged registry (docs/071)

`make lib` builds `libgamecore_ported.a`, THE production library: the merged
registry of `tools/port/merge.py` (wave 1 `gen/` + `overrides/` and every
wave-2 batch's `lib` set, one entry per ROM address, wave-2 functions without
oracle evidence or known wrong kept out, `tools/port/data/holdback.txt`
honoured), every hand adapter lane (`pp_rt_init()` / the first `pp_call` run
`pp_hand_install()`, hand > registry > shim > loud stub), the hand-port
sources the adapters need, the host shims and the counting loud stub.
Consumers link it with `core/core.c`, `core/os_shim.c` and the physics shim
deps (`physics/helpers.c`, `pa_flag_reset.c`, `pa_input_smooth.c`,
`pa_pre_sub.c`, `physics_host.c`). Checks: `make prodcheck`, `make regcheck`;
stub inventory: `sh stubs.sh`.

Not in `libgamecore.a`: `gamecore/Makefile` globs `gamecore/*/*.c` one level
deep and this directory has no top-level `.c`.
