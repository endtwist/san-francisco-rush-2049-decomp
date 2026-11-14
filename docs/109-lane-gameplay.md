# 109 — Batch 15 lane G: gameplay evidence (V1 / V2 / VACUOUS / UNTESTED / UNPORTED -> V3)

Lane G of batch 15. Branch `worktree-agent-acb54491ca6450e72` (fast-forwarded to main 90500e8 at the start).
Mid-lane the coordinator split the lane twice: **G2** took render, objects, ai, track, camera, effects and
multiplayer; **G3** took race, battle and input. Lane G keeps **physics, game_loop, memory_res, boot_sched, libm,
libc, math, inflate**. Everything done before each split is committed here and listed per group (sec. 1.3, 1.4,
sec. 7 "handed to G2 / G3"). Rules: docs/080 (levels), docs/056 sec. 9 (owner counting rules), docs/070 batch
13 / 14.

## 0. Summary

Coverage (`tools/coverage/run_all.sh --evidence` over the gate build `/tmp/b15G-g`, committed data):
**live done 1059 -> 1100** (V3 848 -> 886 with 20 HWONLY excluded, NOMUT 112 -> 115). Of the 162 scope
functions (batch 14 tree), **42 reach a done class**:

| group | scope | -> done | -> V2 (branch bar met, mutation < 80 %) | unchanged |
|---|---|---|---|---|
| lane G (physics, game_loop, memory_res, libm, inflate, math) | 62 | **16** (11 V1->V3, 2 VACUOUS->V3, 3 UNPORTED->NOMUT shims) | 4 | 42 (1 UNTESTED) |
| handed to G2 (render, objects, ai, track, camera, effects, multiplayer) | 73 | **17** (13 V1->V3, 1 V2->V3, 3 UNPORTED->V3) | 2 | 54 |
| handed to G3 (race, battle, input) | 27 | **9** (3 V1->V3, 5 battle V2->V3, 1 UNPORTED->V3) | 4 | 14 |

Port bugs found and fixed: **1** — `func_800E7134` 0x800E7134 (wave2/ui, per-frame controller read): the y-axis
stick auto-calibration compared with and incremented the **x** range byte (sec. 3). Oracle finding (not fixed,
sec. 3): branch outcomes of REF-faulted (INVALID) runs are counted in an oracle's ROM coverage.

Gates on the final tree (`/tmp/b15G-g`): `gamecore/run_all.sh --only ported,wave2/{vehicle,world,loop,ui},battle`
**6 pass / 0 fail**; `gamecore/ported/shims/test.sh` PASS (42 shims); `gamecore/battle/test.sh` PASS (663 cases,
0 failed, 14-frame trace 0 problems).

## 1. Per function

Before = committed `tools/coverage/data/levels.tsv` at main 90500e8; after = regenerated from the gate build. Branch %, branch count, contexts, kill and HWONLY count are the gate build's `report.py` row (empty for lane-evidence rows: battle is read from docs/068, shims from shims.c).

### 1.1 Moved (lane G subsystems)

