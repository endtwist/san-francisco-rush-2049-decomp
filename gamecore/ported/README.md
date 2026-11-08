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
                           pp_call), pp_registry.c, pp_fallback_stub.c (production),
                           pp_fallback_rom.c + mipsi + oracle.c + survey.c (validation only)
test/cases.txt             GENERATED real call contexts (tools/port/discover.py); ipa_maps.txt
test/test_prod.c           production smoke test
known_failures.txt         oracle FAILs with reasons: NAME (function KFAIL) or NAME@TAG (case lines with xfail=TAG; docs/059 sec. 8)
test.sh                    build + production smoke + oracle over every function (run_all picks it up)
Makefile                   libgamecore_ported.a (production) / oracle / survey / prodcheck
```

Regenerate everything: `tools/port/regen.sh [--discover] [--test]`.
Never edit `gen/`; fix `tools/port/port.py` or add an override.

Not in `libgamecore.a`: `gamecore/Makefile` globs `gamecore/*/*.c` one level
deep and this directory has no top-level `.c`, so the 917 generated files are
built only by this Makefile (`libgamecore_ported.a`) until integration decides
to link them into the game.
