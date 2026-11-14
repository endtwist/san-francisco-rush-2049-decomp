# 099 — Batch 13 lane E: core V2 -> V3 (mutation evidence)

Lane E of batch 13. Input: the core (non-frontend, non-audio, non-battle/modes/ui/hud/unlocks subsystem in
`tools/coverage/data/gaps.tsv`) functions at **V2** — branch coverage met, mutation kill below 80 % — with nothing
from `dumps/b13b/lane92.tsv` (lane B; overlap was empty). `dumps/b13e/scope.py` gives **125** functions: 96 wave 1,
14 wave2-loop, 7 wave2-world, 5 wave2-vehicle, 2 wave2-ui, 1 wave2-musyx. (16 of them are labelled `unknown` in
gaps.tsv but identified as frontend / audio in docs/088 App. A — e.g. func_8010A7A4, func_800B4FB0, func_800988D8;
they were kept because no other lane picks `unknown` rows.)

Method: the docs/088 sec. 6 next step, automated. `dumps/b13e/killgen.py` (wave 1) and `killgen_w2.py` (wave 2):
for each function the SURVIVING mutants of its archived mutation record (mutgate's own deterministic pick) are
rebuilt one by one; candidate lines are the function's REAL single-hit contexts with one or two perturbed words
(discrim.py's poison / read / arg kinds plus read2 / const / offset / pair / equal / arg2: wider value sets,
sign-bit values for s16 / u8 loads, a read set to another read's value or to a body literal, to hit `<` vs `<=`).
A line is kept only if the ROM (mipsi) runs it cleanly, the **unmutated port agrees with the ROM**, and the mutant
disagrees (greedy cover, <= 2 lines per mutant). Then `tools/port/mutgate.py` / `mutgate_w2.py` re-measure
(`--per 8`, same site pick) and archive through their own `mutarchive.py` call. Nothing is invented: every line is a
ROM run on a real dump; designed lines (below) say so in their comment.

Result: **38 of 125 functions reach >= 80 % kill** (from below), i.e. V2 -> V3 (their branch coverage was already
>= 80 %; the level itself is report.py's, see sec. 5). **0 oracle findings** (no line where the port disagrees
with the ROM; killgen discards such lines, and none appeared in the gate). Port bugs: **0**.

## 1. Moved to >= 80 % (38)

| function | addr | part | kill before | kill after |
|---|---|---|---|---|
| model_data_load | 0x8008AE8C | wave1 | 3/6 | 6/6 |
| entity_name_copy | 0x80092C58 | wave1 | 5/8 | 7/8 |
| func_800CEC8C | 0x800CEC8C | wave1 | 4/7 | 7/7 |
| UpdateActiveObjects | 0x800F733C | wave1 | 4/6 | 5/6 |
| func_800F92C8 | 0x800F92C8 | wave1 | 2/8 | 8/8 (designed, sec. 2) |
| camera_zoom_fov | 0x800BDEBC | wave1 | 6/8 | 8/8 |
| func_80098FB8 | 0x80098FB8 | wave2-loop | 5/8 | 7/8 |
| func_800988D8 | 0x800988D8 | wave2-loop | 5/8 | 7/8 |
| physics_velocity_integrate_b | 0x8008B964 | wave1 | 4/8 | 7/8 |
| func_8008FFD0 | 0x8008FFD0 | wave1 | 6/8 | 8/8 |
| func_80092484 | 0x80092484 | wave1 | 2/5 | 5/5 |
| func_8010D680 | 0x8010D680 | wave2-vehicle | 2/5 | 4/5 |
| func_80106B3C | 0x80106B3C | wave2-loop | 6/8 | 7/8 |
| checkpoint_hit | 0x801073D8 | wave2-vehicle | 5/8 | 8/8 |
| func_800F7A98 | 0x800F7A98 | wave1 | 2/6 | 6/6 |
| func_800A43FC | 0x800A43FC | wave1 | 5/7 | 6/7 |
| entity_collision_detect | 0x80090B68 | wave1 | 6/8 | 7/8 |
| func_800ABB58 | 0x800ABB58 | wave1 | 5/7 | 7/7 |
| func_8010C448 | 0x8010C448 | wave1 | 1/4 | 4/4 |
| wheel_setup_initial | 0x800A4AC4 | wave2-vehicle | 5/8 | 7/8 |
| particle_lifetime_set | 0x800B8374 | wave2-world | 3/6 | 6/6 |
| camera_shake_update | 0x800BDDFC | wave1 | 5/7 | 6/7 |
| func_800DC080 | 0x800DC080 | wave1 | 6/8 | 7/8 |
| func_800C4180 | 0x800C4180 | wave1 | 6/8 | 7/8 |
| listener_position_set | 0x800B2D20 | wave1 | 5/7 | 6/7 |
| func_800E7FA0 | 0x800E7FA0 | wave2-loop | 6/8 | 8/8 |
| func_800A928C | 0x800A928C | wave1 | 6/8 | 7/8 |
| func_801084D4 | 0x801084D4 | wave2-world | 4/6 | 5/6 |
| players_frame_update | 0x800D5798 | wave1 | 2/3 | 3/3 |
| func_8010D85C | 0x8010D85C | wave1 | 6/8 | 8/8 |
| func_800B90F8 | 0x800B90F8 | wave1 | 2/3 | 3/3 |
| func_800C7578 | 0x800C7578 | wave2-world | 3/5 | 4/5 |
| mode_byte2_set | 0x800ED7B4 | wave1 | 2/3 | 3/3 (designed, sec. 2) |
| split_time_display | 0x800D2CDC | wave1 | 6/8 | 7/8 |
| func_800F56E0 | 0x800F56E0 | wave1 | 5/8 | 8/8 |
| func_800C1A00 | 0x800C1A00 | wave1 | 3/5 | 5/5 |
| func_800D5A04 | 0x800D5A04 | wave2-loop | 6/8 | 7/8 |
| func_800B73E4 | 0x800B73E4 | wave1 | 3/4 | 4/4 (designed, sec. 2) |

Improved but still below 80 % (22): menu_input_process 3/8 -> 6/8, input_process_controller 4/8 -> 6/8,
camera_follow_target 1/5 -> 2/5, physics_velocity_integrate_c 5/8 -> 6/8, _d 0/8 -> 2/8, _e 0/8 -> 2/8,
_f 0/8 -> 1/8, func_8010A7A4 4/7 -> 5/7, dust_cloud_effect 5/8 -> 6/8, func_80087804 2/7 -> 5/7,
RaceStateMachine_Update 5/8 -> 6/8, func_800EA108 2/7 -> 5/7, func_800C4CF8 5/8 -> 6/8, func_800AA224 3/6 -> 4/6,
race_setup_2 3/8 -> 6/8, func_800E1F80 2/4 -> 3/4, race_finish 1/4 -> 3/4, func_80108AB0 5/8 -> 6/8,
slot_state_lookup 4/8 -> 6/8, object_data_allocate 3/6 -> 4/6, drone_collision_avoid 2/7 -> 5/7,
func_8010C02C 2/5 -> 3/5.

## 2. Designed lines (all agree with the ROM)

- **func_800F92C8** (clamped linear map `(in1, in2, x, out1, out2)`, IPA args f12/f14/f16/f18/f20): `in1 == in2`
  with `x < in1` (line 18 `<` vs `<=` picks out2 vs out1); `in1 = -in2` (line 34 `fabs(in1 - in2)` vs `in1 + in2`
  < 0.001); and four single-precision searches (`dumps/b13e` method, Python struct f32 rounding) for `x` exactly at a
  bound where `slope * x + offset` rounds 1 ulp away from the clamp value (lines 20 / 23 / 28 / 31 strict vs
  non-strict). The ROM returned the interpolated, not the clamped value, in all four (e.g. 0xC2282CB9 vs out1
  0xC2282CBA). 6 lines, `args=f12,f14,f16,f18,f20` (a plain `direct` with o32 argument placement disagreed with the
  ROM: the function is called with the IPA convention; those lines were not kept).
- **func_800B73E4** (frame-callback table init): the word after the 10-slot table (0x80155210) set; the ROM
  clears only slots 0..9 (line 20 `i < 10` vs `<=`).
- **mode_byte2_set**: `a = 0` with the bank's f4 byte (bank pointer 0x801497F0 -> 0x8021BF80 in r0_grid) nonzero:
  only a negative `a` copies f4, otherwise `a` is stored (line 100 `<` vs `<=`). The first try without that patch
  (f4 = 0 in the dump) made both arms store 0 and did not kill; those lines stay as plain real coverage.
- **func_8009C3F8** (asin/acos kernel): `|x| = 1.0` and `x = +-0` with flag 0 / 1 (8 lines, all agree). They did
  NOT kill; see sec. 3.

## 3. Survivors classified (with the reason)

Equivalent (no input with a defined result can tell them apart):
- **func_8009C3F8** 6/8 final. `y >= 1.0` -> `>` (line 27): at |x| = 1 the mutant takes the sqrt arm with
  g = ((0.5 - 1) + 0.5) / 2 = 0, sqrt(0) = 0, r = -0, and with i = 1 - flag the table sum gives exactly pi/2 — the
  same as the pi/2 arm (ROM 0x3FC90FDB on the designed lines; the mutant survived them). `x < 0` -> `<=` (line 48):
  only x = +-0 differs, there r = +-0 and (T[1] - r) + T[1] == (T[3] + r) + T[3] (the mutant survived the +-0 lines,
  so T[1] == T[3]).
- **func_8008C768** atan2f 5/8 and **func_800A557C** tanf 4/6: unchanged; the reasons of docs/088 sec. 2 hold.

Not killable by this oracle (not claimed equivalent):
- **game_mode_handler** 0/6: every survivor is a frame-local address (`_fp + 0` / `_fp + 32` -> +4 / +36 / `-`),
  the OSMesg buffers of osJamMesg / osRecvMesg in the function's own dead stack frame; the oracle does not compare
  the callee's popped frame.
- **func_8010FBE0** 0/1, **func_8008A704** 0/1, **object_data_allocate** line 66: struct-member offset `+ 0` -> `+ 4`
  of a pointer whose target words are equal in every real context and are not perturbed by any candidate that
  stays ROM-clean.
- Sign-extension survivors (`pp_ld_s16` -> `u16`, `pp_ld_u8` -> `s8`; about 20 of the remaining, e.g.
  func_800AD5D0, matrix_scale_apply, model_bounds_calc, dust_cloud_effect, func_800C4CF8): killgen's sign-bit
  read perturbations either did not reach the load in the 64 sampled reads or made the ROM leave the context
  (crash / MMIO), so no clean killing line exists yet. Next step: aim the patch at the load's address
  (read set from `-R`) instead of a sample.
- physics_velocity_integrate_c..f: the flame/light model state of docs/088 sec. 2 (armed bit AND record+1008
  >= 21 AND state < 0); killgen's pair kind found it for some (_b now 7/8, _d/_e 2/8) but not for the
  dy/dz argument expressions.

## 4. What is left, and why

- 87 of the 125 stay below 80 %. Of these, 14 have no mutable executed site (0/0: sign_extend_call,
  func_800A7E10, state_change_preprocess, resource_alloc_init, func_8010FD60, speed_mode0_wrapper, func_8010FC60,
  synced_model_render, scene_cleanup_slots, func_800B912C, track_lighting_setup, func_800C885C, func_8010FC70,
  car_stats_display) and 5 have no record at all (handbrake_apply, object_update_full, track_collision,
  unl_any_circuit, car_shadow_render): the V3 rule cannot be met by mutation for those.
- 68 with a record and survivors; 39 of them are one kill short at `--per 8` (`dumps/b13e/compare.tsv` lists
  every survivor). Boundary (`<` vs `<=`) survivors dominate after the sign-extension ones; killgen's `equal` /
  `const` kinds hit some, the rest need a designed value like sec. 2.
- Functions where killgen found 0 clean candidates (func_8008A3E4, func_8008A46C, func_800E5C9C, func_800DE860,
  stat_lap_split, func_800F42C8, task_complete_signal (loop lines only, discrim skips them), ...): their real
  contexts reach the surviving site only in one state; designed lines needed.

## 5. Tooling notes, files

- **Link blocker (another lane):** the playthrough lane's in-progress untracked
  `gamecore/ported/hand/playthru_adapters.{c,mk}` + `gamecore/frontend/fe10_ptcir.c` registers `fe_cir_draw`
  (0x803A5948) without defining it, so every wave-1 oracle link fails (`ld: _fe_cir_draw undefined`) since
  ~19:08. All of this lane's measurement used a lane-local link stub (`dumps/b13e/linkstub.c`: `abort()`; core
  functions never call that frontend-overlay address and an unmutated baseline that did would crash and drop the
  line) through `dumps/b13e/ls_run.py`, which appends it to `make list-oracle-link` and to the instrumented
  `make oracle` of mutgate.coverage. Nothing tracked was changed for this; the first killgen run's 56
  "BUILD ERROR" functions (dumps/b13e/kg1.log) were this link failure and were redone (kg2.log).
- wave2 `test.sh` of loop / vehicle / ui report `FAIL ... xcheck: link` for the same reason; their evidence
  (the part mutgate_w2 reads) passed: world 46 PASS, loop 58 PASS (1 KFAIL), vehicle 49 PASS, ui 35 PASS, 0 FAIL.
- Files: `gamecore/ported/test/cases_gate_core13.txt` (118 case lines: 97 killgen + 21 designed); new
  `gamecore/wave2/{world,loop,vehicle,ui}/test/cases_gate_harvest_core13.txt` (9 / 19 / 16 / 5 killgen lines; the
  `cases_gate_harvest_*.txt` glob of w2_evidence.sh picks them up); `tools/port/data/mutation/{wave1,wave2-loop,
  wave2-world,wave2-vehicle,wave2-ui}.json` (through mutarchive). Lane-local: `dumps/b13e/` (killgen.py,
  killgen_w2.py, ls_run.py, linkstub.c, compare.py / compare.tsv, scripts and logs).

```
GC_BUILD_DIR=/tmp/b13e-base sh tools/harvest/slot.sh python3 dumps/b13e/ls_run.py killgen --jobs 3 --names <wave1>
GC_BUILD_DIR=/tmp/b13e-base W2_EV_JOBS=3 sh tools/harvest/slot.sh python3 dumps/b13e/killgen_w2.py <batch> --jobs 3 --names <..>
sh dumps/b13e/mut1.sh      # gather_cases + ls_run.py mutgate --per 8 --jobs 3 --names <wave1 scope>
sh dumps/b13e/w2mut.sh     # per batch: test.sh, mutgate_w2.py --per 8 --jobs 3 --names <..>
python3 dumps/b13e/compare.py -v > dumps/b13e/compare.tsv   # before (git HEAD archive) / after
```

## 6. Gate

GATE_RESULT_PLACEHOLDER
