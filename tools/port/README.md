# tools/port — matched-C -> gamecore port pipeline (docs/058)

One command: `./regen.sh [--discover] [--test] [--all]`.

port.py 1.1 resolves what used to need a link map from the retail machine code
itself (`port.rom_refs`: every lui/lo address a function forms): ambiguous
string literals take the copy the function's own code addresses; static
locals come from `data/linkaddrs.txt` and must appear in those addresses.
Also: `D_XXXXXXXX_alias` symbols, `if (0)` blocks dropped, IDO `#pragma
intrinsic (strcpy)` as an inline byte copy, struct parameters by value
(o32 argument words rebuilt in the shadow frame).

| file | role |
|---|---|
| `functable.py` | game-image function table from the decomp blob asm + lock + inventory subsystem -> `data/functable.json` |
| `port.py` | the transform (IDO C89 -> host C on the RDRAM mirror); `GEN_MAJOR/GEN_MINOR` + its own sha are stamped into every generated file |
| `gen_all.py` | runs `port.py` over every matched function -> `gamecore/ported/gen/` (+ registry, sources.mk, manifest, groups); honours `gamecore/ported/overrides/` |
| `discover.py` | real call contexts (mipsi survey over every full RDRAM dump) -> `game/tests/oracle/test/cases.txt` |
| `status.py` | `game/tests/oracle/STATUS.md` |
| `mutate.py` | mutation testing of the oracle for named functions |
| `new_override.py` | fork a generated function into `gamecore/ported/overrides/` |
| `mdis.py` | tiny MIPS decoder over the race_t1 fixture (reading IPA register params by eye for argmaps) |
| `data/argmaps.txt` | IPA register-parameter maps (oracle capture + ROM-callee calls). `NAME args=MAP` for every capture of NAME and for the ROM fallback when a port calls NAME; `NAME@PARENT args=MAP` for captures under one parent only. NAME may be an unmatched `func_XXXXXXXX`. After editing: `discover.py --remap` (rewrites only `args=` in test/cases.txt + test/ipa_maps.txt, no survey) |
| `data/linkaddrs.txt` | link addresses of function-local statics (`FUNC.LOCAL 0xADDR`); port.py verifies each against the function's own retail code |
| `data/holdback.txt` | transformed functions kept out of registry/build (`NAME reason`), e.g. while a non-owned test depends on them being unported |
| `data/cases_direct.txt` | port-workstream direct oracle cases, appended to test/cases.txt by discover.py |

Read-only inputs: `SFRush2049-decomp/` (never written, never built),
`tools/plan/inventory/functions.csv`. Scratch: `$PP_SCRATCH`
(default `$TMPDIR/game-build/port`).

## Gate tools (docs/059-oracle-gate.md)

| tool | what |
|---|---|
| `fninfo.py` | `data/fninfo.tsv`: ROM extent of every function (oracle `-z`: caller-frame replication, static stores/calls, ROM coverage) |
| `capmaps.py` | `game/tests/oracle/test/capture_maps.txt`: all IPA capture maps by address (oracle `-A`) |
| `gather_cases.py` | merges every gating case source (test/cases.txt, test/cases_gate*.txt, coverage/*/cases*.txt), SKIP counts, shards |
| `report.py` | the project-wide evidence table (wave 1 + wave 2), levels V1–V3, `--w2-status` |
| `mutgate.py` | executed-line mutation over every VALIDATED function (`test.sh --mutation`) |
| `discrim.py` | discriminating contexts (poison / read / arg perturbations of real states) -> test/cases_gate.txt |
| `w2_evidence.sh` | relinks a wave-2 batch with the shared oracle driver and gates its cases (called by the batch test.sh) |

## Merge / production tools (docs/071-merge.md)

| tool | what |
|---|---|
| `merge.py` | the ONE production registry: wave 1 + every wave-2 batch's `list-ports` set, one entry per ROM address; keeps out wave-2 KFAIL/FAIL/UNTESTED and `data/holdback.txt`; fails on address/symbol collisions not resolved in `data/merge_policy.txt`. Run by `game/runtime/Makefile` (`$BUILD/merge/`) |
| `regcheck.py` | static half of `make -C gamecore/ported regcheck`: call-site signatures / return classes vs the dispatch target, IPA register-map conflicts across lanes; `data/regcheck_allow.txt` = open baseline (stale lines fail too); `--baseline` rewrites it |
| `xcheck_w2.sh` | hand-vs-ROM `-x` cross-check of the wave-2 functions a hand adapter shadows (called by wave2 loop/ui/vehicle test.sh) |
| `stubs.py` | production stub inventory -> `game/tests/oracle/STUBS.md` (static reach + `test/stubscan` on every real dump; roots in `data/stub_roots.txt`); run via `game/tests/oracle/stubs.sh` |

## Integration tools (docs/073-integration.md)

| tool | what |
|---|---|
| `mutarchive.py` | durable mutation evidence: `data/mutation/<part>.json` (each entry stamped with its port source sha256); run by `mutgate.py` / `mutgate_w2.py`; `report.py` counts an archived entry only while the source sha matches, so `run_all.sh` alone reproduces the V3 count |
| `data/varargs.txt` | vararg ROM functions (0x800B4360, 0x800BE9E8): regcheck accepts extra arguments after the fixed signature |
| `merge.py` wave-2 overrides | `gamecore/ported/overrides/wave2/<batch>/<file>.c` replaces the batch's file in production; validated by `game/tests/oracle/test/w2ovr.sh` |
