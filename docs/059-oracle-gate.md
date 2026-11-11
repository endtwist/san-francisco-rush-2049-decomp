# 059 — the oracle gate: evidence levels, all case sources, caller frames, mutation

Workstream "gate". Follows the wave-1 and wave-2 audits. Sections 8–11 (workstream
"gatefix") make the finding files gate, raise the headline to V2, retire oracle2 and
add designed variants; their numbers supersede §6 where they differ. Ground rules: doc 040
A.2/B.4 (validation or it didn't happen; the ROM is ground truth; stub loudly),
doc 056 §3 (evidence levels V0–V4), doc 058 (wave-1 port + oracle).

Code: `gamecore/ported/rt/oracle.c` (the one differential driver),
`gamecore/ported/rt/mipsi.[ch]` (ROM coverage bits, data observers),
`gamecore/ported/test.sh`, `tools/port/{gather_cases,report,mutgate,discrim,w2_evidence.sh,fninfo,capmaps}.py`,
`gamecore/wave2/*/test.sh` (evidence step). Numbers in §6 are from the runs
listed there; re-run `gamecore/ported/test.sh` and the wave-2 `test.sh` files,
then `python3 tools/port/report.py`.

## 1. What the audits found, and what changed

| finding | fix |
|---|---|
| 97 of 401 wave-1 "PASS" functions were void and the ROM wrote 0 compared bytes in every differential; wave 2 had more | **VACUOUS verdict** (§2). Such a function is reported and never counted. Applied to wave 1 and to every wave-2 batch through the same driver |
| coverage/1,2,3 cases did not gate: `test.sh` read only `test/cases.txt` | `tools/port/gather_cases.py` merges **every** `coverage/*/cases*.txt` (auto-globbed: a new case file gates the day it lands; only `*finding*`/`*failing*` files are excluded) plus `test/cases_gate*.txt`. Their oracle extensions are in `rt/oracle.c`: entry captures, `patch=/pre=/regs=/stopat=/inject=/ignore=` (coverage/2 oracle2), `poke=/ipa=/pregs=/-A` (coverage/3 oracle3), the bounded loop differential (coverage/1 loopdiff, `loop` lines), and the caller-stack comparison (oracle2 `-K`, now on by default). Missing dumps are SKIP lines, counted per source and per function |
| `rt/oracle.c` replicated caller stack slots 4..11 only; `camera_follow_target` reads slot 12 (its KFAIL was the harness) | per-function caller frame from the ROM disassembly (§3). `camera_follow_target` now PASS (96/96), removed from `known_failures.txt` |
| gating mutation kill rate 84/216 = 39 %, 12 functions 0/6 | `tools/port/mutgate.py`: executed-line mutants over every VALIDATED function, equivalent mutants detected by identical object code; `tools/port/discrim.py`: discriminating contexts for the survivors (§4) |
| IPA capture maps that lived in one coverage directory applied only to that directory's lines | `tools/port/capmaps.py` -> `test/capture_maps.txt` (48 maps, by ROM address, oracle `-A`) for every capture/entry line without `args=` |

## 2. Evidence rule (oracle report, wave 1 and wave 2)

Per function, over every valid differential (the ROM itself ran cleanly):

- **VALIDATED** iff every differential is identical (8 MB RDRAM + the caller
  stack frames + return value, neither side faulted) **and** at least one
  differential had the ROM write > 0 compared bytes — or the function returns a
  value that differs across differentials **and** its ROM code has no non-stack
  store and no call (`jal/jalr/bal`, `j` out of the function).
- **VACUOUS** iff every differential is identical but neither condition holds.
  The report note says which: `void`, `return value constant`, or `return
  varies but ROM code has stores/calls`. Never counted as a pass; the gate does
  not fail on it (it is missing evidence, not a wrong port).
- FAIL / KFAIL (listed in `known_failures.txt`) / UNTESTED as before.

`report.tsv` columns added (after doc 058's 13): `ref_changed` (compared bytes
the ROM changed, summed), `evidence`, `write_diffs` (differentials with >0 bytes),
`ret_distinct` (0 none / 1 constant / 2 varies), `stores`, `calls` (static, ROM
code), `contexts` (distinct dumps), `frame_words` (caller-frame words replicated),
`br_total`, `br_outcomes` (ROM conditional branches; outcomes taken/not-taken
seen in REF runs: coverage = outcomes / 2·branches), `insn_total`, `insn_exec`
(ROM instructions executed), `skipped`, `ret`. The unexecuted ROM branch
outcomes are listed per function in `$GCB/ported/branches_unexecuted.txt`
(`never-taken`, `never-fallthrough`, `unexec`) — the V2 worklist.

Levels (computed by `tools/port/report.py`, shown in `STATUS.md`):
V1 = VALIDATED; V2 = V1 + ROM branch-outcome coverage ≥ 80 % + ≥ 2 distinct
dumps; V3 = V2 + executed-line kill rate ≥ 80 %.

ROM coverage is measured in mipsi (`mipsi_cov*`): one bit per instruction of the
function's own ROM range for executed / taken / not-taken, set only during REF
runs. Function ranges come from `tools/port/data/fninfo.tsv`
(`tools/port/fninfo.py`: manifest, functable, wave-2 triage; 1,460 functions incl.
the static MusyX image) with a `jr ra` scan as fallback.

## 3. Caller frame

The ROM code of a captured call reads the caller's frame through `sp`: o32 stack
arguments (`sp+16..`), IPA parameters in the home slots (`particle_system` reads
`sp+0`), 13+-parameter functions (`camera_follow_target`, slot 12). REF runs
2 KB below the caller's sp in the scratch area, so those words must be
replicated. `analyze()` in `rt/oracle.c` scans the function's ROM range: the
frame size is the first `addiu sp,sp,-N`; every `sp`-based load at offset ≥ N
(or before the adjustment) is a caller-frame read; the replicated window is
`max(16, highest read)` words, or the whole 2 KB window when the code takes the
address of a caller-frame word (`addiu rX,sp,k` with k ≥ N, `move rX,sp`).
Distribution over wave 1: 915 functions need ≤ 16 words, 5 take an address
(512 words). The replication now happens **before** the snapshot, so REF and the
C port start from identical memory, and the stack comparison starts after the
replicated window: the caller frames themselves (stack-local outputs of
captured calls) are compared. Entry captures (whose sp is the real game stack in
RDRAM) run their REF/C stacks below the oracle stack top, never in RDRAM.

Re-test: `camera_follow_target` 96/96 identical (was 2/64 with slots 4..11),
VALIDATED (1,855 bytes written). `particle_system`'s 14 formerly INVALID wave-1
cases now run, with the coverage/3 IPA map, 128/128.

The caller-stack comparison found one wrong port the RDRAM-only comparison had
called PASS: `fcvt_wrapper` (sprintf into a caller stack buffer; REF writes
"PLAYER 1 PAUSED", the port writes "(null)" + garbage: varargs). Listed as
KFAIL VARARGS. coverage/2's classified failures (6 IPA-STUB, `music_tempo_adjust`
VARARGS) moved into `known_failures.txt` when its cases started gating.