| subsystem | function | addr | part | level before -> after | ROM branch % (branches) | dumps/contexts | kill | HWONLY |
|---|---|---|---|---|---|---|---|---|
| game_loop | state_utility | 0x800B71D4 | wave2/loop | V1 -> **V3** | 93 (7) | 22 | 6/6 | - |
| game_loop | credits_scroll | 0x800D67C0 | wave1 | V1 -> **V3** | 88 (4) | 41 | 7/7 | - |
| game_loop | world_trigger_check | 0x800EDCE8 | wave2/loop | V1 -> **V2** | 100 (1) | 20 | 0/1 | - |
| game_loop | debug_stats | 0x800FCDF8 | wave2/loop | V1 -> **V2** | 82 (14) | 7 | 6/8 | - |
| inflate | func_800A9710 | 0x800A9710 | wave1 | V1 -> **V3** | 81 (29) | 9 | 8/8 | - |
| inflate | func_800AA028 | 0x800AA028 | wave1 | V1 -> **V2** | 100 (7) | 4 | 6/8 | - |
| libm | modf | 0x800028A0 | - | UNPORTED -> **NOMUT** | - (-) | - | - | - |
| libm | __ecvt_internal | 0x80003C3C | - | UNPORTED -> **NOMUT** | - (-) | - | - | - |
| libm | __round_helper | 0x80004674 | - | UNPORTED -> **NOMUT** | - (-) | - | - | - |
| memory_res | func_800CB9D0 | 0x800CB9D0 | wave1 | V1 -> **V3** | 85 (13) | 4 | 8/8 | - |
| physics | entity_physics_update | 0x800908A0 | wave2/vehicle | V1 -> **V2** | 82 (14) | 9 | 4/7 | - |
| physics | entity_update_callback | 0x80090FEC | wave2/vehicle | V1 -> **V3** | 84 (28) | 8 | 7/8 | - |
| physics | car_lod_select | 0x800A4508 | wave2/vehicle | V1 -> **V3** | 100 (2) | 5 | 5/6 | - |
| physics | car_damage_visual | 0x800A51E0 | wave1 | V1 -> **V3** | 83 (27) | 16 | 8/8 | - |
| physics | car_gear_shift | 0x800A7C9C | wave1 | VACUOUS -> **V3** | 100 (3) | 3 | 6/7 | - |
| physics | car_collision_init | 0x800A8D9C | wave1 | V1 -> **V3** | 100 (3) | 27 | 8/8 | - |
| physics | func_800AB18C | 0x800AB18C | wave1 | V1 -> **V3** | 92 (16) | 15 | 7/8 | 6 |
| physics | func_800AB53C | 0x800AB53C | wave1 | VACUOUS -> **V3** | 100 (6) | 3 | 4/5 | - |
| physics | differential_output | 0x800AC3D8 | wave2/vehicle | V1 -> **V3** | 86 (14) | 17 | 8/8 | - |
| physics | func_800E3724 | 0x800E3724 | wave1 | V1 -> **V3** | 88 (17) | 25 | 7/7 | - |

### 1.2 Unchanged (lane G subsystems)

