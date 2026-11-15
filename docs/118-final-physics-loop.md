# 118 — Final pass, lane P: physics, math, game loop, memory/resources

Scope: every live, not-done function whose inventory subsystem is physics, math, game_loop or memory_res. At the
lane's base (1b801e5) that was **51 functions**: V2 28, V1 15, VACUOUS 6, UNTESTED 2. Rules: docs/080 (levels),
docs/056 sec. 9 and the owner decisions appended after it. The work was split three ways: this lane did the wave-1
physics/math V2s and the spin waits, fork A did game_loop/memory_res, and fork B did the vehicle/render V1s and
car_shadow_render. The forks did not commit; this lane merged their files.

## 1. Result

| | before | after |
|---|---|---|
| scope done (V3) | 0 | **41** |
| scope not done | 51 (V2 28, V1 15, VACUOUS 6, UNTESTED 2) | 10 (V2 3, V1 4, VACUOUS 2, UNTESTED 1) |
| live inventory done (`reachmap.py report`, this branch, without lane O) | — | **1500** (V3 1229, 73 HWONLY excluded) |

Gates on the final tree (`GC_BUILD_DIR=/tmp/fP-v`): `run_all.sh --only ported,wave2/vehicle,wave2/loop,wave2/world,wave2/ui,wave2/musyx`
gave **6 PASS / 0 FAIL**. The playthrough gate passed **6/6** and `tools/playable/run --modes` **PASS**
(`/tmp/fP-pt`, resources `/tmp/verify13/pt/resources`). Mutation was re-measured with
`mutgate.py --per 8` (34 wave-1 functions) and `mutgate_w2.py loop|vehicle` (archived). The per-run
`mutation_gate.json` files were then moved aside. Evidence came from
`reachmap.py evidence --parts wave1,wave2/vehicle,wave2/loop,wave2/musyx`, then `report`.

## 2. Changes outside the case files

1. **Oracle `spin=ADDR:SIZE:N[:VAL],..`** (`gamecore/ported/rt/oracle.c`; one option, about 40 lines). It
   models the other thread that ends a busy-wait:
   - **REF:** a read observer writes VAL (default 0) at the N-th ROM read of ADDR.
   - **CAND:** the port's wait loop calls `pp_spin()`, and the hook writes the next entry not yet written.
   - **ROM callees** that the port runs in mipsi see the same observer. Each entry is written once per run.

   Lines without `spin=` behave exactly as before. The full ported and wave-2 suites pass with it (sec. 1). This
   is not an exclusion. The ROM really executes both outcomes of each wait loop, which is the "force it in the
   oracle" route that docs/056 prefers over HWONLY. It is the same idea as the race oracle's `spin=N` for
   0x8002EB70. No other-thread outcome is excluded, so nothing new went to `hwonly_proposed.tsv`.
2. **`pp_spin()` added to three ports' busy-waits.** These are also production fixes: without it, the C loop
   could never let the other thread run, so it would deadlock in the threaded game.
   - `wheel_params_set` (the 0x8011028C busy byte and the 0x80146168 list head)
   - `init_wait_completion` (waiting until the audio thread idles every voice)
   - `suspension_setup` (the gfx-task count 0x8002EB70, in wave2/vehicle `gen`)

   This follows the func_800E7038 precedent.
3. **Wave-1 OS stub set.**
   - Added `gamecore/ported/test/os_stubs.txt`, a copy of the wave-2 list.
   - `-s` is now passed by `gamecore/ported/test.sh`, `tools/port/mutgate.py` and `tools/port/discrim.py`.
   - It affects only `os=1` / `diros` / `capos` lines; there were none in wave 1 before.
   - It lets the resource set-up chain run with PI DMA stubbed on both sides: func_800A510C, func_800A5158, and
     fork A's func_8008ABE4 / struct_init_and_call.
4. **`car_stats_display` override: pure reorder** (fork B). The body now sits between the varargs wrapper and the
   thunk. Before, mutgate measured only the wrapper, which the oracle never runs.
5. **79 reviewed equivalent rows** in `tools/port/data/mutation/equivalent_manual.tsv`, each with its reason:
   - this lane 19
   - fork A 26 (fork A stopped at the spend limit; its rows and lines were reviewed and kept)
   - fork B 48 (the counts include duplicate logged strings)

   Examples:
   - The integrator's `t < 100` boundary scales the matrix by exactly 1.0f.
   - In func_800E5C9C, `(5000-4000)*0.001f` rounds to 1.0f.
   - func_8008C720 is sign-preserving at ±0.
   - In random_int, the stray store at `_fp+12` is overwritten unread by func_800A61B0.
   - Bytes passed to callees that mask them with `andi 0xff`.

**Port bugs:** none found with a ROM disagreement. One latent hang is reported, not changed: func_800A5D34
(car_shadow_render, wave2/musyx override line 66) has `while (func_800202C4() == 0) ;` with no `pp_spin()`. Adding
it breaks the existing musyx lines that use `stopat=800202C4:2`. Those lines need to move to `spin=` first.

## 3. Per function (before -> after)

Columns: branch % of branches after HWONLY, kill / counted mutants (after reviewed equivalents).