## 4. Mutation and discriminating contexts

`tools/port/mutgate.py` (behind `test.sh --mutation`; not in the default run):
1. instrumented oracle (`$GCB/ported-cov`), full gating case set, llvm-cov ->
   executed lines of each function's own body;
2. `tools/port/mutate.py`'s operators at sites on executed lines only, up to
   `--per` (default 8) per function, round-robin over distinct lines;
3. a mutant whose object file is byte-identical to the original is EQUIVALENT
   and not counted; otherwise relink a private oracle and run the function's own
   gating lines with `-X`; killed = FAIL, crash or timeout.
Result: `$GCB/ported/mutation_gate.json`, read by `report.py` / `status.py`.

`tools/port/discrim.py` generates `gamecore/ported/test/cases_gate.txt` for
functions below 80 %: from each function's real contexts (capture hits split
into single-hit lines, direct and entry calls) it records the ROM's reads,
writes and arguments (`oracle -R`) and tries one perturbation per candidate —
**poison** (the words the ROM writes pre-set to 5A5A5A5A / 0 / FFFFFFFF, and
their neighbours, so a wrong stored value or offset becomes visible), **read**
(one data word the ROM reads changed: ±1, 0, sign, ×2 / float ×2, −x, +1.0),
**arg** (one argument / entry register). Excluded: code image, reads below
0x80140000 invariant over 8 reference dumps, oracle scratch, `ldc1` words,
states that touch KSEG1. Kept iff the ROM runs cleanly, the C port agrees and
the ROM output signature is new (≤ 40 per function). C ≠ ROM goes to
`test/cases_gate_findings.txt` (not gated).

## 5. Wave 2

Each batch keeps its own oracle and gate (its copy of the driver). Its
`test.sh` now also runs `tools/port/w2_evidence.sh`: the batch's validation
objects relinked with `gamecore/ported/rt/oracle.c` in place of its copy, over
the same case files and options, sharded. A FAIL there fails the batch (overlay
for failures only the shared oracle sees: `tools/port/data/w2_known/<batch>.txt`,
empty today). `tools/port/report.py --w2-status` writes the
"Evidence (docs/059)" section of each `gamecore/wave2/<batch>/STATUS.md`.