| subsystem | function | addr | part | level before -> after | ROM branch % (branches) | dumps/contexts | kill | HWONLY |
|---|---|---|---|---|---|---|---|---|
| game_loop | string_copy_format | 0x80092E2C | wave1 | VACUOUS -> **VACUOUS** | 100 (10) | 48 | - | - |
| game_loop | entity_cull_check | 0x80096A00 | wave1 | V2 -> **V2** | 82 (11) | 2 | 4/7 | - |
| game_loop | slot_state_lookup | 0x800A2504 | wave2/loop | V2 -> **V2** | 100 (1) | 22 | 6/8 | - |
| game_loop | init_wait_completion | 0x800A4C54 | wave1 | V1 -> **V1** | 0 (2) | 3 | 0/1 | - |
| game_loop | player_cleanup_slots | 0x800C90E0 | wave1 | V2 -> **V2** | 100 (3) | 3 | 6/8 | - |
| game_loop | game_mode_handler | 0x800C9AE0 | wave1 | V2 -> **V2** | 100 (2) | 13 | 0/6 | - |
| game_loop | RaceStateMachine_Update | 0x800DB81C | wave2/loop | V2 -> **V2** | 87 (35) | 48 | 6/8 | - |
| game_loop | championship_standings | 0x800DC248 | wave1 | V2 -> **V2** | 94 (9) | 2 | 4/7 | - |
| game_loop | tournament_trophy_award | 0x800DC3F8 | wave1 | V2 -> **V2** | 83 (6) | 2 | 3/6 | - |
| game_loop | game_late_init | 0x800EEA7C | wave2/loop | V1 -> **V1** | 33 (6) | 25 | 7/7 | - |
| game_loop | init_state_continue | 0x800FAF6C | wave2/loop | V1 -> **V1** | 74 (21) | 49 | 6/7 | 3 |
| game_loop | game_results_update | 0x800FEE04 | wave2/loop | V2 -> **V2** | 91 (16) | 26 | 3/7 | - |
| game_loop | game_results_exit | 0x800FFDE8 | wave2/loop | V1 -> **V1** | 34 (22) | 31 | 4/8 | - |
| game_loop | struct_init_and_call | 0x8010FD1C | wave1 | VACUOUS -> **VACUOUS** | 100 (1) | 1 | - | - |
| inflate | func_800AA224 | 0x800AA224 | wave1 | V2 -> **V2** | 98 (21) | 2 | 4/6 | - |
| math | random_int | 0x800FD8DC | wave1 | V2 -> **V2** | 88 (4) | 3 | 2/4 | - |
| math | random_float | 0x800FD9F8 | wave1 | V1 -> **V1** | 71 (36) | 4 | 3/5 | - |
| memory_res | func_8008ABE4 | 0x8008ABE4 | wave1 | VACUOUS -> **VACUOUS** | 50 (1) | 2 | - | - |
| memory_res | resource_slot_clear | 0x800C9334 | wave1 | VACUOUS -> **VACUOUS** | 100 (1) | 20 | - | - |
| memory_res | resource_slots_clear_multiple | 0x800C937C | wave1 | VACUOUS -> **VACUOUS** | 100 (0) | 2 | - | - |
| physics | physics_velocity_integrate_a | 0x8008B69C | wave1 | V2 -> **V2** | 91 (11) | 26 | 3/6 | - |
| physics | physics_velocity_integrate_c | 0x8008BA84 | wave1 | V2 -> **V2** | 100 (1) | 22 | 6/8 | - |
| physics | physics_velocity_integrate_d | 0x8008BB8C | wave1 | V2 -> **V2** | 100 (1) | 22 | 2/8 | - |
| physics | physics_velocity_integrate_e | 0x8008BC94 | wave1 | V2 -> **V2** | 100 (1) | 22 | 5/8 | - |
| physics | physics_velocity_integrate_f | 0x8008BD9C | wave1 | V2 -> **V2** | 100 (1) | 22 | 1/8 | - |
| physics | func_8009EA68 | 0x8009EA68 | wave1 | V2 -> **V2** | 100 (3) | 22 | 4/6 | - |
| physics | wheel_params_set | 0x800A4B6C | - | UNTESTED -> **UNTESTED** | - (-) | - | - | - |
| physics | suspension_setup | 0x800A501C | wave2/vehicle | V1 -> **V1** | 38 (4) | 1 | 2/6 | - |
| physics | func_800A510C | 0x800A510C | wave1 | V2 -> **V2** | 100 (1) | 4 | 2/5 | - |
| physics | func_800A5158 | 0x800A5158 | wave1 | VACUOUS -> **VACUOUS** | 50 (1) | 15 | - | - |
| physics | car_shadow_render | 0x800A5D34 | wave2/musyx | V2 -> **V2** | 81 (8) | 10 | 22/31 | - |
| physics | car_render_full | 0x800A6404 | wave2/vehicle | V1 -> **V1** | 53 (32) | 2 | - | - |
| physics | wheel_render_full | 0x800A6BE4 | wave2/vehicle | V1 -> **V1** | 54 (35) | 52 | - | - |
| physics | car_angular_velocity_clamp | 0x800AAE68 | wave1 | V1 -> **V1** | 50 (5) | 4 | 4/5 | - |
| physics | engine_torque_calc | 0x800AB7D8 | wave1 | V1 -> **V1** | 73 (22) | 19 | 7/7 | - |
| physics | transmission_ratio_get | 0x800ABCC8 | wave1 | V1 -> **V1** | 75 (46) | 13 | 7/8 | - |
| physics | physics_sym | 0x800B8C14 | wave2/vehicle | V1 -> **V1** | 27 (31) | 30 | 2/7 | - |
| physics | func_800B9284 | 0x800B9284 | wave1 | V2 -> **V2** | 100 (3) | 4 | 5/8 | - |
| physics | func_800B9338 | 0x800B9338 | wave1 | V2 -> **V2** | 100 (1) | 22 | 5/7 | - |
| physics | car_stats_display | 0x800D197C | wave1 | V2 -> **V2** | 88 (4) | 4 | - | - |
| physics | func_800E313C | 0x800E313C | wave1 | V2 -> **V2** | 83 (3) | 2 | 6/8 | - |
| physics | world_velocity_integrate | 0x800ED804 | wave2/vehicle | V1 -> **V1** | 67 (6) | 52 | 4/7 | - |

### 1.3 Moved in the subsystems handed to G2 (render, objects, ai, track, camera, effects, multiplayer)