| function | part | before | after | br | kill | how |
|---|---|---|---|---|---|---|
| physics_velocity_integrate_a | wave1 | V2 | **V3** | 91% of 11 | 3/3 | 3 equivalents (t==100 scale by 1.0, s16 of a state >= 0) |
| physics_velocity_integrate_c/d/e/f | wave1 | V2 | **V3** x4 | 100% | 8/8 each | designed: players 1-3, speed level exactly 21.0, flame bit set |
| func_8009EA68 | wave1 | V2 | **V3** | 100% | 6/6 | angles at ±threshold and in the ×1.0001 band |
| func_800A510C | wave1 | V2 | **V3** | 100% | 3/3 | diros: suspension id 0x86/0x90 (u8 sign bit) in slot 0 |
| func_800B9284 | wave1 | V2 | **V3** | 100% | 5/5 | 3 equivalents |
| func_800B9338 | wave1 | V2 | **V3** | 100% | 7/7 | designed table row + mode index −1/−2 |
| func_800E313C | wave1 | V2 | **V3** | 83% | 6/6 | 2 equivalents (load right after the store) |
| func_800E5C9C | wave1 | V2 | **V3** | 100% | 5/5 | value −2000, magnitude exactly 1000, operand exactly 0.1 |
| func_8008C768 | wave1 | V2 | **V3** | 100% | 5/5 | 3 equivalents |
| func_800A557C | wave1 | V2 | **V3** | 100% | 4/4 | 2 equivalents (the 6.7e9 boundary traps in the ROM) |
| random_int | wave1 | V2 | **V3** | 88% | 3/3 | \|dir\|² == 1e-4 exactly, negative x |
| wheel_params_set | wave1 | UNTESTED | **V3** | 100% of 4 | 4/4 | spin= on both waits, N = 1..3, 2 dumps |
| init_wait_completion | wave1 | V1 | **V3** | 100% | 2/2 | spin= on one remaining voice's active byte |
| engine_torque_calc, transmission_ratio_get | wave1 | V1 | **V3** | 98% / 86% | 7/7, 8/8 | fork B: designed slot table, category-6 poke, brgen |
| func_800E1F80 | wave1 | V2 | **V3** | 85% | 3/3 | 1 equivalent |
| entity_cull_check, player_cleanup_slots, championship_standings, tournament_trophy_award, func_80091FBC, func_800CB748 | wave1 | V2/V1 | **V3** | 94-100% | ≥ 5/5 | fork A designed lines + equivalents |
| string_copy_format, struct_init_and_call, func_8008ABE4 | wave1 | VACUOUS | **V3** | 100% | 4/4, 7/7, 8/8 | fork A designed active states |
| slot_state_lookup, RaceStateMachine_Update, world_trigger_check, debug_stats, game_results_update, func_800D11BC | wave2/loop | V2 | **V3** | 82-100% | ≥ 6/7 | fork A (e.g. 0x8002AFC4 == 221 exactly) |
| suspension_setup, world_velocity_integrate, car_render_full, wheel_render_full, physics_sym | wave2/vehicle | V1 | **V3** | 97-100% | 5/5-6/6 | fork B (spin=8002EB70; command lists; player counts) |
| entity_physics_update | wave2/vehicle | V2 | **V3** | 89% | 4/5 | fork B |
| car_shadow_render (func_800A5D34) | wave2/musyx | V2 | **V3** | 81% | 22/25 | 6 equivalents (callee masks the bytes) |

## 4. Not done, and why

| function | level | reason |
|---|---|---|
| car_stats_display | V2 88%, 6/8 | Measured for the first time on the body. Two `+`→`-` survivors (lines 51, 59: text-position offsets) need a designed state that draws those rows. Not attempted. |
| func_800A5158 | V2, 1/2 | Now runs, through os=1 lines. One u8→s8 survivor (line 22) needs a resource id ≥ 0x80 in the table it reads. Not attempted. |
| game_mode_handler | V2, 0/6 | Every survivor is an offset into its own frame-local OSMesg buffer (docs/109). Two are now automatic equivalents. The rest would need a proof that nothing reads the frame. The frame is handed to osRecvMesg, so no such proof was claimed. |
| random_float | V1 71% of 36 | The missing outcomes are car-contact arms of the force model (0x800FDAE8…0x800FDEE8, need.py). Not reached in this lane. |
| func_800C813C, game_results_exit, init_state_continue | V1 (23%, 34%, 74%) | Fork A hit the spend limit before reaching them. The missing outcomes need results-screen / init states that no dump has. |
| func_800CC50C | UNTESTED | No context. Fork A did not reach it. |
| resource_slot_clear, resource_slots_clear_multiple | VACUOUS | Still 0 bytes written in every context. The wave-1 `-s` stub set (sec. 2.3) is the route; no designed os=1 line was written. |

## 5. Files

- **New:**
  - this doc
  - `gamecore/ported/test/cases_gate_fp_designed.txt`, `cases_gate_fp_a.txt`, `cases_gate_fp_b.txt`
  - `gamecore/ported/test/os_stubs.txt`
  - `gamecore/wave2/loop/test/cases_gate_harvest_fpa.txt`
  - `gamecore/wave2/vehicle/test/cases_gate_harvest_fpb.txt`
- **Changed:**
  - `gamecore/ported/rt/oracle.c` (`spin=`)
  - `gamecore/ported/test.sh`, `tools/port/{mutgate,discrim}.py` (`-s`)
  - the three `pp_spin()` ports
  - the `car_stats_display` override (reorder)
  - `tools/port/data/mutation/{equivalent_manual.tsv,wave1.json,wave2-loop.json,wave2-vehicle.json}`
  - `tools/coverage/data/*` (regenerated)
- **Lane-local, untracked:** `dumps/fP/` (`mchk.py`: per-mutant kill check for candidate lines; copies of the
  docs/109 tools) and `/tmp/fP/`.