The audit listed `RaceStateMachine_Update` among loop's vacuous passes; on the
current cases it is VALIDATED (279/279, the ROM changed 84,410 bytes — the loop
batch's own report agrees). The audit's other named examples are VACUOUS
(vehicle `track_collision_setup`, `car_render_full`, `wheel_render_full`; world
`func_80108154`, `func_80109F54`); ui `input_deadzone_apply` is VALIDATED
(181 bytes over 30 differentials).

## 6. Numbers

Runs of 2026-11-08 on this machine (14 cores; `/tmp/m64ctl` and the
`/tmp/m64-w2-*` captures present, so 0 case lines skipped). Reproduce:
`GC_BUILD_DIR=... sh gamecore/ported/test.sh [--mutation]`, each
`gamecore/wave2/<batch>/test.sh`, then `python3 tools/port/report.py`.

**Default `gamecore/ported/test.sh`: 3 min 30 s** (was 2 min 12 s for
`test/cases.txt` alone). Mutation (`--mutation`, 8 mutants/function) about 15 min.

Gating case sources (`gather_cases.py`): 20,267 lines, 19,962 unique.
`test/cases.txt` 5,366 · coverage/1 526 (incl. 71 entry, 5 loop) · coverage/2 7,906 ·
coverage/3 1,700 · `test/cases_gate.txt` 5,470 (discrim). 34,000+ differentials.

### Project-wide (one table, `tools/port/report.py`)

| part | ported | VALIDATED (≥V1) | ≥V2 | V3 | VACUOUS | FAIL | KFAIL | UNTESTED |
|---|---|---|---|---|---|---|---|---|
| wave1 | 928 | 631 | 318 | 214 | 281 | 0 | 8 | 8 |
| wave2/musyx | 278 | 120 | 42 | — | 62 | 0 | 0 | 96 |
| wave2/loop | 63 | 56 | 16 | — | 2 | 0 | 1 | 4 |
| wave2/ui | 50 | 32 | 3 | — | 6 | 0 | 0 | 12 |
| wave2/vehicle | 49 | 46 | 5 | — | 3 | 0 | 0 | 0 |
| wave2/world | 46 | 43 | 9 | — | 3 | 0 | 0 | 0 |
| **total** | **1,414** | **928** | **393** | **214** | **357** | **0** | **9** | **120** |

The true count is **928 validated functions of 1,414 ported**; 357 more pass
every differential without evidence. (Wave-2 V3 is "—": mutation not run there.)

Before/after for wave 1:
- old gate: 401 PASS from `test/cases.txt`. Same cases under the new driver:
  260 VALIDATED + 141 VACUOUS (the audit's 97 void functions plus 44
  value-returning ones whose return never varied or whose code has calls).
- with every source gating: 631 VALIDATED, 281 VACUOUS (208 void, 49 constant
  return, 24 varying return but stores/calls), 8 KFAIL, 8 UNTESTED.
- wave 2 by its own oracles: 375 PASS; through the shared driver 297
  VALIDATED + 76 VACUOUS (musyx 62 of its 182 PASS).

### Mutation (wave 1, executed lines, equivalent mutants excluded)

All VALIDATED wave-1 functions: 631, of which 577 have a mutable executed site.
Baseline (every source gating, before discrim): 2,806/3,517 = 80 %, 364/577
functions ≥ 80 %. After two discrim rounds: **2,934/3,518 = 83 %, 410/577
functions ≥ 80 %**; per-function distribution <20 %: 8, 20–50 %: 34, 50–80 %: 125,
80–99 %: 129, 100 %: 281. (The audit's old gating number: 84/216 = 39 %.)

Gameplay-critical subsystems (killed/mutants, functions ≥ 80 %):

| subsystem | validated | before discrim | after |
|---|---|---|---|
| physics | 57 | 276/351 = 79 % · 33/52 | **296/352 = 84 %** · 41/52 |
| race | 29 | 139/183 = 76 % · 18/29 | 143/183 = **78 %** · 20/29 |
| ai | 17 | 88/98 = 90 % · 13/15 | **91/98 = 93 %** · 14/15 |
| track | 25 | 117/150 = 78 % · 14/23 | **131/151 = 87 %** · 17/23 |
| camera | 24 | 116/135 = 86 % · 16/23 | **119/136 = 88 %** · 19/23 |
| input | 15 | 64/90 = 71 % · 6/14 | 66/90 = **73 %** · 7/14 |
| battle | 3 | 9/16 = 56 % · 1/2 | **13/16 = 81 %** · 1/2 |
| **all critical** | 170 | 809/1,023 = 79 % | **859/1,026 = 84 %** · 119/158 |

Target ≥ 80 % met in aggregate and for physics, ai, track, camera, battle;
**not met for race (78 %) and input (73 %)**. Remaining weak critical
functions (< 50 %): `Input_SetAnalogBounds` 2/8, `camera_follow_target` 1/5,
`physics_velocity_integrate_a` 2/8, `race_setup_2` 3/8, `func_800A510C` 1/5,
`func_800B90F8`, `func_800C9590`, `race_init_helper` (1/3 each),
`camera_update_d`, `func_8008A704` (0/1). Their survivors sit on executed lines
whose operand is the same in every real state (e.g. 0 additive terms); they
need new real captures or designed variants, not more one-word perturbations.

### discrim findings (not gated: `test/cases_gate_findings.txt`)

18 perturbed real states where the C port disagrees with the ROM:
`func_800F56E0` ×4 (ROM stores 0x7F where the port stores 0xFF: a saturation /
signedness difference), `music_track_control` ×5, `camera_trigger_check` ×3,
`entity_update` ×2, `func_800BA61C`, `func_800D2C10` (17-instruction function,
return differs for arg 0xffffffff), `func_800E5D64`, `render_large_objects`.
The ports are byte-matched C translated by `port.py`, so these point at
transform bugs (or at mipsi/oracle artifacts) outside the captured states.
Each line reproduces with `oracle FILE -D`. Not yet diagnosed.

## 7. Not done / limits (updated by gatefix, §8–11)

- V2 needs ROM branch coverage, which most functions lack (worklist:
  `branches_unexecuted.txt`). Only new real captures or designed variants close it.
- Mutation covers wave 1 only. Wave-2 batches carry their own `mutation.json`
  (different tools); `mutgate.py` does not yet relink wave-2 objects, so wave-2
  V3 is 0 by construction.
- ~~oracle2 cannot build~~ — retired, §10.
- Return-only functions with calls count as VACUOUS even when the return
  varies (strict reading of the rule); the note column marks them.
- `camera_trigger_check@QTREE` / `entity_update@QTREE` (4 perturbed lines) are
  classified but not root-caused (§8).

## 8. The finding files gate (gatefix)

`gather_cases.py` no longer excludes `*finding*` / `*failing*` files:
`coverage/1/cases_failing.txt` (22 lines), `coverage/2/cases_pert_findings.txt` (96),
`coverage/3/cases_findings.txt` (9) and `test/cases_gate_findings.txt` (18) gate like
every other source. A disagreement fails unless it is listed:

- **function level** (as before): `NAME reason` in `known_failures.txt` → KFAIL;
- **case level** (new): the case line carries `xfail=TAG` and `known_failures.txt`
  lists `NAME@TAG reason`. Such a line still runs (both sides), is never evidence
  (no written-bytes / return / branch-coverage credit), and its disagreement is
  expected. An unlisted tag is reported (`XFAIL-TAG`) and the line gates as usual.
  `xfail=NAN` is checked by the oracle: honoured only if every differing aligned
  word is an f32 NaN on both sides (and a differing float return is NaN on both);
  otherwise the line FAILs. Per function the oracle prints `XFAILCASE` (lines,
  disagreements as listed, agreements — all agreeing means the tags can go).
  `mutgate.py` passes `-k`, and `discrim.py` keeps a finding's tag when it
  regenerates the file.

All 145 former finding lines (28 functions) were diagnosed:

| cause | functions (lines) | resolution |
|---|---|---|
| **port bug: IDO float→unsigned** — IDO converts to every unsigned type with `cvt.w` + FCSR flag test (`cfc1; andi 0x78`): a negative truncation gives 0xFFFFFFFF, |v| ≥ 2^31 retries on v−2^31 and ORs bit 31, a second overflow gives 0xFFFFFFFF. `pp_f2i_u8/u16/u32` did `(uN)(s32)v` | MP_TargetSteerPos (1), func_800E5D64 (4), music_track_control (5), func_800F56E0 (6) | `rt/pp_rt.h` implements the sequence (ROM 0x800F5DF0) |
| **oracle bug: FCSR flags** — mipsi's `cvt.w`/`trunc.w` returned 0x7FFFFFFF without raising Invalid, so the ROM's own flag test took the wrong arm (REF wrote 0x7FFFFFFF for u32 2^32) | func_800F56E0 | `rt/mipsi.c` sets the V cause + flag (0x00010040) |
| **port bug: variable shifts** — `1 << n` with n ≥ 32 is UB in C (clang: 0); MIPS `sllv` uses n & 31 | func_8010DF90 (6) | `port.py` masks every non-literal shift count (& 31, & 63 for 64-bit); GEN 1.2 |
| **port bug: group context stand-ins** — a decomp group's `context` functions are compiled for context, not the ROM function. `func_800F2718_grp` defines a 25-line `func_800F1210`; the ROM function is 1,816 bytes (it starts the mode music, writes 0x801148CC). port.py copied the stand-in as a static callee | func_800F2718 (2) | `port.py no_copy` + `gen_all.group_context`: UNMATCHED context functions are never copied; calls go through `pp_call` (the wave-2 port when linked — loop has `func_800F1210`, `func_8009F058`; the ROM in the oracle; a loud stub otherwise). Matched ones keep their byte-matched copy. IPA maps added for the ROM callees: `func_800F1210 args=s2`, `func_8009F058 args=a0,a3`, `func_800D6160 args=t0`. GEN 1.3 |
| **port bug: undefined return** — K&R `return;` on G_ENDDL returns the stale v0 = `op` (0xDF) in the ROM, 0 in the port; empty set leaves `best` uninitialised, the ROM returns 0 (v0 zeroed in a delay slot) | func_800BDA24 (2), func_800D2C10 (3) | override `overrides/func_800BDA24.c` (`return op`). ~~`overrides/func_800D2C10.c` (`best = 0`)~~ was an invented value: the ROM returns the uninitialised stack slot (`lh v0,6(sp)` @0x800D2CC8); replaced by the ROM-slot model, §12 |
| **oracle bug: misaligned access** — mipsi silently performed misaligned `lh/lw/lwc1/sh/sw/swc1`; the R4300 raises Address Error | (none of the findings; ~690 discrim arg±1 differentials) | `rt/mipsi.c` faults → REF INVALID (no evidence). func_8008D084 drops to UNTESTED: all its contexts were misaligned pointers |
| IPA-STUB (ROM entry is `jr ra; nop`) | func_800AB7D0, func_800AC660, func_800C15FC, func_800D18C8 (8) | function-level KFAIL (they were UNTESTED otherwise) |
| NAN (garbage pointers / perturbed floats feed NaN or denormal operands; the R4300 traps on those, neither host-float side models the NaN bits) | func_8008C544, func_800CFDEC, func_800E15A0, func_800E1AA0, func_800E1C30, func_800EA3F4 (2 each), camera_trigger_check (1) | `NAME@NAN`, oracle-checked |
| UNINIT (decomp reads an uninitialised local on an unreachable path) | object_render (1), func_800BA2B8 (2), func_800BA61C (1), func_800C1B60 (16) | `NAME@UNINIT` |
| STACKOOB (index past a local array; frames differ) | func_800A1644 (27), func_800D1AB0 (33), render_large_objects (1) | `NAME@STACKOOB` |
| ALIAS (perturbed count overlaps the array it clears) | func_800F7EB0 (10) | `NAME@ALIAS` |
| QTREE — UNDIAGNOSED, probable STACKOOB (perturbed quadtree / poly-list base) | camera_trigger_check (2), entity_update (2) | `NAME@QTREE`, marked undiagnosed |

Fixed: 8 functions (29 lines now agree and count as evidence). Classified: 20
functions (116 lines). The fixes are general: the float→unsigned and shift
changes alter every port using them, and all gating differentials still agree.

`rt/oracle.c -D` now also prints each differing aligned word as hex[float]
(snap/REF/CAND), which is how the NaN and conversion cases were read;
`PP_TRACE_CALLS=1` makes the ROM fallback log every ROM callee call.

## 9. The headline is V2

`tools/port/report.py`: **VALIDATED = V2 or better** (V1 + ≥ 80 % ROM
branch-outcome coverage + contexts from ≥ 2 dumps). One written byte is V1 and is
reported as "V1 only", never as the headline. The table has disjoint columns
`V1 only | V2 | V3`. `test.sh` prints the V1+ count as "PASS with ROM-written bytes"
and the V2+ headline from report.py.

Runs of 2026-11-08 (`GC_BUILD_DIR=/tmp/gatefix-build`, archived dumps in `dumps/`,
0 case lines skipped): **default `test.sh` 5 min 48 s** (21,134 case lines, 20,829
unique, 33,785 + 70 listed differentials, 1,040 INVALID). Mutation (`--mutation`,
8/function) 19 min 44 s.

| part | ported | VALIDATED (V2+) | V1 only | V2 | V3 | VACUOUS | FAIL | KFAIL | UNTESTED |
|---|---|---|---|---|---|---|---|---|---|
| wave1 | 928 | **319** | 312 | 102 | 217 | 280 | 0 | 12 | 5 |
| wave2/loop | 63 | 16 | 40 | 16 | 0 | 2 | 0 | 1 | 4 |
| wave2/ui | 50 | 3 | 29 | 3 | 0 | 6 | 0 | 0 | 12 |
| wave2/vehicle | 49 | 5 | 41 | 5 | 0 | 3 | 0 | 0 | 0 |
| wave2/world | 46 | 9 | 34 | 9 | 0 | 3 | 0 | 0 | 0 |
| wave2/musyx (§6 run, not re-run: not this workstream's) | 278 | 42 | 78 | 42 | 0 | 62 | 0 | 0 | 96 |
| **total** | **1,414** | **394** | 534 | 177 | 217 | 356 | 0 | 13 | 117 |

The loop/ui/vehicle/world batch `test.sh` runs pass with the changed shared
`rt/` (pp_rt.h conversions, mipsi FCSR flags and alignment). Before gatefix:
wave-1 V2+ was 318 (V3 214); the true project count on the V2 bar is **394 of
1,414**, not 928 (the old V1 headline).

## 10. oracle2 retired

`coverage/2/tools/oracle2/mk_oracle2.py` (a text patcher whose anchors were gone) is
deleted. `tools/oracle2/build.sh` now builds the stock oracle (optionally with extra
cc flags for `COV=1`) and installs it as `$B/cov2/oracle2/oracle2`, so `run.sh`,
`pert.py`, `run_oracle2.py --o2` and `linecov.py --o2` keep working: every oracle2
feature is in `rt/oracle.c`. `run.sh` passes `-k known_failures.txt` for the findings
step. `tools/mutate2.py` (relinked oracle2 objects) exits with a pointer to
`tools/port/mutgate.py`.

## 11. Designed variants, mutation (wave 1)

`gamecore/ported/test/cases_gate_designed.txt` (gating, globbed as `cases_gate*`):
21 hand-designed lines on real dumps, each commented with the survivor it targets
(boundary arguments, ±0 clamps, poisoned words an address mutant would touch, a
negative count). Kill-rate changes (executed-line, 8/function):
`Input_SetAnalogBounds` 2/8 → 6/8 (the two survivors store 0 either way: equivalent),
`func_800C9590` 1/3 → 3/3, `input_init_flag_get` 2/3 → 3/3, `func_800D5374` 4/8 → 8/8,
`func_800B9F60` 4/7 → 7/7, `func_800FE73C` 3/4 → 4/4, `func_800A510C` 1/5 → 2/5.

| subsystem | killed/mutants | functions ≥ 80 % |
|---|---|---|
| physics | 294/351 = 84 % | 40/52 |
| race | **147/183 = 80.3 %** (was 78 %) | 22/29 |
| ai | 91/98 = 93 % | 14/15 |
| track | 129/151 = 85 % | 17/23 |
| camera | 120/135 = 89 % | 20/23 |
| input | **77/90 = 85.6 %** (was 73 %) | 10/14 |
| battle | 13/16 = 81 % | 1/2 |
| all VALIDATED wave 1 | 2,943/3,525 = 83 % | 414/577 |

Still below 50 %: `race_setup_2` 3/8, `race_countdown_display` 3/8,
`physics_velocity_integrate_a` 2/8 (its captured calls have arg0 = 0 in most
dumps: the main branch needs a capture with the car mid-transition),
`race_init_helper` 1/3, `func_8008A704` 0/1, `camera_follow_target`,
`camera_update_d`. Not done here: real emulator captures for them, mutgate over
wave-2 objects, and converting the 280 VACUOUS / 5 UNTESTED wave-1 functions.

## 12. Model the ROM, never invent (gatefix, 2026-11-08)

Owner rule (doc 056 §9): where the ROM returns garbage, model the ROM. Four mechanisms, all
verified against the retail code before use:

- **ROM stack slots** (`tools/port/data/romslots.txt`, `port.py rom_slots` / `rom_slot_ok`):
  a local the decomp reads before writing on some path lives, in the port, in the shadow frame
  at the ROM's offset (`_fp_rom + OFF`, the ROM frame being the top FRAME bytes of the shadow
  frame), so the uninitialised path returns what the stack holds, as the ROM does. port.py
  refuses an entry unless the function's first `addiu sp,sp,-FRAME` and a load of the local's
  size from `OFF(sp)` are in the retail code. `func_800D2C10.best` (`lh v0,6(sp)` @0x800D2CC8)
  replaced the invented override `best = 0`; `func_800BA2B8`, `func_800BA61C`, `func_800C1B60`,
  `object_render` replaced the UNINIT tag (all their lines agree and count).
- **Pinned aggregates** (same file, `addiu rX,sp,OFF` evidence): arrays that a perturbed index
  overruns sit at their ROM offsets so the overrun aliases the same neighbours. This root-caused
  and retired **QTREE** (`camera_trigger_check`, `entity_update`: func_800ADCE0 expands n = 45 /
  55 / 75 poly indices into `list[36]`) and now **STACKOOB** (`func_800A1644.buf`,
  `func_800D1AB0.place/dist_tab`, `render_large_objects` place / cars_in_order / humans /
  drones / car_in_conflict / car_distance / delta): all 61 formerly tagged lines agree.
- **Overrides** model stale registers read from the code: `func_800BDA24` returns `op`
  (`move v0,t8` @0x800BDA4C survives to the 0xDF exit @0x800BDAA0). Audit of every override and
  every port.py value-inventing note: the only other one, "call to func_800C1B60 with 2 of 3
  args, missing passed as 0" (6 callers), is harmless: `hits` is assigned before every read
  (`code == 11` arm), the missing argument is dead.
- **Registers the C cannot see** are tagged, not invented: `LIVEINV0` (func_800CCB40 with a
  selector outside its 41-entry jump table returns the caller's v0), and the allocate path of
  `audio_frame_sync` (no free slot with `skip != 0` returns the caller's v0, `move a3,v0`
  @0x80097910) — both outside every real state.

mipsi (`rt/mipsi.c`): misaligned `lh/lhu/lw/lwc1/sh/sw/swc1` and `ld/sd/ldc1/sdc1` not 8-byte
aligned raise Address Error (REF fault -> INVALID, no evidence). `cvt.w/round.w/trunc.w/ceil.w/
floor.w` out of range or NaN raise the R4300's unmaskable **Unimplemented Operation** (FCSR
cause E) — not the IRIX-emulated V flag: libultra's `__osException` (0x8000CB64..) handles only
Int/Break/CpU, every other cause stops the thread (0x8000CEAC). IDO's float->unsigned sequence
(cfc1; andi 0x78; retry on v-2^31) therefore never reaches its retry arm alive on the N64; the
C side (`pp_f2i_*`, pp_rt.h) faults the same way, so such a state is INVALID on both sides
instead of a verdict that depends on emulated flags.

Hand-port auto-discovery (`gamecore/ported/Makefile`): every `hand/<key>_adapters.c` (key
`[a-z0-9_]+`) is compiled into the oracle and its `hand_<key>_register()` called by
`pp_hand_install()`; `hand/<key>_adapters.mk` adds the hand sources it needs. The call list is
generated from the glob (`$BUILD/gen_hand/hand_discovered.c`); `hand_adapters.c` keeps only the
built-in race table. Lanes today: `race`, `battle` (the app's build script links the same set).

## 13. GEN 1.3 regression, context ports, IPA plumbing, evidence round 2 (gatefix)

**Regression.** GEN 1.3 stopped copying a decomp group's unmatched `context` definitions into
callers (they are stand-ins); the callers `pp_call` the ROM address. Three such addresses had no
registered port, so production hit the loud stub: `func_800AC9BC` (quadtree descend, callee of
`handbrake_apply` -> returned 0 -> no collision polygons -> every car fell through the ground in
the app), `audio_frame_sync`, `func_800CBF2C`. Audit: the `pp_call` callee sets of GEN 1.1
(`gen.before`) and 1.4 differ by 7 addresses; the other 4 (`func_8009F058`, `draw_speedometer`,
`menu_back`, `func_800D6160`, `func_800F1210`) are registered by wave 2.

**Context ports** (`tools/port/data/context_ports.txt`, `gen_all.context_ports`): a listed
context function is generated from its group's text as its own registered port; its header says
"CONTEXT definition, NOT byte-matched" and the manifest marks `context_port`; its evidence is the
oracle's, nothing else. Cases: `test/cases_gate_ctx.txt` (callers' captures re-targeted at the
callee + designed direct calls).
- `func_800AC9BC`: ROM read against the text (same quadrant test, child walk, `*out` store);
  33/33 differentials, 16 dumps, 11/12 branch outcomes -> V2; `handbrake_apply` 131/131 with it.
- `func_800CBF2C`: registered, UNTESTED (IPA s0,s1,s3; no captured state reaches it — wave-2
  world found the same).
- `audio_frame_sync`: generated but **held back** (`holdback.txt`): registering it makes the
  app's track2 race write the frame display list, which `GameCoreTests.testHLEFrameFromMirror`
  asserts does not happen (verified both ways); its allocate path (PI DMA + osRecvMesg thread
  switch) cannot run in mipsi (REF "eret") and has no evidence; the found-slot path agrees
  (5 direct lines, VACUOUS). Release once that path is validated and the app lane updates the
  assertion. App result with the fix: **10/10 XCTests pass** (`Rush2049-Mac`, 2026-11-08).

**IPA plumbing.** The oracle applied the `-A` capture maps (ROM argument registers by address)
to capture/entry lines only; a direct line's numbers went to a0..a3 even for a function whose ROM
reads them elsewhere. `func_800DCCE0` reads (a1,a2): its 4 "passing" direct lines and 16
evidence_ctx findings were that artifact. The map now applies to every line without
`args=`/`ipa=`. A live-in scan of all wave-1 ROM bodies (registers read before written, linear
from entry, vs the signature's o32 registers) found three unmapped IPA functions, added to
`tools/port/data/argmaps.txt`: `func_800DCCE0 a1,a2`, `func_800A9710 t4,a0,t0`,
`sound_update_channel t0` (all agree with the right plumbing).

**evidence_ctx round 2** (`tools/port/evidence_ctx.py --mode both`, every VACUOUS and every
V1 function below V2; 285 functions got lines, 938 lines in `test/cases_gate_evidence.txt`).
Findings (C != ROM on a candidate), all diagnosed: NaN-only (`func_800ACFF8` ×24,
`menu_load_options` ×3, oracle-checked `xfail=NAN`), `func_800DCCE0` ×16 (IPA artifact, above),
`func_800A1644` (STACKOOB, fixed by pinning), `func_800CCB40` (LIVEINV0),
`car_stats_display` (case-level VARARGS: with nargs > 0 the variadic words come from the
caller's o32 stack in the ROM and from the shadow frame in the port — a real defect for callers
with extra arguments, e.g. HUD messages; port.py varargs model, **open**).
`--batch <name>` runs the same search through a wave-2 batch's shared-driver evidence oracle
and writes `gamecore/wave2/<batch>/test/cases_gate_evidence.txt`, which `w2_evidence.sh` adds
to that batch's evidence case set.

**Wave-2 mutation** (`tools/port/mutgate_w2.py`, 8/function, executed lines, through the
shared driver): loop 185/259 = 71 %, ui 96/171 = 56 %, vehicle 215/317 = 68 %,
world 100/155 = 65 %. `report.py` reads `wave2-<batch>/*/evidence/mutation_gate.json`, so
wave-2 V3 is measured now (was 0 by construction).

**VACUOUS split** (`report.py`): 154 of the wave-1 VACUOUS are ROM no-effect bodies (void, no
store, no call; 151 are `jr ra; nop`) — no context can ever make the ROM write; the remaining
VACUOUS need a context where the ROM writes (or a varying return).

**Numbers** (runs of 2026-11-08, `GC_BUILD_DIR=/tmp/gatefix-build`, archived dumps, 0 case lines
skipped; default `gamecore/ported/test.sh`: 34,719 differentials agree, 70 listed disagreements,
1,059 INVALID; `mutgate.py --per 8` 30 min; wave-2 batch `test.sh` re-run with their evidence
lines):

| part | ported | VALIDATED (V2+) | V1 only | V2 | V3 | VACUOUS | FAIL | KFAIL | UNTESTED |
|---|---|---|---|---|---|---|---|---|---|
| wave1 | 930 | **482** (was 319) | 195 | 155 | 327 | 236 (was 278) | 0 | 12 | 5 |
| wave2/loop | 63 | 26 (was 16) | 31 | 20 | 6 | 1 | 0 | 1 | 4 |
| wave2/ui | 50 | 4 (was 3) | 28 | 3 | 1 | 6 | 0 | 0 | 12 |
| wave2/vehicle | 49 | 5 | 41 | 2 | 3 | 3 | 0 | 0 | 0 |
| wave2/world | 46 | 9 | 34 | 5 | 4 | 3 | 0 | 0 | 0 |
| wave2/musyx (not this lane's; no run in this build dir) | 457 | — | | | | | | | 457 |

Wave 1: V1+ 635 -> 677; mutation over all VALIDATED wave-1 functions 3,157/3,794 = 83 %,
428/620 functions >= 80 %; gameplay-critical 940/1,132 = 83 %. Of the 236 VACUOUS, 154 are ROM
no-effect bodies; 82 need a context. The 5 UNTESTED: `func_8008D084` (every context a misaligned
pointer), `func_800CBF2C` (context port, no reachable state), `menu_confirm_dialog`,
`menu_item_value_get`, `wheel_params_set` (no case line). Wave-2 V1-only -> V2 is limited by
real contexts: the one-perturbation search kept few lines there (loop 66, ui 4, vehicle 2,
world 4) because most survivors need a state the captured sessions never reach.

Open: port.py varargs model (`car_stats_display` with extra args); `audio_frame_sync` allocate
path (needs an OS-level harness: PI DMA + message queues); `func_80098FB8` (loop) evidence lines
are re-findable now that `audio_pitch_adjust`'s s0 map exists (rerun `evidence_ctx.py --batch
loop --names func_80098FB8`); new real captures for the wave-2 V1-only functions.

## 14. Port hygiene and new evidence (ported lane, batch 8)

Build dir `GC_BUILD_DIR=/tmp/ported-build6`, `M64CTL=$PWD/dumps/m64ctl`. All suites green:
`gamecore/ported/test.sh` (production smoke 1483/1483, regcheck 0 errors, oracle 0 FAIL, 34,812
agreeing differentials), `gamecore/ported/shims/test.sh` (35 PASS, smoke 220/220, chains incl.
`race_init`), `gamecore/wave2/{loop,ui,vehicle,world}/test.sh` (0 FAIL, xchecks pass),
`gamecore/wave2/musyx/test.sh` (run read-only for the count).

### 14.1 func_800C813C "ii" folded into the loop batch

The integration override of docs/073 sec. 4 is now the batch's own hand fix
`gamecore/wave2/loop/overrides/func_800C813C.c` (choice.txt `override`; gen/registry.c and
gen/sources.mk as `gen.py select` writes them — the select run's re-stamping of 46 unrelated gen
files by port.py 1.4 was reverted to keep their mutation shas). The 40 designed a0/a1 lines moved to
`gamecore/wave2/loop/test/cases_designed.txt`, passed by `loop/test.sh` to the shared-driver
evidence step. `gamecore/ported/overrides/wave2/loop/func_800C813C.c` is deleted; `w2ovr.sh` reports
0 integration overrides (`test/cases_w2ovr.txt` keeps only its header). Result: func_800C813C
PASS 60/60 VALIDATED (V1: 7/22 ROM branch outcomes; mutation 4/8).

### 14.2 Evidence names for misnamed registry entries

`tools/port/data/names.tsv` (PART ADDR SYMBOL NAME # evidence) is the one table; the decomp symbol
names stay evidence for boundaries only. 23 rows; names follow the validated hand port of the
owning lane at the same address where one exists:

| addr | was | now | evidence |
|---|---|---|---|
| 0x800ACA9C | handbrake_apply | coll_quad_find | docs/044 1.2: climb QNode.next to the node containing (x,y), descend via 0x800AC9BC; the wheel ground query's collision-poly fetch |
| 0x800BCEE4 | camera_collision_avoid | contact_impulse | docs/067 (physics/pa_contact_impulse.c) |
| 0x8009DC50 / DD18 / DD88 | track_collision / _edge / _wall | scene_chain_visible / scene_node_visible / scene_walk | docs/044 1.1, docs/065: render scene walker, no collision |
| 0x800C6AA0 | entity_update | wheel_force | docs/067, docs/044 1.2 |
| 0x800C2BE0 | camera_scene_manager | race_stunt_frame | docs/066, docs/048 |
| 0x800EC2F8 | world_physics_tick | race_init | docs/066 |
| 0x800D1CE0 | car_setup_confirm | race_finish_place | docs/066, docs/043 |
| 0x800F93A0 | render_large_objects | race_drone_catchup | docs/066 |
| 0x800CF290 | menu_video_settings | matrix_renormalise | docs/067 |
| 0x800CED3C | menu_audio_settings | car_car_contact | docs/067 (phase A tail) |
| 0x800D24C8 | race_countdown_display | race_passed_checkpoint | docs/066, docs/043 |
| 0x800ECC18 | world_gravity_apply | race_distance_update | docs/066, docs/043 |
| 0x800EC0DC | race_init_helper | race_frame_players | docs/066 |
| 0x800E2A64 | object_update_full | car_physics_pipeline | docs/067 sec. 2, docs/040 A.3 |
| 0x8009C8F0 | particle_system | track_geometry_process | docs/044 1.1 (the symbol_addrs name is right, the matched C symbol is not) |
| wave-2 ui 0x800D3B28 / 0x800A377C / 0x800FBF88 | stunt_combo_display / track_render_process / countdown | race_respawn_place / pak_manager / race_state_update | docs/066, docs/048 |
| wave-2 vehicle 0x800C6404 / 0x800FA9B4 / 0x80096734 | camera_victory / render_viewport_init / entity_lod_select | wheel_pre_pass / race_frame_update / dl_relocate | docs/067, docs/066, docs/044 |

- **Applied: the 17 wave-1 rows** (`tools/port/rename.py`, idempotent): port files and their
  identifiers (`tools/port/names.py canon()`; decomp references — `src/...` paths, `file.c:symbol`
  — are kept), registry.c / sources.mk / manifest.json, fninfo.tsv, every gating case / map / data
  file (test/, coverage/, tools/port/data/*.txt), the mutation archive keys, and the
  `pp_lookup_name` roots of the shim tests. `functable.json` stays keyed by the decomp symbol (port.py
  resolves symbols through it, unmodified) and carries `name`; `gen_all.py` ports the symbol and emits
  it under the name, `functable.py` re-applies names.tsv, `discover.py` keys by name. Checked: a full
  `gen_all.py` run reproduces every gen/ source byte for byte. `romslots.txt` (a port.py input) stays
  keyed by symbol. Other ports' `pp_call` labels are diagnostic strings of their own sources and were
  not touched (that would change their evidence). The 14 renamed ports with mutation entries were
  re-measured by `mutgate.py --names` (54/76 killed), not re-stamped: wave-1 V3 stays 327 -> 333 below.
- **Recorded, not applied: the 6 wave-2 rows.** Their batches key ~10 more artefacts by inventory name
  (selection.json, emu session targets, triage.json, unvalidated/registry_all.c, hand/ wrappers of
  tools/port2); they belong with the next regen of each batch (`tools/port2/batches/<b>.txt` column 2).

### 14.3 States of the booted game (tools/port/bootcap.sh)

`tools/port/bootcap.c` boots the decompiled game exactly as `tools/playable/run` (its source list is
read from that script; tools/playable is not edited), writes the 8 MB mirror at chosen fields and the
ports the run enters (`pp_port_reach_hook`, a NULL-default observer added to `rt/pp_registry.c`
`pp_run_port`). Archived in `dumps/ported/boot/`: 24 states (title 300/800, race-script
150..2399 incl. players screen 430/600/1200/2399, menu_audio / menu_options / menu_video, battle
1200, attract 200/400/580/598/600) and `<script>.reach.txt` (title 345 ports reached, menus ~525,
race 517). Union: 541 ports; 113 of them in this lane's parts (wave 1 + loop/ui/vehicle/world) were V1-only, VACUOUS or UNTESTED (musyx: audio lane).
These are starting states only: ROM code and C port run from the identical state.

### 14.4 Real captures on the new states (tools/port/newcaps.py)

For every VACUOUS / V1-only function (wave 1: `$GCB/ported/report.tsv`; `--batch B`: the batch's
evidence report, its oracle, options and IPA map): `survey` finds capture parents on the new states
(`dumps/ported/boot`, `dumps/physai/walls`, `dumps/physai/race`, `dumps/render/live`), every
candidate runs ROM vs C (`oracle -S`), and a line is kept only if the port agrees and it adds
evidence the function lacked (ROM-written bytes / new ROM branch outcomes / a second dump),
greedily over the function's existing lines. Output `test/cases_gate_newcaps.txt` per part, gating
(wave 1 via gather_cases' `cases_gate*` glob, wave 2 via `w2_evidence.sh`).

| part | lines | functions | of which on booted-game states |
|---|---|---|---|
| wave1 | 45 | 32 | 2 |
| loop | 24 | 8 | 3 |
| ui | 19 | 10 | 2 |
| vehicle | 25 | 15 | 3 |
| world | 13 | 6 | 1 |

Level changes: wave 1 `car_car_contact`, `entity_transform_calc`, `func_8008B640`, `func_80091B00`,
`func_800950AC`, `func_800B2BDC` V1 -> V3, `entity_collision_detect`, `func_800C4180`,
`resource_type_select` V1 -> V2; loop `func_800E847C` -> V3, `func_800E7FA0` -> V2,
`func_80108F40` VACUOUS -> V1; ui `mode_select_input` VACUOUS -> V2, `func_800DFBA0` VACUOUS -> V1;
vehicle `func_8010E8B4` -> V3, `func_800E4B58` -> V2. Mutation measured for every newly V2 function.

**Finding (fixed): wave-2 ui `menu_controller_remap` 0x800CF69C** (a misnomer: the per-frame car
reset check run from race_frame_update 0x800FA9B4). On 9 emulator battle / track-2 states the ROM
writes 38 B (vehicle+1740 state = 1, then 0x800C54F0's re-placement), the port 0 B. The chosen
attempt bounds its car loop by the s8 at **0x80152544**; the ROM reads **0x80152744**
(0x800CF744 `lui v1,0x8015` / 0x800CF748 `lb v1,0x2744(v1)`, the car count every other port reads).
0x80152544 is 0 on race states, so the loop never ran: no car was ever reset. Fixed as
`gamecore/wave2/ui/overrides/menu_controller_remap.c` (copied to gen/ as choose.py does): PASS on all
old lines + 3 kept new lines (still V1: branch outcomes). The second candidate finding,
`mode_select_input` on track-2 states, was this tool's own error (capture lines without the
function's IPA map s0,f12,f28; newcaps now takes `args=` from the function's existing captures,
else the batch's `-a` map) — with the map it agrees and is V2.

What the zero-argument survey cannot give: the 236 wave-1 VACUOUS (154 are `jr ra` / no-effect
bodies; pure float helpers such as func_8008C680/8008C720 atan pieces return a value but call a
helper, so the return-only rule does not apply) gained nothing; the reached parents call them with
the same early-out arguments.

### 14.5 Count and boot gate

`python3 tools/port/report.py` (default scripts, this build dir; docs/070):

| | ported | V2+ | V1 only | V2 | V3 | VACUOUS | KFAIL | UNTESTED |
|---|---|---|---|---|---|---|---|---|
| start (after 14.1-14.2) | 1604 | 638 | 466 | 225 | 413 | 346 | 13 | 141 |
| end | 1604 | **652** | 455 | 231 | **421** | 343 | 13 | 141 |

`tools/playable/run --modes` frames before the first own stub, start -> end (the boot lane's players
screen landed meanwhile; first own stub moved 0x8039842C -> 0x80394DD8, same field):

| mode | start | end |
|---|---|---|
| title (900 fields) | 439, 0 stubs | 439, 0 stubs |
| title_menu / menu_audio / menu_options | 591 / 892 / 892 | 591 / 892 / 892 |
| menu_video | 243 | 243 |
| race / battle / stunt / obstacle | 203 | 203 |
| attract | 291 (DIED field 601) | 291 (DIED field 601) |

### 14.6 Other fixes

- `tools/port/xcheck_w2.sh`: links only the production shim objects (shims/test.sh builds
  `shim_oracle.o` into the same directory; the vehicle xcheck failed to link after a shims run).
- `tools/port/w2_evidence.sh`: adds `test/cases_gate_newcaps.txt` like `cases_gate_evidence.txt`.

### 14.7 Open

- attract DIES at field 601 (state 4 -> 8) inside the ui port `playgame_state_change` 0x800CA3B4
  after `func_80095EF4` returns (NULL record + 12). States 598/600 archived
  (`dumps/ported/boot/attract_f00598/600.bin.gz`); a direct call with 0x801174B4 poked to 8 makes the
  oracle process itself die (fatal pp_fault outside the guarded run) — the next step is a capture
  under the real caller. Pre-existing (same field at the start of the batch).
- the 6 wave-2 renames (14.2); perturbation rounds (`evidence_ctx.py`) seeded from the new real
  contexts instead of the 8 reference fixtures.

## 15. Per-case C-side time limit, rename fixpoint (fixport, 2026-11-10)

- **Watchdog** (`rt/mipsi.c`, docs/073 sec. 13.3): every oracle linking the rt interpreter
  fails an armed C run (`pp_fault_jmp` set) after `PP_CASE_SECONDS` of CPU (default 60, 0 =
  off) as a CAND fault "oracle watchdog: ..." and continues with the next case; the count
  restarts at every driver-level (REF) mipsi_call. An infinite-loop mutant is therefore killed
  by FAIL within the limit instead of hanging until the mutation pass's subprocess timeout
  (300–1800 s; the 15-minute hang of the audit). Self-test `test/wd_selftest.c` in `test.sh`.
- **regcheck** (docs/073 sec. 13.2): fewer-argument CALLSIG lines are never allow-listable;
  inlined routine copies (INLSIG) are checked against the dispatch signature.
- **rename.py --check** in `test.sh` (docs/073 sec. 13.4): the evidence names (sec. 14.2) are
  at their fixpoint; a second run changes nothing.