| subsystem | function | addr | part | level before -> after | ROM branch % (branches) | dumps/contexts | kill | HWONLY |
|---|---|---|---|---|---|---|---|---|
| ai | MP_TargetSteerPos | 0x80097AFC | wave1 | V1 -> **V3** | 88 (7) | 2 | 8/8 | 6 |
| ai | AdjustSpeed | 0x800A2680 | wave2/vehicle | UNPORTED -> **V3** | 100 (10) | 4 | 7/8 | - |
| ai | drone_set_catchup | 0x800A2990 | wave2/vehicle | UNPORTED -> **V3** | 100 (10) | 4 | 7/7 | - |
| ai | linear_interp | 0x800F7C20 | wave1 | V1 -> **V3** | 88 (8) | 3 | 7/8 | - |
| camera | viewport_scale | 0x800A7508 | wave1 | V1 -> **V3** | 83 (18) | 26 | 8/8 | 12 |
| camera | camera_collision_check | 0x800AEFE0 | wave1 | V1 -> **V3** | 100 (2) | 3 | 1/1 | - |
| effects | emitter_update | 0x800EEDB0 | wave2/world | V1 -> **V3** | 80 (36) | 6 | 8/8 | 12 |
| effects | dust_cloud_effect | 0x800EFEA8 | wave2/world | V2 -> **V3** | 95 (11) | 16 | 7/8 | - |
| multiplayer | func_800B9B64 | 0x800B9B64 | wave1 | V1 -> **V3** | 94 (17) | 27 | 7/8 | - |
| objects | object_render_cleanup | 0x800C7308 | wave1 | V1 -> **V2** | 100 (2) | 2 | 6/8 | - |
| objects | func_800CD8EC | 0x800CD8EC | wave2/world | V1 -> **V3** | 83 (9) | 24 | 6/7 | - |
| objects | world_object_destroy | 0x800EB690 | wave2/world | V1 -> **V3** | 93 (7) | 6 | 5/6 | - |
| render | display_list_traverse | 0x800963E8 | wave1 | V1 -> **V3** | 94 (16) | 3 | 6/6 | - |
| render | render_helper | 0x800B65B4 | wave1 | V1 -> **V3** | 80 (4) | 40 | 1/1 | 3 |
| render | draw_ui_element | 0x800C7110 | wave2/world | UNPORTED -> **V3** | 100 (10) | 2 | 7/7 | - |
| render | draw_text | 0x800C734C | wave1 | VACUOUS -> **V2** | 85 (13) | 3 | - | - |
| render | high_scores_display | 0x800D5C90 | wave1 | V1 -> **V3** | 100 (6) | 30 | 8/8 | - |
| render | game_results_render | 0x800FF298 | wave2/world | V1 -> **V3** | 90 (15) | 7 | 1/1 | - |
| track | func_800AD090 | 0x800AD090 | wave1 | V1 -> **V3** | 100 (0) | 3 | 2/2 | - |

### 1.4 Moved in the subsystems handed to G3 (race, battle, input)

| subsystem | function | addr | part | level before -> after | ROM branch % (branches) | dumps/contexts | kill | HWONLY |
|---|---|---|---|---|---|---|---|---|
| battle | battle_mine_trigger | 0x8010C7F4 | wave1 | V2 -> **V3** | 50 (3) | 1 | 5/8 | - |
| battle | HUD handle release (IPA) | 0x8038A95C | - | V2 -> **V3** | - (-) | - | - | - |
| battle | battle_lock_release | 0x8038AA14 | - | V2 -> **V3** | - (-) | - | - | - |
| battle | sonic_ring (IPA) | 0x8038D498 | - | V2 -> **V3** | - (-) | - | - | - |
| battle | battle_init | 0x803908D0 | - | V2 -> **V3** | - (-) | - | - | - |
| input | menu_controller_remap | 0x800CF69C | wave2/ui | V1 -> **V2** | 81 (37) | 28 | 5/7 | - |
| input | func_800E627C | 0x800E627C | wave1 | V1 -> **V2** | 96 (14) | 25 | 5/8 | - |
| input | func_800E7134 | 0x800E7134 | wave2/ui | V1 -> **V3** | 83 (15) | 27 | 6/7 | - |
| race | race_position_update | 0x800BE7BC | wave2/vehicle | V1 -> **V2** | 93 (7) | 26 | 3/5 | - |
| race | countdown_handler | 0x800FBC30 | wave2/vehicle | V1 -> **V3** | 91 (11) | 51 | 7/8 | - |
| race | stat_race_start | 0x800FE080 | wave2/vehicle | UNPORTED -> **V3** | 97 (17) | 3 | 11/12 | - |
| race | stat_race_update | 0x800FE5B0 | wave1 | V1 -> **V3** | 92 (15) | 28 | 7/7 | 4 |
| race | game_timer_display | 0x800FECA4 | wave2/vehicle | V1 -> **V2** | 100 (2) | 22 | 4/6 | - |
## 2. Method

