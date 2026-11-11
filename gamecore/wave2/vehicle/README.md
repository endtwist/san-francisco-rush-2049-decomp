# gamecore/wave2/vehicle — wave-2 behavioural-identity ports (vehicle batch)

Batch `tools/port2/batches/vehicle.txt` (62 non-byte-matched game functions:
physics, ai, camera, race, track + call-graph neighbours). Bar (docs/040
A.2/B.4, docs/041 sec 4): a C body is accepted only when the ROM-vs-C oracle
shows identical 8 MB RDRAM + return value on real RDRAM states. Byte-matching
compilation is NOT required, so non-matching drafts, earlier attempts and hand
decompilations are all candidates. Per-function results: `STATUS.md`.

```
gen/<name>.c          GENERATED: the oracle-chosen candidate, transformed by
                      tools/port/port.py (wave 1, used read-only as a library)
gen/registry.c        GENERATED pp_call registry of these ports (sorted by addr)
gen/sources.mk        GENERATED build list
overrides/<name>.c    host-C hand fixes (replace gen/<name>.c in the build and the
                      registry: tools/port2/vehicle/assemble.py). One so far:
                      entity_physics_update (the 0x8038A408 overlay call's second
                      argument, docs/073 sec. 13). Hand decompilations live as IDO-style
                      C in tools/port2/vehicle/hand/ and go through the same transform
test/cases_designed.txt  hand-designed lines (shared-driver evidence step of test.sh)
mutation.json         executed-line mutation results (copy of the build-dir file, status.py)
rt/w2_oracle.c        oracle: copy of gamecore/ported/rt/oracle.c + OS-stub case
                      modes (capos/diros), VACUOUS verdict, W2_DIFF/W2_TRACE/W2_PEEK
                      debug output, stack slots 0..3 replicated for IPA stack params,
                      `entry`/`entryos` case modes (emulator entry captures)
rt/w2_hand_none.c     empty hand-adapter table (no hand ports of these functions)
argmaps.txt           IPA register/stack parameter maps (on top of the wave-1 ones)
test/cases.txt        GENERATED real contexts (tools/port2/vehicle/discover.py + entries.py:
                      `entryos` lines = emulator captures at REAL function entries, RDRAM +
                      register file, under /tmp/m64-w2-vehicle/cap (${W2CAP}); skipped if missing)
test/direct_spec.txt  direct-call specs (expanded over every dump into cases.txt)
test/os_stubs.txt     libultra entry points stubbed (return 0) in capos/diros cases
test/ipa_maps.txt     GENERATED wave-1 ipa_maps.txt + argmaps.txt
known_failures.txt    oracle FAILs with reasons (do not gate)
selection.json        GENERATED verdict of every candidate of every function
Makefile, test.sh     build + oracle (test.sh exits nonzero on an unlisted FAIL)
```

The runtime (`pp_rt.h`, `pp_registry.c`, `pp_fallback_rom.c`, `mipsi.c`) is
compiled read-only from `gamecore/ported/rt`. The production objects
(`libgamecore_w2_vehicle.a`) contain no mipsi symbols (test.sh checks).

Pipeline (scripts in `tools/port2/vehicle/`):

```
emu/build.sh; emu/run_session.sh SESSION FRAMES [TARGETS]
                                private capture emulator (copy of the wave-2 ui w2cap, fixed) in
                                /tmp/m64-w2-vehicle: sessions race / pause / long (sessions/*.input,*.targets)
discover.py --budget 40000000   contexts: plain survey + deep survey (OS stubs) over every dump,
                                then entries.py (emulator entry captures -> entryos cases)
gen.py [NAME..]                 transform every candidate (triage.json + extra attempt files + hand/)
choose.py [NAME..]              one selection oracle with every candidate; pick the PASSing one
                                (hand > draft > provisional > attempt), write gen/, run assemble.py
test.sh                         final oracle (gamecore/wave2/vehicle/test.sh)
mutate.py [NAME..]              executed-line mutation kill rate -> $GC_BUILD_DIR/wave2-vehicle/mutation.json
status.py                       STATUS.md
helpers: mdis2.py (capstone disassembly with constants/symbols), livein.py (entry live-in
registers = IPA parameters), callsites.py, callers.py, dbg.sh (byte diffs of one function)
```

`gamecore/run_all.sh` globs `gamecore/*/test.sh` (one level), so this test is
picked up only once `gamecore/wave2/test.sh` exists to run `gamecore/wave2/*/test.sh`
(outside this batch's owned paths; see STATUS.md / the wave-2 report).
