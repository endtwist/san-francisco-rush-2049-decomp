# tools/port2/loop — wave-2 batch `loop` (behavioural-identity ports)

Worklist: `tools/port2/batches/loop.txt` (65 game-image functions, none byte-matched).
Outputs: `gamecore/wave2/loop/` (generated C, hand overrides, oracle cases, `test.sh`,
`STATUS.md`). Bar: the ROM-vs-C oracle (docs/041 sec 4) shows identical 8 MB RDRAM +
return value on real states; byte-identical compilation is not required.

Read-only inputs: `SFRush2049-decomp/` (sources, `asm/us/blob/*.s` words), `tools/port/`
(`port.py` transform, `discover.py` helpers — imported, never modified),
`game/runtime/` (mipsi, ROM fallback, pp_call registry dispatch — linked, never
modified), `tools/port2/{triage.py,batches/loop.txt}`.

## Pipeline

```
python3 -B tools/port2/loop/gen.py cands      # every candidate C body -> host C ($W2_BUILD/cand/<k>/)
python3 -B tools/port2/loop/directs.py        # direct_specs.txt -> game/tests/oracle_loop/test/cases_direct.txt
python3 -B tools/port2/loop/discover.py       # survey all dumps -> test/cases.txt (+ directs), test/ipa_maps.txt
python3 -B tools/port2/loop/pick.py           # oracle per candidate index -> game/tests/oracle_loop/choice.txt
python3 -B tools/port2/loop/gen.py select     # chosen candidates -> gen/, registry, sources.mk
sh game/tests/oracle_loop/test.sh                # build + oracle (gates on FAIL not in known_failures.txt)
python3 -B tools/port2/loop/mutate.py NAME... # executed-line mutation kill rate -> game/tests/oracle_loop/mutation.json
python3 -B tools/port2/loop/status.py         # game/tests/oracle_loop/STATUS.md
```
`$W2_BUILD` defaults to `$TMPDIR/game-build/wave2-loop` (build products never go in the tree).

| file | role |
|---|---|
| `gen.py` | candidate transform: `triage.stage()` (headers, libc stubs, `__unaligned`), `triage.slice_to()` (target body only — other bodies in the candidate file, often stand-in callees, become prototypes so they dispatch to the ROM), string-literal pins (`strings.txt`), canonical renaming to the inventory name/address, host compile check; `select` writes `gamecore/wave2/loop/gen/` |
| `discover.py` | capture contexts (wave-1 survey method; `rt/survey.c` compiled into our build dir), argmaps applied, merged IPA map file |
| `directs.py`, `direct_specs.txt` | direct cases (target called on every dump with given args) for functions no capture parent reaches; per line optional `dumps=a,b` (dump subset), `capture=PARENT:MAXHITS` (capture case instead), `poke=ADDR:SIZE:VAL[:COUNT:STRIDE],...` (perturbed real state: game-state bytes, a scratch display-list pointer 0x80149438, synthetic list nodes in free RAM 0x803FF000) and `os=1` (libultra stubs, `game/tests/oracle_loop/test/os_stubs.txt`) |
| `argmaps.txt` | IPA register/stack parameter maps (evidence = disassembly line in the comment) |
| `strings.txt` | string literals pinned to the address the ROM code loads |
| `pick.py` | one oracle run per candidate index; per function first PASS, else best |
| `try.sh NAME FILE.c` | one-function oracle on that function's cases (the hand-decompilation loop; `W2_DIFFDUMP=N` prints the first N differing bytes) |
| `probe.sh NAME FILE.c SPEC` | one-function oracle on ad-hoc spec lines (direct_specs.txt syntax) before they go into direct_specs.txt |
| `rdw.py ADDR [N] [f]` | read words/floats from the race_t1 fixture RDRAM (ROM literals, jump tables; `W2_DUMP=` another dump) |
| `mutate.py` | coverage build (`-fprofile-instr-generate`, `xcrun llvm-cov`) -> executed lines -> mutants only on those lines |
| `mdis2.py NAME` | capstone disassembly from the decomp's `.s` words, lui pairs folded, jal targets named |
| `liveins.py NAME...` | registers read before written (quick IPA-parameter detector) |
| `asm.sh NAME` | raw `.word` listing |
| `status.py`, `notes.txt` | STATUS.md generator + per-function notes |

## Upstream fixes this batch needed (implemented here as pre/post-processing)

1. **Direct cases ignore `args=`** (`game/runtime/oracle.c`): a direct case always
   places arguments o32, so a function whose ROM code takes IPA register parameters
   ($s0/$fp/$t0/$s2, or the caller's outgoing-arg stack slot) cannot be diffed directly.
   Fix here: `game/tests/oracle_loop/rt/w2_oracle.c` (copy of the wave-1 driver + `cpu_from_map`
   for direct cases, + `W2_DIFFDUMP`). Upstream: same change in `rt/oracle.c`.
2. **String literals found 0 or >1 times** (`port.py string_addr`): needs a link map;
   here pinned per function from the disassembly (`strings.txt`). Upstream: accept a
   per-function pin table, or read the lui/addiu pair at the call site.
3. **Stand-in callee copies** (`port.py only=`): attempt files hold stand-in copies of
   callees that port.py would embed as static C copies; slicing to the target body makes
   every callee dispatch through `pp_call`. Upstream: a `--no-static-copies` mode.
4. **IPA parameter maps for non-ported callees**: the ROM fallback only knows maps listed
   in `game/tests/oracle/test/ipa_maps.txt`; this batch adds its own functions' maps
   (`func_800F0F44 fp`, `func_800F1210 s2`, ...) in `game/tests/oracle_loop/test/ipa_maps.txt`.
   Upstream: merge wave-2 argmaps into `tools/port/data/argmaps.txt`.
5. **mipsi FPU flags**: `cvt.w.s`/`trunc.w.s` out of range returns 0x7FFFFFFF but never
   sets the FCSR Invalid flag, so IDO's float->unsigned sequence (cfc1 + `andi 0x78`) takes
   the in-range path in REF where hardware takes the 2^31-bias path (inputs >= 2^31 only).
   The hand ports model hardware (`w2_f2u` in `overrides/func_800F0914.c`).
6. **Perturbed states / OS stubs / capture-with-state** (`rt/oracle.c`): most of this batch's
   front-end, results-screen and sound-list functions sit on a no-op path in every dump
   (game state 0, empty object lists, no display list outside the render phase, osRecvMesg
   blocking single-threaded), so the oracle could only call them VACUOUS. Our driver adds
   `poke=` (same bytes for REF and C), `os=1` (the vehicle batch's libultra stub list) and
   `-s FILE`; both sides still start from one identical state. Upstream: the same three
   options in `rt/oracle.c` (vehicle's `capos`/`diros` modes are the os half of it).
7. **IPA maps of ROM callees found by this batch** (argmaps `ipa` lines): `800A1DD4 a0,a1,a2,t3`,
   `800F857C s0`, `80098874 s0`, `80095800 s0`, and target maps `80096CA8 fp,t0`. A port that
   calls one of these as ROM code passes wrong registers without them (two drafts looked wrong
   only because of this). Upstream: `tools/port/data/argmaps.txt`.
8. **run_all.sh discovery**: `game/run_all.sh` globs `gamecore/*/test.sh` one level
   deep, so `game/tests/oracle_loop/test.sh` is NOT picked up unless `game/tests/oracle_all.sh`
   (owned by whoever owns `gamecore/wave2/`) runs every `gamecore/wave2/*/test.sh`.