Scope: live (`tools/coverage/data/dead.tsv`), not-done functions of class V1 / V2 / UNTESTED / VACUOUS / UNPORTED
in `tools/coverage/data/levels.tsv` whose inventory subsystem (`tools/plan/inventory/functions.csv`) is one of
physics, render, game_loop, objects, ai, track, race, input, camera, battle, effects, memory_res, boot_sched, libm,
libc, math, multiplayer, inflate. At the batch 14 tree (main 90500e8) that is **162 functions**: V1 90, V2 53,
VACUOUS 11, UNPORTED 7, UNTESTED 1 (`/tmp/b15G-scope.tsv`, rebuilt by `dumps/b15G/scope.py`).

Build dirs: `/tmp/b15G-base` (the "before": ported, wave2/{vehicle,world,loop,ui}, battle at the start of the
lane), `/tmp/b15G-g` (gate: a clone of the batch-14 full build `/tmp/verify14/gc` with the lane's suites re-run
into it, so `report.py` / `reachmap.py evidence` still see every other part). Lane scripts and logs:
`dumps/b15G/` (local, untracked): `try.sh` (part oracle over a function's gating lines with / without candidate
lines; `NOSLOT=1` for the light single-function runs), `one.sh` (per-line verdicts), `need.py` (uncovered,
non-HWONLY ROM outcomes with disassembly), `derive.py` (candidates from existing lines + an edit), `acc.py`
(append verified lines to the lane case files), `killgen.py` / `killgen_w2.py` (docs/099 tools, re-seeded),
`brgen.py` (new, below), `hwmerge.py`, `mkfog.py` / `mkdl.py` (designed-state generators).

Five kinds of work:

1. **Designed lines** (most of the moves): real dumps, entry captures and fixture captures with deliberate
   argument / register / memory edits applied identically to the ROM (mipsi) and the port, scratch structures at
   0x80400000, words a wrong store would hit poisoned. A line is kept only if the ROM ran it cleanly (no REF
   fault) and the port agrees. Files: `gamecore/ported/test/cases_gate_b15g_designed.txt` (wave 1),
   `gamecore/wave2/{vehicle,world,loop,ui}/test/cases_gate_harvest_b15gd.txt` (picked up by w2_evidence.sh).
2. **brgen** (`dumps/b15G/brgen.py`, new): the branch-directed counterpart of killgen. For a V1 function, the
   ROM outcomes no gating line took (minus HWONLY rows) are the WANT set; killgen's perturbation generator makes
   candidates from the function's real contexts (cheap `entry` / `direct` bases first); each runs once on the
   unmutated oracle with `-S`, whose SIG line lists the ROM outcomes that state took; a candidate is kept iff the
   ROM ran clean, the port agrees and it takes a WANT outcome (greedy cover).
3. **killgen / killgen_w2** (docs/099) re-run with a new seed and 32 bases over every V2 function of the scope.
4. **HWONLY `fpe` method** (`tools/port/hwonly.py`): the owner rule of 2026-11-13 (float->int overflow
   branches are HWONLY) made mechanical, see sec. 4.
5. **Ports** of the 7 UNPORTED functions and the 5 battle V2 rows (helpers of this lane, sec. 5 / 6).

## 3. Bugs and findings

**Port bug — func_800E7134 (wave2/ui `overrides/func_800E7134.c`, copied to `gen/`).** ROM 0x800E72D8..0x800E731C
reads the y range byte `1(a1)`, compares it with the y stick byte `1(a2)` and increments `1(a1)`
(`lb t7,1(a1); addiu t8,t7,1; sb t8,1(a1)`). The draft read and incremented `0(a1)`, the x range byte, so a stick
y beyond the calibrated range widened the x range and left the y range alone. Found by a designed line (pad 0
connected, x 127 / y -100, battle_k1): FAIL, 2 bytes at 0x80149AF8; after the fix the line passes and the
function is V3 (25/30 outcomes, kill 6/7). Production uses this port (the controller read every frame).

