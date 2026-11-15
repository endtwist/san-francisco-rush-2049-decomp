# 070 — project count (one table, default scripts)

Refreshed by the ported lane, batch 8 (docs/059 sec. 14). Every number comes from the default scripts
in one build dir, no hand edits:

```
export GC_BUILD_DIR=/tmp/ported-build6 M64CTL=$PWD/dumps/m64ctl
sh gamecore/ported/test.sh                       # wave 1
for b in musyx loop ui vehicle world; do sh gamecore/wave2/$b/test.sh; done
python3 tools/port/report.py --md docs-table.md   # V3 from tools/port/data/mutation/*.json (sha-stamped)
```

```
PROJECT: 1604 ported functions (wave 1 + wave 2) | 652 VALIDATED (V2+: >=80% ROM branch outcomes, >=2 dumps) | by level: V1 only 455, V2 231, V3 421 | 343 VACUOUS | 0 FAIL | 13 KFAIL | 141 UNTESTED
```

Start of this batch (same command, after the two hygiene steps of docs/059 sec. 14.1-15.2, which change no level): 1604 ported | **638** VALIDATED
(V2+) | V1 only 466, V2 225, V3 413 | 346 VACUOUS | 0 FAIL | 13 KFAIL | 141 UNTESTED. (docs/073's
1602 / 632 / 412 was the batch-6b tree; the audio lane's musyx batch has since grown to 466 ports.)
Delta: +14 V2+, +8 V3, -3 VACUOUS (docs/059 sec. 14: real captures on the new states, one port bug
fixed). The musyx row is the audio lane's tree as of this run (their test.sh, this build dir).

| part | ported | VALIDATED (V2+) | V1 only | V2 | V3 | VACUOUS | FAIL | KFAIL | UNTESTED |
|---|---|---|---|---|---|---|---|---|---|
| wave1 | 930 | 491 | 186 | 158 | 333 | 236 | 0 | 12 | 5 |
| wave2/musyx | 466 | 112 | 137 | 40 | 72 | 97 | 0 | 0 | 120 |
| wave2/loop | 63 | 28 | 30 | 21 | 7 | 0 | 0 | 1 | 4 |
| wave2/ui | 50 | 5 | 29 | 4 | 1 | 4 | 0 | 0 | 12 |
| wave2/vehicle | 49 | 7 | 39 | 3 | 4 | 3 | 0 | 0 | 0 |
| wave2/world | 46 | 9 | 34 | 5 | 4 | 3 | 0 | 0 | 0 |
| **total** | 1604 | 652 | 455 | 231 | 421 | 343 | 0 | 13 | 141 |

| subsystem | ported | VALIDATED (V2+) | V1 only | V2 | V3 | VACUOUS | FAIL | KFAIL | UNTESTED |
|---|---|---|---|---|---|---|---|---|---|
| unknown | 603 | 242 | 147 | 83 | 159 | 161 | 0 | 1 | 52 |
| audio | 387 | 123 | 99 | 47 | 76 | 86 | 0 | 5 | 74 |
| physics | 100 | 53 | 28 | 19 | 34 | 17 | 0 | 1 | 1 |
| frontend | 86 | 31 | 19 | 11 | 20 | 29 | 0 | 0 | 7 |
| game_loop | 60 | 28 | 20 | 15 | 13 | 11 | 0 | 1 | 0 |
| objects | 49 | 23 | 20 | 8 | 15 | 4 | 0 | 2 | 0 |
| race | 41 | 22 | 15 | 3 | 19 | 4 | 0 | 0 | 0 |
| modes | 40 | 14 | 15 | 8 | 6 | 6 | 0 | 0 | 5 |
| render | 40 | 22 | 16 | 10 | 12 | 2 | 0 | 0 | 0 |
| track | 36 | 20 | 10 | 6 | 14 | 6 | 0 | 0 | 0 |
| camera | 35 | 15 | 16 | 3 | 12 | 3 | 0 | 1 | 0 |
| ai | 30 | 15 | 10 | 4 | 11 | 5 | 0 | 0 | 0 |
| input | 29 | 15 | 11 | 6 | 9 | 2 | 0 | 0 | 1 |
| effects | 16 | 5 | 11 | 1 | 4 | 0 | 0 | 0 | 0 |
| memory_res | 15 | 6 | 3 | 4 | 2 | 4 | 0 | 2 | 0 |
| inflate | 11 | 5 | 6 | 0 | 5 | 0 | 0 | 0 | 0 |
| hud | 8 | 2 | 3 | 1 | 1 | 2 | 0 | 0 | 1 |
| math | 7 | 5 | 2 | 1 | 4 | 0 | 0 | 0 | 0 |
| multiplayer | 5 | 1 | 3 | 0 | 1 | 1 | 0 | 0 | 0 |
| battle | 4 | 3 | 1 | 1 | 2 | 0 | 0 | 0 | 0 |
| boot_sched | 2 | 2 | 0 | 0 | 2 | 0 | 0 | 0 | 0 |
| **total** | 1604 | 652 | 455 | 231 | 421 | 343 | 0 | 13 | 141 |

Mutation evidence: every part reads the repo archive `tools/port/data/mutation/<part>.json`
(wave1 677 entries, loop 57, musyx 234, ui 34, vehicle 46, world 43; 0 stale). A port whose
source changes loses its V3 until `tools/port/mutgate.py` / `mutgate_w2.py` measures it again
(the 14 renamed wave-1 ports of docs/059 sec. 14 were re-measured, not re-stamped).

## 2026-11-11 — batch 11, tooling lane (docs/080 sec. 8)

Fresh build dirs, default scripts, no hand edits:

```
export M64CTL=$PWD/dumps/m64ctl
GC_BUILD_DIR=/tmp/tool-base sh gamecore/run_all.sh --only ported,wave2/musyx,wave2/loop,wave2/ui,wave2/vehicle,wave2/world   # before
GC_BUILD_DIR=/tmp/tool-g1 sh gamecore/run_all.sh                                       # after (the gate), then
(the gate run_all.sh above ran after every feed of this batch, so its ported + wave2 reports are final)
GC_BUILD_DIR=/tmp/tool-g1 python3 tools/port/report.py --md ... --tsv /tmp/tool-g1/evidence.tsv
```

```
before (/tmp/tool-base, start of batch 11 = the batch-10 headline):
PROJECT: 1604 ported | 802 VALIDATED (V2+) | V1 only 384, V2 301, V3 501 | 265 VACUOUS | 0 FAIL | 13 KFAIL | 140 UNTESTED
after (/tmp/tool-g1):
PROJECT: 1604 ported | 803 VALIDATED (V2+) | V1 only 383, V2 281, V3 522 | 265 VACUOUS | 0 FAIL | 13 KFAIL | 140 UNTESTED
```

| part | ported | VALIDATED (V2+) | V1 only | V2 | V3 | VACUOUS | FAIL | KFAIL | UNTESTED |
|---|---|---|---|---|---|---|---|---|---|
| wave1 | 930 | 571 | 141 | 193 | 378 | 201 | 0 | 12 | 5 |
| wave2/musyx | 466 | 162 | 124 | 54 | 108 | 60 | 0 | 0 | 120 |
| wave2/loop | 63 | 33 | 25 | 16 | 17 | 0 | 0 | 1 | 4 |
| wave2/ui | 50 | 10 | 25 | 6 | 4 | 4 | 0 | 0 | 11 |
| wave2/vehicle | 49 | 12 | 37 | 6 | 6 | 0 | 0 | 0 | 0 |
| wave2/world | 46 | 15 | 31 | 6 | 9 | 0 | 0 | 0 | 0 |
| **total** | 1604 | 803 | 383 | 281 | 522 | 265 | 0 | 13 | 140 |

Delta +1 V2+, +21 V3, VACUOUS unchanged. All 22 level changes, each with its mutation record:
- V2 -> V3, wave-2 functions from the same `mutgate_w2.py` run (the body fix that first measured hand overrides):
  hand overrides (`overrides/`): loop entity_iterate 5/5, func_800EB028 7/8, func_8010A53C 8/8, func_8010B9C8 5/5;
  world particles_update 7/8, best_times_display 8/8, func_800E762C 8/8, func_8010221C 7/8.
  Generated ports (`gen/`, not hand overrides; the record's `src` in `tools/port/data/mutation/wave2-*.json`):
  loop func_800979A0 6/7 (`gamecore/wave2/loop/gen/func_800979A0.c`), ui func_80101D84 7/7, world
  object_bytes23_sum 1/1, musyx func_80011D24 1/1, func_80015318 1/1, func_8001785C 7/8.
  ui mode_select_input 5/6 is `gamecore/wave2/ui/unvalidated/mode_select_input.c` (not linked into the game; the
  shipped owner of 0x800DFB08 is `race/rf_sound.c` `rf_layer_update`, docs/082 sec. 1.7).
- V2 -> V3, wave 1 re-measured in a fresh build (the walls 0/0 archive entries were stale-build link errors):
  camera_reset 6/7, func_800D0AA0 8/8, steering_apply 4/5, func_800D1248 6/7, func_8008B424 5/6, audio_channel_alloc 5/6.
- V1 -> V2: func_800F56E0 (a 3P track-race capture, misc_race3p).

Gate (`cd gamecore && GC_BUILD_DIR=/tmp/tool-g1 sh run_all.sh`, 13:19): 21 pass, **1 fail**, 1 skip. The fail is
`race`: `first_frame_keys` reports 46 key-structure mismatches. Another lane's uncommitted work causes it:
`tools/gate/playable_keys_known.txt` lost its two `slots+0x10` lines, and `tools/playable/run.c` and
`gamecore/race/test.sh` are modified. This lane touches none of those files. The real `gamecore/ported/test.sh`
passes in that run, and report.py over it gives the same count as above. (An earlier run of this batch failed
`ported` at the registry conflict check: fe10 and raceframe registered 0x800C0AC0 / 0x800C04CC / 0x800C00E0 twice.
The other lanes have since resolved it.)

## 2026-11-11 — batch 11, integration pass (EMPTY class, 0x800C0AC0 registered)

`cd gamecore && GC_BUILD_DIR=/tmp/int11-g1 sh run_all.sh` (22 pass, 0 fail, 1 skip), then
`GC_BUILD_DIR=/tmp/int11-g1 python3 tools/port/report.py --tsv /tmp/int11-g1/evidence.tsv`:

```
PROJECT: 1604 ported | 803 VALIDATED (V2+) | V1 only 383, V2 281, V3 522 | 152 EMPTY (verified) | 114 VACUOUS | 0 FAIL | 13 KFAIL | 139 UNTESTED
done = V3 + EMPTY = 522 + 152 = 674 (docs/056 sec. 9)
```

| part | ported | VALIDATED (V2+) | V1 only | V2 | V3 | EMPTY | done (V3+EMPTY) | VACUOUS | FAIL | KFAIL | UNTESTED |
|---|---|---|---|---|---|---|---|---|---|---|---|
| wave1 | 930 | 571 | 141 | 193 | 378 | 149 | 527 | 52 | 0 | 12 | 5 |
| wave2/musyx | 466 | 162 | 124 | 54 | 108 | 3 | 111 | 58 | 0 | 0 | 119 |
| wave2/loop | 63 | 33 | 25 | 16 | 17 | 0 | 17 | 0 | 0 | 1 | 4 |
| wave2/ui | 50 | 10 | 25 | 6 | 4 | 0 | 4 | 4 | 0 | 0 | 11 |
| wave2/vehicle | 49 | 12 | 37 | 6 | 6 | 0 | 6 | 0 | 0 | 0 | 0 |
| wave2/world | 46 | 15 | 31 | 6 | 9 | 0 | 9 | 0 | 0 | 0 | 0 |
| **total** | 1604 | 803 | 383 | 281 | 522 | 152 | 674 | 114 | 0 | 13 | 139 |

**EMPTY (verified)** (`tools/port/empty.py`, joined by report.py; owner rule docs/056 sec. 9): 164 registered
functions have a ROM body of exactly `jr ra; nop` (ROM bytes: boot segment linear, game image / overlays inflated from
the cartridge). 152 are EMPTY: empty C body, registry ret 'v', and no caller reads v0 / f0 after the call. The scan
covers 9,463 `jal` / `j` sites of boot, game, ovl_a and ovl_b (2,596 of all jal sites read v0 / f0, so the scanner
does see reads), recursing into a caller when v0 / f0 reach its `jr ra`; when an address is taken as data it also
requires every one of the 98 `jalr` sites to be clean (none of the 152 is address-taken). 147 of the 152 have no call
site at all and no address reference (dead code in the shipped image), 5 have callers that all overwrite v0 / f0 before
any read. 151 were VACUOUS and 1 UNTESTED (wave2/musyx), so VACUOUS 265 -> 114 and UNTESTED 140 -> 139.
Disqualified (12, all for the C side, none by a caller): registry ret 'i' on a void ROM body: func_80097468,
func_800AC660, func_800B4AE8, func_800B4AF0, func_800B4AF8, func_800BAF90, func_800E79F0; C body not empty:
func_800AB7D0, func_800C15FC, func_800D18C8, func_800D52CC, func_800E7D04 (worklist: these ports disagree with a
2-instruction ROM body).

V2+ 803 and V3 522 are unchanged by this pass (the 0x800C0AC0 trio is a lane hand port, not a report.py row; its
evidence: docs/076 sec. 11.1 + docs/082 sec. 1.4).

## 2026-11-11 — batch 11 close-out (audit, independent gates)

Independent audit of the batch's claims found no correctness bug. It found three recording errors, all fixed:
- The 0x800C0AC0 failure description was backwards (docs/082 sec. 1.4).
- The anim/pos/orient mutation rows measured the deleted rf_anim.c. They have been re-measured on the shipped fe10_attract.c: 88.5 / 87.2 / 82.8 %. The 0x800C00E0 figure is 82.8 % under the sec. 1.3 rule that excludes pp_call argument-count mutants, and 79.6 % without that rule.
- Lane V3s were missing from the coverage data. The shipped hand registration now wins over non-shipped twins.

Coverage counts after the fixes (tools/coverage, whole inventory of 2,130 functions):

| count | value |
|---|---|
| V3 | 578 |
| EMPTY | 152 |
| done (V3 + EMPTY) | 730 |
| VACUOUS | 111 |
| LANE | 136 |
| entered gaps | 881 |

The report.py project count (V3 522) still counts the non-shipped wave2/ui `mode_select_input` copy.

Independent gate re-run:

| gate | result |
|---|---|
| gamecore run_all | 22 pass / 0 fail / 1 skip |
| --modes | PASS: 0 stubs in every mode |
| app_selftest | ALL PASS |
| no_rom --strict | PASS: 0 ROM reads |
| playable_keys | PASS: 3 runs, 0 mismatches |
| sbs gate | FAIL (expected): frames 0..378 clean, first divergence 379 (loader queue validCount 0x80156BB8) |

Two gate-script bugs were found and fixed:
1. `tools/gate/no_rom.sh` runs under `sh`, which is POSIX mode. There, `VAR=x sbx ...` (sbx is a shell function) leaves VAR set after the call. As a result, `RUSH_GUARD_CODE=1` from the modes step leaked into the app self-tests, and every app venue start failed. The calls are now `sbx env VAR=x cmd`. The gate passed in the integration pass only because it was run under bash.
2. `tools/playable/modes_verdict.py` skipped rows with an empty `states` column. A run where every mode failed to boot (a stale default resources folder) was therefore reported as PASS. Such rows now FAIL.

Latent issue, batch 12: under the code guard, the app's forked venue-start child cannot write guarded (PROT_NONE) mirror pages to its pipe.

Follow-ups, batch 12:
- Wave-1 V3 generated ports that have a hand adapter registered at the same address. Production runs the adapter, so the V3 credit may belong to code that does not run.
- Single-mutant (1/1) V3s. Consider a minimum mutant count.
- 147 of the 152 EMPTY functions are unreferenced dead code; consider reporting them separately.

## 2026-11-11 — batch 12, integration pass

Lanes: docs/084 (app), 085 (tooling), 086 (audio), 087 (frontend), 088 (core), 089 (sbs); owner decisions docs/056 sec. 9.

**Landed.**
1. Frontend leftovers: `dumps/fe12/bxmut.sh` and `femut.sh` both wrote `ALLDONE`; `fill_docs.py` + `lane_evidence.py` run
   (docs/068 35 battle rows, docs/076 sec. 11.1.2 35 fe10 rows). The shared-body runs `pickup_respawn 90B10 / 90D38`
   hit their 3600 s timeout and wrote nothing: 0x80390B10 / 0x80390D38 rest on their wrappers' 10/10 only.
2. Patches: `dumps/tooling12/worklist-dead.patch` (worklist.py drops dead.tsv functions and counter blind spots; on the
   current gaps 3 blind spots dropped, 0 dead: gaps.tsv already excludes them) and `dumps/core12/lane_evidence-docs078.patch`
   (crash_detect 0x800E0B20, crash_wreck_timer 0x800D138C, crash_effect_spawn 0x8008EA10 now V3 lane claims from docs/078 sec. 4).
3. Parallelism: every default-to-ncpu knob in the gate path is now `min(ncpu, GC_MAX_JOBS)`, `GC_MAX_JOBS` default **4**:
   `tools/port/w2_evidence.sh` (`W2_EV_JOBS` still overrides), `gamecore/wave2/{ui,vehicle,world,musyx,loop}/test.sh`
   (musyx keeps `W2_JOBS`), `gamecore/ported/{test.sh,stubs.sh,test/w2ovr.sh,shims/test.sh}` (ported keeps `JOBS`; its
   `mutgate.py --jobs` follows), the `--jobs` defaults of `gamecore/{boot,frontend,physics,race}/test/mutate_*.py`, and
   `tools/port/{mutgate,mutgate_w2,evidence_ctx,discrim,gen_all,newcaps}.py`. Set `GC_MAX_JOBS=N` for a dedicated machine.
4. `tools/playable/run` rebuilds `run_bin` (and `run_discover`) when any header the sources include changes (`cc -MM`:
   `tools/sbs/sbs_runner.h`, `sbs_common.h`, `boot.h`, ...; fixed list as fallback).
5. **HWONLY** (docs/056 sec. 9; narrowed by the batch 12 audit, see "Audit fix" below). `tools/port/hwonly.py scan`
   writes the single exclusions file `tools/port/data/hwonly.tsv` (addr, branch_pc, outcome, reason, method) for every
   function in an uncovered-branch list of the gate run (wave 1, the five wave-2 batches — `w2_evidence.sh` now passes
   `-C` — and fe10). A row is either a hardware status the emulator never produces (`hwreg`: the condition traces only
   to PI_STATUS / SI_STATUS / SP DMA / AI_STATUS loads masked to busy/error bits; none in an evidence denominator so far)
   or a compiler trap check whose triggering condition is **provably unreachable**: IDO's `break 7` (divisor == 0), its
   overflow test (divisor == -1) and `break 6` (numerator == INT_MIN) outcomes are only *candidates*; `hwonly.py`'s
   Prover (a forward abstract interpretation of the function: per register a signed interval, a non-zero flag and the
   pcs the fact rests on; branch outcomes refine the tested registers; calls clobber the caller-saved registers; jump
   tables flow everywhere) keeps one only when the outcome's edge is infeasible on every path, and writes the proof
   into the row: method `trap-break/<P>` / `trap-ovf/<P>` with P = `const` (e.g. "$a2 = 10 (set at 0x800EFAC4)"),
   `guard` (a dominating branch, e.g. "$v1 != 0 (guard 0x800FE644)"), `range` (e.g. "$t2 in [0, 65535] (lhu at ...)",
   never -1) or `arm` (inside a proven-infeasible arm), plus `arm` rows for the branches reachable only through them.
   Data-dependent checks are not rows (they stay in the denominator). `scan` drops (and reports) any row whose
   outcome an oracle run covered: none. Accounting: `report.py` excludes a tagged outcome only when that run's oracle
   `-C` list names it uncovered and prints "V3 = n (m HWONLY excluded)"; `evidence.tsv` gains `hwonly`, `hw_contra`,
   `level_shown`; `tools/coverage/reachmap.py` reports the HWONLY count (reachmap.md, `hwonly_live`);
   `dumps/fe12/rows.py` applies it to the fe10 rows. Mutation: the wave-1/2 passes mutate executed C lines only, and
   the trap checks have no C counterpart, so no mutant sits in a tagged arm. Cheap forcing instead of exclusion:
   `oracle_fe10.c` gained `spin=N` (as `oracle_load.c`): the gfx-task count 0x8002EB70 drops at its N-th read, so the
   busy-wait outcomes run; designed cases for `tf_snd_release`. Candidates: `tf_snd_release` V1 -> **V3** (6/6 outcomes
   by forcing, mutation 10/11), `tf_light` V1 -> **V3 (16 HWONLY excluded)** (14/14, 60/60; proofs: divisor $a2 = 10,
   numerator in [-255, 255]). `tracksetup_models` is **V1** (74/95 = 77.9 %: 1 proven row; the integration pass had
   excluded 16 data-dependent outcomes and shown V3). No loader or controller function qualifies: their uncovered
   outcomes are not status tests.

   **Audit fix (batch 12).** The integration pass had tagged every IDO divide check (452 rows: `trap-break` 256,
   `trap-ovf` 105, `arm` 91) although whether a divide check fires depends on data; the divisor == -1 outcome is an
   ordinary division (the oracle even covered it in func_8009F058 @0x8009F2F8), and 6 tagged outcomes were covered.
   Now **272 rows in 30 functions**:

   | method | rows | proof |
   |---|---|---|
   | trap-break/const | 65 | the divisor is a constant != 0 (or the numerator a constant != INT_MIN) on every path |
   | trap-break/guard | 25 | a dominating branch excludes 0 (`bnez`/`beql`/`blez` ... on the path, or an earlier check of the same divisor whose `break` ends execution) |
   | trap-break/range | 17 | the value range of the definitions excludes it (e.g. `lhu`+1 in [1, 65536]; an `lhu` numerator is never INT_MIN) |
   | trap-break/arm | 45 | the `break 6` test inside a proven-infeasible divisor == -1 arm |
   | trap-ovf/const | 34 | divisor constant != -1 |
   | trap-ovf/guard | 12 | divisor != -1 by a dominating guard |
   | trap-ovf/range | 14 | divisor range excludes -1 (e.g. `lhu`, `andi`) |
   | arm | 60 | the other outcome of those `break 6` tests (reachable only through a proven row) |
   | hwreg / written | 0 | — |

   Not proven (data-dependent, back in the denominator): 104 `break` outcomes and 45 divisor == -1 outcomes, among
   them the audit's samples func_800230B0 @0x8002315C, func_8001B154 @0x8001B188, func_80023564 @0x800236CC,
   audio_update_a @0x800F4EA8, stat_race_update @0x800FE620, func_80109A60 @0x80109B54, and the covered
   0x80021FE0 / 0x80022E28 / 0x8009F2F8 / 0x8009F344. Levels moved back (`report.py`, `/tmp/int12-g`): V3 -> V1
   audio_update_a, stat_race_update, func_80109A60, func_8001B154, func_800230B0, func_80023564; V2 -> V1
   func_8001897C, func_80022CD4, replay_save_prompt, func_80105480; fe10 lane: tracksetup_models V3 -> V1. Still moved
   by the rule, on proofs (7): func_80010A40 V1 -> V2 (divisor `lhu` range, numerator in [1, 256]), func_80010DD8 V1 -> V2
   (divisor 192), func_80012D18 V1 -> V2 (all four divides by the constant 192, `addiu a0,zero,0xc0` @0x80013644),
   func_8002245C V1 -> V3 (`beql v0,zero` guard @0x80022460), music_control V1 -> V3 ($fp = 88 @0x800B1BF0,
   callee-saved), explosion_effect V1 -> V2 (three divides by the constant 10 @0x800EFAC4), func_801084D4 V1 -> V2
   (divisor 10). The audit had expected func_80012D18 and explosion_effect back at V1: their divisors are constants,
   so their trap outcomes are provably unreachable and stay excluded.

6. Game mode 0x8014A110, verified with `tools/playable/run` (each SELECT MODE item, read in the race): SINGLE RACE 0,
   PRACTICE 1, GHOST RACE 2, CIRCUIT 3, STUNT 4, **OBSTACLE 5**, BATTLE 6 (docs/083 table row and sec. 7.2 #6).
7. func_8008C720's 1/1 record: written by the frontend lane's targeted wave-1 mutgate run (`/tmp/fe12-g`,
   `mutation_gate.fe12_names.json`, 19:57) and claimed in docs/087 sec. 5 (V2 0/1 -> V3 1/1): the designed case
   `cases_gate_fe12.txt` line 34 pokes the 0x8008C680 range constants so atan(+-0) != 0. Valid (source sha matches,
   the case gates); not changed. Caveat: one mutant, killed only on a state with non-game constants.
8. docs/061: new sec. P9 (live renderer only, boot by default, keys, switches), history sections labelled.
9. App cleanup: `Rush2049-Mac/Resources/meshes/` -> `tools/content/meshes/` (`git mv`, 150 files; `paths.MESHES`, the png
   resolution in both `render.py`, every hard-coded path in tools/content*, tools/dc, docs/STATUS); `Rush2049-Mac/Legacy/`
   deleted (906 files). `textures/aliases.json` rebuilt from the new place is byte-identical; test_content --quick 525/0,
   content_stunt 100/0.
10. Owner additions: the app boots by default (old Swift front end + `Sources/RushFrontend` removed; `RUSH_VENUE` quick
   start; audit fix: the default run is the validated `RUSH_BOOT=1` configuration — `GameCore.init` sets `RUSH_BOOT=1`
   before `gcb_init` unless `RUSH_VENUE` / `RUSH_SELFTEST` is set, so the snapshot-path hooks `hi_sp_task` and
   `gc_sound_cmd_attach` are no longer installed on the boot path (the integration pass had them on it); xtrack via `RUSH_VENUE=track1 RUSH_XTRACK=sf` checked); keyboard + gamepad produce every N64
   button (table in Rush2049-Mac/README.md; host toggles moved to F5 / F6).

**Gates** (each its own build dir; `RUSH_XTRACK` unset):

| gate | result |
|---|---|
| `W2_EV_JOBS=3 GC_BUILD_DIR=/tmp/int12-g sh gamecore/run_all.sh` | **22 pass / 0 fail / 1 skip** (ai: no test.sh), 2256 s |
| `GC_BUILD_DIR=/tmp/int12-m tools/playable/run --modes` | **PASS**, 0 stubs in every mode |
| `GC_BUILD_DIR=/tmp/int12-a2 tools/gate/app_selftest.sh` (after the boot/keyboard change) | **ALL PASS** |
| `GC_BUILD_DIR=/tmp/int12-n tools/gate/no_rom.sh --strict` | **PASS**, 0 ROM-image opens/reads, 0 misses |
| `GC_BUILD_DIR=/tmp/int12-k tools/gate/playable_keys.sh` | **PASS**, 3 runs, 14 structures, 0 mismatches |
| `GC_BUILD_DIR=/tmp/int12-sb ... tools/sbs/gate.sh` | **FAIL (expected)**: frames 0..472 clean, first divergence 473 |

**Counts** (`report.py`, `GC_BUILD_DIR=/tmp/int12-g`, after the audit fix): 1604 ported | V2+ 853 | V1 343, V2 259,
**V3 594 (3 HWONLY excluded)** | EMPTY 153 | done 747 | VACUOUS 103 | 0 FAIL | 13 KFAIL | 139 UNTESTED; HWONLY: 251
outcomes excluded in 27 functions, 0 contradicted. (Before the fix: V2+ 863 | V1 333, V2 263, V3 600 (12 HWONLY
excluded) | done 753.)
**Coverage** (`tools/coverage/run_all.sh --evidence`): live inventory 1664 (dead 468 out), V3 659 (4 HWONLY excluded),
EMPTY live 6 / dead 147, done 665, VACUOUS 63, LANE 92, entered 1418 (20 blind spots), gaps 819; HWONLY: 27 live
functions, 259 outcomes. (Before the fix: V3 666 (14 HWONLY excluded), done 672, gaps 813; 45 functions, 397 outcomes.)

**Open.** pickup_respawn shared-body mutation (timed out); sbs divergence at 473; spin cases could also force the gfx
waits of `tf_venue_anim` / `track_leave` / `car_leave`; status-call tracing (a branch on a libultra status function's
return) is not implemented because no evidence function needs it.

## Batch 13 (2026-11-13)

Six lanes (reports docs/095–100). Lanes A and E were cut off by the account's credit limit before handing back;
their reports (docs/095, docs/099) were written before the cut-off and their work is in the tree. Integration done
by hand: applied dumps/b13c/wave2ui_w2cap.patch (the wave2/ui `W2CAP` gate bug reported by lanes B, C, D and F),
dumps/b13b/{lane_evidence-docs096,hwonly-written,empty-b-unconditional}.patch, and the 21 float→int HWONLY rows of
dumps/b13d/hwonly_fpe.patch (merged by hand; it overlapped lane B's rows).

| Gate | Result |
|---|---|
| `W2_EV_JOBS=3 gamecore/run_all.sh` | **21 pass / 0 fail / 2 skip** (ai: no test.sh; track: legacy dumps absent), 1861 s |
| `tools/playable/run --modes` | **PASS**, 0 stubs in every mode |
| `tools/gate/app_selftest.sh` | **ALL PASS** |
| `tools/gate/no_rom.sh --strict` | **PASS** |
| `tools/gate/playable_keys.sh` | **PASS** |
| `tools/sbs/gate.sh` | **FAIL (expected)**: frames 0..472 clean, first divergence 473 |
| `tools/playable/playthru_gate.sh` (new, docs/095) | **FAIL (expected)**, 6 of 6: unported 0x80104704 (high-score entry), 0x80394058 (RECORDS), 0x8039C140 (circuit select), voice_stop 0x800B438C; crashes in ghost (audio handle on the ghost record), stunt results (0x80100D5C from 0x80101D84), 2P battle (osSendMesg on queue 0xBFC0456C) |

**Coverage** (`GC_BUILD_DIR=/tmp/verify13/gc tools/coverage/run_all.sh --evidence`): live 1664, **done 844**
(V3 838, 10 HWONLY excluded; EMPTY 6), V2 196, V1 241, VACUOUS 43, LANE 67, UNTESTED 68, UNPORTED 35, E2E 8,
PLATFORM 115, SHIM 43, NATIVE 4; gaps 645; thin V3 136. (Batch 12: done 665, V3 659.)
`report.py` (all images incl. dead): 1604 ported, V2+ 942, V3 706, EMPTY 153, done 859, VACUOUS 83, 13 KFAIL, 139 UNTESTED.

Per lane: B LANE→V3 63 (docs/096); C battle +7 V3 (docs/097); D audio +39 V3 incl. reverb_setup (docs/098);
E core V2: 38 to ≥80 % kill (docs/099); F core V1/VACUOUS: +34 V3 (docs/100); A playthrough gate + 3 of the 47
post-race-start functions ported to V3, 35 drafts unregistered (docs/095).

**Owner decisions recorded but NOT yet implemented in the tooling** (docs/056 sec. 9, 2026-11-13): NOMUT (no
killable mutant = done), float→int overflow = HWONLY (rows added), never-entered code needs a sanity check only,
constant-trip-count never-taken loop outcomes excluded, no-observable-output functions = done, SHIM = done,
PLATFORM/NATIVE = done as REPLACED. Implementing them is the first batch-14 item; expected effect ≈ +160 (SHIM,
PLATFORM, NATIVE) plus the NOMUT rows.

## Batch 14, item 1 (2026-11-14): the 2026-11-13 owner rules in the tooling

All the batch 13 owner decisions (docs/056 sec. 9) are now in the counting tools. Counted from the batch 13 gate
build (`/tmp/verify13/gc`); no gate re-run was needed, since no game or port code changed.

| Rule | Where | Effect (live) |
|---|---|---|
| **NOMUT** (no killable mutant = done) | `tools/port/report.py`: level V2 with `mutants == 0` and either no mutation site at all (`sites_total == 0`) or executed sites whose mutants all compile identically (`mut_equiv > 0`). Sites that exist but never executed, or no mutation record, do not qualify (`car_stats_display`, `func_80010DD8` stay V2) | V2 → NOMUT 66 |
| **SHIM = done** (under NOMUT) | `tools/coverage/reachmap.py` (`SHIMS` table) | SHIM → NOMUT 43 |
| **NOOUT** (no observable output = done) | `tools/port/data/noout.tsv` (disassembly proof per row, checked with `empty.py` call-site / address-taken / pointer-call scans); the port's comparison must agree in every context (VACUOUS is the expected verdict) | func_80100D24, func_800FBE30 → NOOUT |
| **REPLACED** (PLATFORM / NATIVE = done when a gate exercises a named host replacement) | `tools/port/replaced.py` → `tools/port/data/replaced.tsv`: `direct` (named in a platform-layer file, 54 live), `doc` (only the doc comment on the implementing host code, 9 live), `via` (every ROM caller is REPLACED, 24 live), `native` (libgcc, host compiler ops, 4 live). The gate is per file | PLATFORM/NATIVE → REPLACED 91; **28 stay PLATFORM**: the whole Controller Pak file system and rumble (`osPfs*`, `__osPfs*`, `__osContRam*`, `__osId*`, `__osMotorAccess`, `osMotorStop`, CRCs: no host replacement exists), plus `dll_remove`, `__osPopThread`, `__osProbeTLB` (callers not all replaced) |
| **Never-taken loop outcomes** | 3 `written` rows in `tools/port/data/hwonly.tsv` (counter starts at 0 and is 1 at the first test against the constant 3; disassembly cited per row) | func_8009E8B4, func_800AF844, func_800FD754 V1 → V3 |
| Float→int overflow = HWONLY | already in `hwonly.tsv` (batch 13) | none new |
| Never-entered code: sanity check only | already out of the live totals (docs/083, docs/085). No separate sanity-check tool yet | none |

**Coverage** (`tools/coverage/reachmap.py report`): live 1664, **done 1049** = V3 841 (13 HWONLY excluded) + EMPTY 6
+ NOMUT 109 + NOOUT 2 + REPLACED 91. Not done: V1 238, V2 130, UNTESTED 68, LANE 67, VACUOUS 41, UNPORTED 35,
PLATFORM 28, E2E 8. Gaps (entered, not done) 464; thin V3 136. (Batch 13: done 844.)
`report.py` (all images incl. dead): 1604 ported, done = V3 709 + EMPTY 153 + NOMUT 97 + NOOUT 2 = 961.

## Batch 14, item 2 (2026-11-14): the three playthrough crashes

All three crashes found by the playthrough gate (docs/095) are fixed. Every playthrough script now plays to its
end; the remaining FAILs are unported functions only (item 3).

| Crash | Cause | Fix |
|---|---|---|
| ghost (fault at 0x1C) | The ghost-setup port `fe10_ptpak.c` (0x800D510C) called the heap free 0x80095FD8 as `(0, buffer)`, copying the ROM's registers (a1 = buffer, a2 = tag). By the repo's convention a C call `(buffer, tag)` maps to ROM a1, a2 (`gamecore/ported/test/ipa_maps.txt`), so production freed address 0. The fe10 oracle loads no register maps, so it passed. | Call as `(buffer, 0)`. A scan of every frontend/boot/hand call to a non-standard-register function found no other mistake. |
| stunt results (fault at 0x3F) | The drawer 0x80101D84 passed `func_80100D5C`'s arguments as (x, y, w, h, colour). The production port's order is (x, w, colour, y, h) (IPA t1, t2, a2, t3, t4; `tools/port2/world/data/argmaps.txt`), so the width 60 was used as the colour pointer. The ui lane's register map used the other order, so its oracle was self-consistent. | Caller and `wave2/ui/test/ipa_maps_ui.txt` now use the port's order. No other function has conflicting maps across lanes (88 checked). |
| 2P battle (osSendMesg on 0xBFC0456C) | The battle allocator `bx_scratch_alloc` bumps through the fixed range 0x80800000–0x80830000. That range is free in the oracle, but in the app/runner it holds every thread's shadow stack (`boot_os.c`). Each battle frame wrote further through other threads' stacks until it overwrote the audio-queue thread's scheduler client (found with a hardware watchpoint: writer `b_8038F568_auto_aim`). | Under `BX_ON_PP` the allocator takes space from the calling thread's own shadow stack (the ROM keeps these buffers in its frame); `pp_run_port` restores `pp_sp` when a port returns, which releases it (a no-op for balanced frames). The oracle build keeps its allocator. |

Playthrough gate after the fixes (`/tmp/b14c`):

| script | result | remaining stubs |
|---|---|---|
| ghost | **PASS** | – |
| battle2p | plays to the end (was DIED) | voice_stop 0x800B438C, battle results 0x80101904 |
| stunt | plays to the end (was DIED) | voice_stop, stunt results 0x80102448 |
| race_end | plays to the end | voice_stop, high-score entry 0x80104704 |
| totals | plays to the end | RECORDS 0x80394058 |
| circuit | stuck at circuit select (4 waits) | 0x8039C140 |

Lesson for the oracles: an oracle that runs callees as ROM code must apply the callee's register map, or a
caller can pass arguments in the wrong order and still pass. The fe10 oracle did not; it now loads
`gamecore/ported/test/ipa_maps.txt` (`FE10_IPA_MAPS`, `test_fe10.sh`). With the maps, `pak_ghost` 0x800D510C is
92/92 identical and the ROM writes bytes in 49 cases (42 before: with the wrong registers the heap free did
nothing in the comparison); every other fe10 function still validates.

Gates (`/tmp/verify14`, batch 14 item 2 tree): run_all 20 pass / 0 fail after the fe10 map fix (first run: the
fe10 oracle failed on the corrected ghost call, which is what led to the fix); modes PASS; app selftest ALL
PASS; no_rom PASS; playable keys PASS; side by side FAIL at frame 473 (unchanged, known); playthrough 1 of 6
PASS (ghost), the other 5 fail only on unported functions (item 3).

Also new (development): `tools/playable/run --dump-at FIELD FILE` and `--poke-at FIELD ADDR HEX`, used to have
the game itself draw edited menus for the online plan (docs/101).

## Batch 16 (2026-11-14): known deviation in func_800E7038 / func_800E7134 (boot timing)

Lane G3 (docs/113) corrected the controller bit-pattern wait in func_800E7038 (and its copy in func_800E7134) to the
ROM's byte compare: `lbu t8,0x80111950 / bne t8,128` and the spin `lbu t9 / beql t9,v0,self`. The byte starts as
0x80 (static data) and osContInit writes the bit pattern; game_late_init 0x800EEA7C calls the function on the game
thread before that, so the faithful code waits for controller init. Two consequences:
- The runner deadlocked: a pure C spin never lets another N64 thread run. Fixed generally: `pp_spin()` /
  `pp_spin_hook` in gamecore/ported/rt (set to boot_os_spin at boot; faults in the oracles), used in the loop body.
- With the deadlock fixed, every playthrough script lost its menu input: the runner and the apps run osContInit
  about 30 fields later than the hardware (docs/084 sec. 3a, docs/111 sec. 8), and after the faithful wait the
  START presses at fields 300 / 360 were not seen (6 of 6 playthroughs failed on 0x8010DCFC; modes still passed).
Main therefore keeps the pre-batch-15 WORD compare (never true here) in the four files, marked KNOWN DEVIATION in
place, until the boot timing is modelled; then the byte compare goes back and the playthroughs must still pass.
Bisect: 85fb35d PASS, 71d6b91 FAIL, 71d6b91 with only these four files reverted PASS (battle2p, deterministic).

Resolved (docs/115): the byte compare is back. Cause: the runner started COUNT at 0 (osContInit slept to field 30) and
stepped session scripts from field 1, where 0x801174B4 still holds 0xFFFFFFFF, so `waitstate 40000000` matched at field 2
and the START presses fell into the boot. Fix in the model / runner: COUNT at power-on BOOT_COUNT0 (emulator), sessions
start at the first gfx task, sbs orders AI buffer starts. All gates as on main (sbs first divergence 473).

## Cleanup round, fix lane S (2026-11-15): the shipped check is part of the pipeline (docs/127)

A port production does not run is never credited (docs/056 sec. 9), and this is now checked on every count.
Pipeline in one build dir (`B`):

```
GC_BUILD_DIR=$B W2_EV_JOBS=8 bash gamecore/run_all.sh
make -s -C gamecore/ported regcheck GC_BUILD_DIR=$B; cp $B/ported/dispatch.tsv tools/coverage/data/
python3 tools/port/hwonly.py scan --gcb $B          # refuses (exit 2) if $B lacks a part that has rows
python3 tools/coverage/reachmap.py evidence --build-dir $B
python3 tools/coverage/lane_evidence.py; python3 tools/port/replaced.py
GC_BUILD_DIR=$B bash tools/gate/shipped.sh          # production's own dispatch table -> data/shipped.tsv
python3 tools/coverage/reachmap.py report           # applies data/shipped.tsv; exit 1 on any finding
```

When report or replaced.py changed a class, re-run `python3 tools/port/replaced.py`, `tools/coverage/shipped.py`
on the two saved ports lists (paths printed by shipped.sh) and `report` once more; the result is stable
(levels.tsv `credit_before_shipped` keeps a withdrawn credit under check). `--no-shipped` exists for exploration only.

Gates before a lane's final commit: all suites (`run_all.sh`), regcheck 0 errors, `tools/playable/playthru_gate.sh`
(6/6), `tools/playable/run --modes`, `tools/gate/no_rom.sh --strict`, `tools/gate/pak.sh`, `tools/gate/app_selftest.sh`,
**`tools/gate/shipped.sh` (0 non-reviewed findings)**, and where available `tools/sbs/gate.sh` (first divergence
must not move before frame 473).
