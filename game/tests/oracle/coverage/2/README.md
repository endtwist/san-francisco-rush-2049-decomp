# game/tests/oracle/coverage/2 — oracle coverage, group 2

Subsystems: audio, game_loop, race, render, modes, ai, memory_res, math,
multiplayer, boot_sched (300 ported functions). Results: `reports/summary.md`
(+ one report per group, `reports/functions.tsv`).

Every differential is ROM code (mipsi) vs the generated C on the same state,
all 8 MB RDRAM + return compared. Nothing here changes gen/, overrides/,
tools/port/ or test.sh. Two oracle binaries:

- the **stock** `gamecore/ported` oracle, for the stock-format case files;
- **oracle2** (`tools/oracle2/`): generated from the stock `rt/oracle.c` +
  `rt/mipsi.c` by asserted text patches (`mk_oracle2.py`), linked against the
  stock port objects. Same comparison, plus case ops for perturbed real states
  and thread loops, the held-back ports in its registry, and `-K`.

## What oracle2 adds

| feature | why |
|---|---|
| `patch=w:ADDR:HEX,h:..,b:..,f:ADDR:FLOAT` | perturbed real state, applied identically for ROM and C (direct: after load; capture: at the real call's entry) |
| `pre=OPS` | same, applied before a capture's parent runs (steer a real parent into a branch) |
| `regs=a2:HEX,f12:HEX` | perturb a captured call's entry registers (its real arguments) |
| direct `args=MAP` | IPA functions: REF gets argument i in the mapped register (snd_node_requeue_state3 takes n in `$s0`) |
| `stopat=ADDR:K` | both sides stop at the K-th entry of ROM routine/pc ADDR (blocking libultra call or spin) and RDRAM is compared there |
| `inject=ADDR:V1:V2..` | thread loops: the first N entries of ADDR (osRecvMesg) are emulated as "message Vi arrived" for both sides, then stop |
| `ignore=ADDR:LEN` | exclude one word holding the **address of a stack local** (osScAddClient / osJamMesg of `&local`): ROM stack and C shadow frame differ by construction |
| `-K` | also compare the oracle stack above the call's sp+48 (the caller's frames). The stock oracle compares RDRAM only, so a captured call writing through a pointer to a caller's stack-local (vectors, matrices) was never checked: euler_to_matrix had 0/30 mutants killed for that reason alone (25/30 with `-K`, same cases) |
| `-R FILE`, `-S`, `-D`, `-X` | read/write sets + arguments of each REF run; REF output signature + count of REF MMIO (KSEG1) accesses per differential; dump differing bytes; exit at the first FAIL (mutation runs) |
| registry2 | stock registry + manifest `held_back` ports (car_setup_confirm) |
| capture entry cache | consecutive single-hit capture lines that differ only in patch=/regs= reuse the entry state instead of re-running the parent (verified identical) |

## Files

| file | what |
|---|---|
| `run.sh` | stock oracle on capture+direct, oracle2 `-K` on all case files, findings (informational); exit 1 only on FAILs not in `known_failures2.txt`. `COV=1`: line coverage |
| `cases_capture.txt` | GENERATED (`tools/discover2.py`): real call contexts, up to 24 per function |
| `cases_direct.txt` | hand-written direct calls on real states (probed real arguments, branch values) |
| `cases_struct.txt` | GENERATED (`tools/structcases.py`): direct calls on real structures found in captures (list nodes, pool objects, heap-backed slots) |
| `cases_pert.txt` | GENERATED (`tools/pert.py`): perturbed real states, see below |
| `cases_pert_hand.txt` | hand-written perturbations with one rationale per group (pak paths, thread loops, frame_submit_and_poll_inputs) |
| `cases_pert_findings.txt` | GENERATED: perturbed states where C != ROM (findings; never gating) |
| `variants.txt` | perturbed real states materialized as dump files (`tools/variants.py`; `${COV2VAR}`) |
| `argmaps2.txt` | IPA capture maps missing from tools/port/data/argmaps.txt |
| `known_failures2.txt` | classified FAILs (IPA-STUB x6, VARARGS) |
| `fixtures/*.bin.gz` | 20 emulator captures (races on 6 tracks + stunt arena, finish/results, battle, stunt, ghost, 2P split screen, attract, pause/audio menu) |
| `notes.json` | per-function notes (how formerly unexecuted functions are reached, IPA, findings) |
| `capture/` | emulator capture scripts + recipe (private copy `/tmp/m64-cov2`) |
| `tools/oracle2/` | `mk_oracle2.py` (patches), `build.sh [PORTED_BUILD] [cc flags]` |
| `tools/run_oracle2.py` | sharded run + merged report (`--o2`: oracle2 -K; `--cov`: instrumented) |
| `tools/linecov.py` | executed lines of each function's own body (llvm-cov; `--o2`) |
| `tools/mutate2.py` | tools/port/mutate.py operators on EXECUTED lines only (up to `--per` sites spread over distinct lines), relinked oracle2, `-K`; baseline must PASS |
| `tools/pert.py` | perturbation search (below) |
| `tools/report.py` | reports/ |
| `tools/discover2.py`, `variants.py`, `argprobe.c`, `probe_callee.py`, `ipacheck.c`, `select_fixtures.py` | context discovery / probing (earlier pass) |

## tools/pert.py — perturbed real states

Per function: its real contexts (capture hits, direct calls) are run under
`oracle2 -R`, which records every data word the ROM code reads and writes and
the call's arguments. Candidates change 1-3 read values (`patch=`), one real
argument (direct argument or capture entry register, `regs=`), set a direct
argument to a value the ROM read (+-1 / +-1 ulp: boundary values), or poison
the words the call writes and their +-4/+-8 neighbours (so a store to a wrong
offset or of a wrong value is visible even where the real state already held
the stored value). Rounds 2-3 extend candidates whose ROM run read NEW
addresses (a perturbation opened a path). A candidate is kept if the ROM runs
it cleanly and its ROM output (changed bytes + typed return) is new, selected
round-robin over (kind, changed field, context); poison and boundary cases are
kept outside the cap. Excluded: code image reads, reads below 0x80140000 that
are identical in 8 reference dumps (constants), double-word FP loads, and any
value in KSEG1 (mipsi treats it as MMIO, the C mirror does not).

## Line coverage / mutation

```
GC_COV_BUILD_DIR=$TMPDIR/game-build-cov
make -C gamecore/ported BUILD=$GC_COV_BUILD_DIR/ported CC="cc -fprofile-instr-generate" \
  PP_CFLAGS="-O1 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -fprofile-instr-generate \
  -fcoverage-mapping -I$PWD/game/runtime -I$PWD/game/core -I$PWD/gamecore" oracle
COV=1 game/tests/oracle/coverage/2/run.sh            # builds the instrumented oracle2 too
python3 game/tests/oracle/coverage/2/tools/mutate2.py --groups --per 30 --fresh
python3 game/tests/oracle/coverage/2/tools/report.py
```
(PP_CFLAGS on the command line replaces the Makefile's `+=` include flags, so
the include paths must be absolute.)

## test.sh hook (not done here: test.sh is not owned)

`game/tests/oracle/test.sh` does not glob `coverage/*/`. Proposed addition at its end:
```
for c in "$D"/coverage/*/run.sh; do [ -x "$c" ] && { GC_BUILD_DIR="$GCB" "$c" || rc=1; }; done
```