**Oracle finding (reported, not changed).** The wave-1 and wave-2 oracles point mipsi's coverage buffer at the
function's coverage before the REF run (`gamecore/ported/rt/oracle.c` run_one: `mipsi_cov = s->st.cov` unless
`-S`), so a REF run that faults later still marks the outcomes it took. An INVALID line can therefore raise a
function's ROM branch % although nothing was compared. Every line this lane kept was checked with `one.sh` to be
valid; lines that faulted were dropped. Suggested fix for the owner: give the REF run a private buffer always
(as `-S` does) and OR it into the function's coverage only when the REF run did not fault.

**Provably-infeasible outcomes that the counting rules do not exclude** (left in the denominator; listed for an
owner decision):
- `car_angular_velocity_clamp` (deflateInit2) 5/10: the five `s == 0` allocation-failure exits. The allocator
  `audio_helper` 0x80097384 never returns 0: it returns `b + 32` for the block found and, when no block fits,
  dereferences `b = 0` (`lw 12(b)`), a CPU fault. So the exits are unreachable; not a trap or hardware status.
- `game_late_init` 0x800EEA7C: `while (!osTvType)` spin (3 outcomes) and the release block skipped in every
  reachable state (0x80156994 is set by its own earlier callees).
- `wheel_params_set` 0x800A4B6C (stays UNTESTED): it starts a load (func_800958B8) and then spins until another
  thread clears 0x8011028C / the list at 0x80146168; in the single-threaded oracle the ROM never returns (both
  designed lines time out, INVALID).
- `func_800E7038` (G3) 0x800E7108..14: a spin on a byte another thread clears.
- `time_result_display` (G2) and `credits_scroll`: the `w / 2` rounding fix-up for a negative text width.

## 4. HWONLY `fpe` (tools/port/hwonly.py)

The owner rule of 2026-11-13 ("float->integer overflow branches are HWONLY") was applied by hand-written rows so
far (21 rows, docs/098). It is now a mechanical method: `fpe_outcomes()` tags the flags-set outcome of IDO's
conversion idiom — `ctc1 r,$31` of a constant with flag bits 2..6 clear (reaching-definition constant), a
`cvt.w` / `trunc.w` / `round.w` / `ceil.w` / `floor.w` (.s / .d), `cfc1 x,$31`, `andi x,x,0x78`,
`beq(l)/bne(l) x,$zero` — scheduled code allowed (no control transfer and no other write of x in between, no
other FCSR access between ctc1 and cvt). The second conversion of the unsigned sequence lies in that arm and is
tagged `arm` by the existing CFG pass. Sound for the same reason as the written rows: an out-of-range / NaN
cvt.w traps on the R4300 instead of setting O/V, and U/Z cannot come from a conversion. A full `hwonly.py scan`
needs the whole gate build, so the rows were merged for the lane's 162 functions only (`dumps/b15G/hwmerge.py`;
no existing row lost, 65 rows added, none contradicted by an oracle run). Effect: MP_TargetSteerPos and
render_helper V1 -> V3 by the rule alone; viewport_scale, func_800AB18C, emitter_update, stat_race_update,
func_800D2128, camera_transform, particle_system, drone_ai_update, assign_drones, init_state_continue gained
denominator room. The next full `hwonly.py scan` applies the method project-wide.

## 5. Ports (helper of this lane)

| function | addr | now | where | cases | branch | kill |
|---|---|---|---|---|---|---|
| modf | 0x800028A0 | NOMUT (shim) | shims.c table; gen_shims.py emits the fcvt.c helper non-static | 5000 direct ROM-vs-shim | – | – |
| __ecvt_internal | 0x80003C3C | NOMUT (shim) | same | 4744 direct | – | – |
| __round_helper | 0x80004674 | NOMUT (shim) | same | 1400 direct | – | – |
| AdjustSpeed (pak delete-file handler) | 0x800A2680 | V3 (G2) | wave2/vehicle hand | 74/74, 4 dumps | 20/20 | 7/8 |
| drone_set_catchup (pak read-file handler) | 0x800A2990 | V3 (G2) | wave2/vehicle hand | 42/42 | 20/20 | 7/7 |
| stat_race_start (session-code decoder) | 0x800FE080 | V3 (G3) | wave2/vehicle hand | 40/40 | 33/34 | 11/12 |
| draw_ui_element (save-block checksum) | 0x800C7110 | V3 (G2) | wave2/world override (IPA t0,t1,t2; map added to the shared ipa_maps / argmaps) | 72/72 | 20/20 | 7/7 |

