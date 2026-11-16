# gamecore/wave2/ui — wave-2 batch `ui` (behavioural-identity ports)

52 game functions (frontend / modes / input / hud / battle seeds; worklist
`tools/port2/batches/ui.txt`) that never byte-matched. Bar (docs/040 A.2/B.4,
docs/041 sec 4): a C body is accepted when the ROM-vs-C oracle shows identical
8 MB RDRAM + return value against the ROM machine code on every real state that
reaches the function. Status per function: `STATUS.md` (generated).

## Layout

| path | what |
|---|---|
| `gen/<name>.c` | VALIDATED implementations (oracle PASS, interface + structure checks). Built into `libgamecore_w2ui.a`. Written by `tools/port2/ui/choose.py`; do not edit. |
| `gen/registry.c` | `pp_registry` of the validated functions (production dispatch table) |
| `overrides/<name>.c` | HAND decompilations / fixes (header says what was wrong vs the ROM). Always tried as variant `vo`. |
| `unvalidated/<name>.c` | best candidate of every FAIL / UNTESTED / REJECTED / VACUOUS / UNTESTABLE function (oracle only, never production) + `registry_all.c` |
| `support/oracle_w2.c` | copy of the wave-1 oracle (`gamecore/ported/rt/oracle.c`) + `entry` case lines (emulator-captured function-entry states) |
| `support/hand_none.c` | no hand-port adapters in this batch |
| `test/cases.txt` | GENERATED oracle cases (see `test/README.md`) |
| `test/ipa_maps_ui.txt` | register maps of IPA ROM callees our C calls |
| `test/cases_direct.txt` | hand-written direct cases; `SYNTH` lines = hand-chosen arguments on real RDRAM for functions no capture reaches (evidence only: such a function is `SYNTH-PASS`, never production) |
| `test/mutation.json` | executed-line mutation results (`tools/port2/ui/mutate.py`), read by `status.py` |
| `known_failures.txt` | GENERATED: candidates that diverge, with diagnosis + first divergence |
| `test.sh` | build production lib (no mipsi) + oracle; every validated function must PASS |

The wave-1 runtime (`gamecore/ported/rt`: `pp_rt.h`, `pp_registry.c`,
`pp_fallback_rom.c`, `pp_fallback_stub.c`, `mipsi.c`) is used read-only and
compiled into this directory's build (`$GC_BUILD_DIR/wave2-ui/build`).

## Pipeline (tools/port2/ui/)

1. `gen.py` — every candidate source of each function (triage.json +
   `extra_candidates.txt`, incl. `wrap/` composites built by `wrap.py`) is staged
   exactly like `tools/port2/triage.py` and transformed by the unmodified
   `tools/port/port.py` in two flavours (`slice`: other bodies -> prototypes, so
   stand-in callees dispatch to the ROM; `whole`). Distinct outputs become
   variants `v0..`; `overrides/<name>.c` is variant `vo`.
2. `discover.py` — contexts: zero-arg mipsi survey over every full 8 MB dump
   (repo fixtures + /tmp/m64ctl) -> `capture` lines (real calls; `args=` maps for
   IPA register params from `argmaps.txt`); `direct` zero-arg calls of functions
   the ROM arity check shows read no argument register; `entry` lines for real
   function-entry captures of the capture emulator (`emu/`, /tmp/m64-w2-ui).
3. `vtest.py` — ONE oracle binary with every variant registered (`name~tag`),
   all cases replicated per variant.
4. `choose.py` — accept a variant only if PASS **and** its return class matches
   what ROM callers read (`mipsdis.ret_used`), it takes at least as many
   parameters as the ROM reads argument registers (`mipsdis.live_args`), it calls
   every ROM callee the ROM function calls (truncated drafts are rejected;
   compiler runtime helpers exempt), and the ROM changed memory on at least one
   context (else VACUOUS). Writes `gen/`, `unvalidated/`, registries.
5. `mutate.py` — executed-line mutation testing (clang coverage of the captured
   contexts; mutants only on executed lines; timeout = killed).
6. `status.py` — `STATUS.md` + `known_failures.txt`.

Hand-decompilation loop: `fork.py NAME TAG "why"` -> edit
`overrides/NAME.c` against `mipsdis.py NAME` -> `iter.sh NAME` (and
`dbg.sh NAME~vo DUMP PARENT|direct|entry ...` for the first diverging call and
every differing byte).

Full regeneration: `wrap.py; gen.py; discover.py; vtest.py; choose.py;`
`gamecore/wave2/ui/test.sh; mutate.py; status.py`.

## Capture emulator (tools/port2/ui/emu, runtime in /tmp/m64-w2-ui)

`build.sh` copies the debugger-enabled mupen64plus core into /tmp/m64-w2-ui
and builds `w2cap` (breakpoint at each target entry -> 8 MB RDRAM + full
register file; `e` targets keep only activations that change RDRAM before
returning), a scripted input plugin and a headless video plugin;
`run_session.sh SESSION FRAMES [TARGETS]` replays `sessions/SESSION.input`.
`W2_LOAD_STATE=FILE` starts the session from a savestate (`states.sh` copies the
battle / stunt / race savestates other workstreams captured into
/tmp/m64-w2-ui/states). `queue.sh` / `queue2.sh` / `queue3.sh` run the sessions used here one
after another (one emulator instance at a time): idle, menus, race, pause (camera
buttons + pause menu in a race), effect, battle (battle_start.st), stunt and stunt2
(st_stunt_start.st; stunt3 answers the post-run overlays up to the results screen), dense. Captures are
NOT checked in (like /tmp/m64ctl dumps, their case lines are skipped when absent).
