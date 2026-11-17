# tools/port2/world — wave-2 `world` batch tooling

Outputs go to `gamecore/wave2/world/` (see its README) and `$GC_BUILD_DIR/wave2-world`
(default `$TMPDIR/game-build/wave2-world`). Read-only inputs: SFRush2049-decomp/,
tools/port/port.py + tools/port2/triage.py (imported as libraries, never modified),
game/runtime/ (oracle runtime), the RDRAM dumps (in-repo fixtures, /tmp/m64ctl).

| step | command | writes |
|---|---|---|
| contexts | `survey.py [--budget N]` (mipsi survey of every game function as a zero-arg parent on every dump) / `survey.py --cases-only` | `data/reach.json`, `game/tests/oracle_world/test/{cases,ipa_maps}.txt` |
| direct contexts | `probe.py NAME[:ARG,ARG] ...` (direct calls on every dump; keep dumps where the ROM runs and writes / returns) | `game/tests/oracle_world/test/cases_direct.txt` (`# probe` lines) |
| candidates | `gen.py index` (every C definition in the decomp, triage order first) ; `gen.py cands [NAME..]` (stage + slice + port.py) | `data/{sources,cands}.json`, `$BUILD/cands/NAME/K.c` |
| tournament | `gen.py tourney [NAME..]` (round K = K-th candidate of every function in one oracle; hang watchdog) ; `gen.py pick` | `data/{tourney,picked}.json`, `gamecore/wave2/world/gen/NAME.c` |
| emulator contexts | `emu/build.sh` (own copy of the debugger mupen64plus core + plugins in /tmp/m64-w2-world, copied from tools/port2/ui/emu with the capture-size bug fixed and savestate loading added) ; `emu/run_session.sh SESSION FRAMES [TARGETS]` / `emu/queue.sh [QUEUE]` (one instance at a time; `W2_LOAD_STATE`, `W2_INPUT`) ; `entries.py` ; `fixtures.py` | /tmp/m64-w2-world/cap/SESSION/NAME_K.{bin.gz,regs}, `game/tests/oracle_world/test/{cases_entry.txt,fixtures/}` |
| hand work | `try.sh NAME [file.c]` (one-function oracle, failures only) ; `wdis.py NAME` (capstone disassembly) ; `regs_in.py NAME` (entry register params) ; `callers.py NAME` (jal sites + arg setup) | — |
| teeth | `mutate.py [--per N] NAME...` (mutants only on lines the oracle inputs execute, via clang source coverage) | `data/mutation.json` |
| status | `status.py` | `game/tests/oracle_world/STATUS.md` |

IPA data (evidence in the file comments): `data/argmaps.txt` (captured-arg register maps for
batch functions whose ROM callers pass parameters in non-o32 registers) and
`data/callee_maps.txt` (ROM callees our C calls that take IPA register parameters).
`data/notes.json`: why each function without a port has none.