The four game functions are never entered in the recorded sessions; they are validated on designed states
(`tools/port2/designed_b15g.py`: request / node / save-block structures at 0x80400000, the hardware-only pak
routines 0x8000A700 / 0x8000AEC4 / 0x8000B240 patched to stubs that record arguments, identical on both sides).
Their names in the inventory are historical. `tools/port2/vehicle/gen.py` now opens hand files by absolute path
(it failed from a git worktree).

## 6. Battle (helper of this lane; now G3's)

`gamecore/battle/test/cases4.c` (22 designed cases, wired into test.sh / harness.c / cases.h / mutate.py);
docs/068 sec. 8 rows (read by lane_evidence.py): 0x8010C7F4 64/97 -> 93/97, 0x8038A95C 21/34 -> 34/34,
0x8038AA14 11/14 -> 14/14, 0x8038D498 123/158 -> 154/158, 0x803908D0 107/137 -> 119/137, all V3. One D498 kill
proposed by the helper used a word written only into the C side's scratch above RDRAM; it was removed (not a
shared state), 155 -> 154. D_80140BDC is the resource bank count, not a language (docs/097 corrected in docs/068).

## 7. What stays open, and why

**Lane G (kept):**
- physics_velocity_integrate_a/c/d/e/f, func_800B9284, func_800B9338, func_800A510C, func_8009EA68,
  func_800E313C, entity_cull_check, player_cleanup_slots, championship_standings, tournament_trophy_award,
  slot_state_lookup, RaceStateMachine_Update, game_results_update, random_int, func_800AA224, func_800AA028 (6/8),
  entity_physics_update (4/7), debug_stats (6/8), world_trigger_check (0/1): V2, survivors are sign-extension
  loads of values that never carry the sign bit in a ROM-clean state, `<` / `<=` on float boundaries, and (for
  the _c.._f integrators) the flame/light model state of docs/088; killgen (re-seeded, 32 bases) found clean
  killers for physics_velocity_integrate_a/e and func_800B9338 only, not enough for 80 %.
- game_mode_handler 0/6, func_8008A704 (G3) 0/1: every survivor is a frame-local OSMesg buffer offset in the
  function's own dead frame; the oracle does not compare it.
- Input_SetAnalogBounds (G3) 6/8: both survivors `arg < 0` -> `arg <= 0` are equivalent (at 0 both store 0).
- car_stats_display: no executed mutable site (no record).
- engine_torque_calc 73 %, transmission_ratio_get 75 %, random_float 71 %, physics_sym 27 %, world_velocity_integrate
  67 %, suspension_setup 38 % (a wait loop on another thread's flag), car_render_full / wheel_render_full ~54 %
  (no mutation record), init_state_continue 74 %, game_results_exit 34 %: V1, the missing outcomes need
  animation-table / car-contact / track states not in any dump; brgen found too few.
- car_angular_velocity_clamp, game_late_init, init_wait_completion, wheel_params_set: sec. 3.
- VACUOUS: string_copy_format (returns vary but the static check sees a store through a pointer into its own
  frame), struct_init_and_call / func_8008ABE4 / resource_slot_clear / resource_slots_clear_multiple /
  func_800A5158 (every designed active state faults in the ROM: resource loads by PI DMA in the callee chain).
- car_shadow_render (wave2/musyx, 22/31): not re-measured (musyx part not in the gate run).

**Handed to G2** (open, no new work by G):
drone_ai_update, PrevMaxPath, InitMaxPath, drone_collision_avoid, drone_pathfind_main, drone_target_update,
func_800D8078, assign_drones, func_8010E0FC, camera_transform, camera_target_track (11/14 = 79 %, kill 8/8: one outcome short; a designed line on race_t1 reached 13/14 but its REF run faulted, sec. 3 — dropped), camera_follow_target, camera_shake_start, camera_auto_follow,
camera_follow_path, particle_render, skid_mark_render, unl_recompute, net_session_update, object_render,
anim_state_update, entity_anim_texture, func_8009C3F8, camera_smooth_follow, race_setup_1, camera_aspect_ratio,
camera_look_at_point, object_data_allocate, func_800CD798, object_byte71_set_sync, billboard_render, func_80087110,
func_80087804, func_8008A38C (killer line added, not re-measured), func_8008A3E4, func_8008A46C, model_bounds_calc,
matrix_scale_apply, render_display_list, Input_ProcessGameplayPad, display_enable (7/10; the enable path faults),
time_result_display, display_list_flush, entity_lod_select, particle_system (= track_geometry_process),
func_8009D45C, track_collision, track_collision_wall, track_collision_setup (10/14), handbrake_apply,
func_800AD5D0, particle_collision, func_800C3AD0, track_texture_load; V2 waiting for mutation: draw_text
(85 %, no record), object_render_cleanup (4/4, 6/8). Lines of this lane for them are committed
(`cases_gate_b15g_designed.txt`, `cases_gate_harvest_b15gd.txt`, brgen lines for object_render /
render_display_list / Input_ProcessGameplayPad / net_session_update).

**Handed to G3** (open, no new work by G):
V2: menu_controller_remap (81 %, 5/7), func_800E627C (96 %, 5/8), race_position_update (93 %, 3/5),
game_timer_display (100 %, 4/6), Input_SetAnalogBounds, input_process_controller, menu_input_process, race_setup_2,
stat_lap_split, race_finish, func_8008A704; V1: input_deadzone_apply, func_800E6460, func_800E7038 (spin),
game_results_input, car_reset_position (55 %, brgen lines added), func_800D2128 (50 % with 16 HWONLY),
finish_state_alt (41 %). The func_800E7134 fix and the battle rows are committed (sec. 3, 6).

## 8. Files

New: `docs/109-lane-gameplay.md`, `gamecore/ported/test/cases_gate_b15g_designed.txt` (designed + brgen lines),
`gamecore/ported/test/cases_gate_b15g.txt` (killgen), `gamecore/wave2/{vehicle,world,loop,ui}/test/
cases_gate_harvest_b15gd.txt` (designed), `gamecore/wave2/{vehicle,world}/test/cases_gate_harvest_b15gk.txt`
(killgen_w2, where any line was kept), `gamecore/battle/test/cases4.c`, the 4 game ports + `tools/port2/
designed_b15g.py`, `gamecore/wave2/world/test/cases_designed.txt`. Changed: `tools/port/hwonly.py` (fpe),
`tools/port/data/hwonly.tsv` (+65 rows), `tools/port/data/mutation/{wave1,wave2-*}.json` (mutarchive),
`gamecore/wave2/ui/{overrides,gen}/func_800E7134.c` (bug fix), shims (gen_shims.py, gen/fcvt.c, shims.c,
shim_oracle.c), docs/068 sec. 8, gamecore/battle/{STATUS.md,test.sh,test/*}, `tools/port/data/argmaps.txt` +
`gamecore/ported/test/ipa_maps.txt` (0x800C7110 t0,t1,t2), `tools/coverage/data/*` (regenerated).
Lane-local, untracked: `dumps/b15G/` (scripts above, try/ logs).

## 9. Re-run

```
export GC_BUILD_DIR=/tmp/b15G-g W2_EV_JOBS=2 M64CTL=$PWD/dumps/m64ctl
cp -cR /tmp/verify14/gc $GC_BUILD_DIR            # full batch-14 build, so report.py sees every part
sh gamecore/run_all.sh --only ported,wave2/vehicle,wave2/world,wave2/loop,wave2/ui,battle
sh gamecore/ported/shims/test.sh
python3 tools/port/mutgate.py --per 8 --jobs 2 --names <functions>      # archives into tools/port/data/mutation/wave1.json
python3 tools/port/mutgate_w2.py <batch> --per 8 --names <functions>    # wave2-<batch>.json
# move the per-run mutation_gate.json files aside afterwards (docs/080 sec. 5), then
python3 tools/coverage/lane_evidence.py && sh tools/coverage/run_all.sh --evidence
```
Battle: `bash gamecore/battle/test.sh`; `python3 gamecore/battle/test/mutate.py b_8038D498_sonic_ring D498_ --per 160 --seed 7` (etc., docs/068).
