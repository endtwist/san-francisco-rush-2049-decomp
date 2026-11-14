# 097 — batch 13, lane C (frontend evidence): battle / frontend / modes toward V3

Lane C of batch 13. Read with docs/087 (batch 12 frontend lane), docs/068 (battle), docs/080 (levels, oracle,
mutation), docs/056 (HWONLY rule). Excluded: lane A's functions (`dumps/b13a/the47.txt`) and lane B's
(`dumps/b13b/lane92.tsv`).

## 1. Candidates

`tools/coverage/data/gaps.tsv`, subsystem frontend / battle / modes, class V2 / V1 / VACUOUS / UNTESTED, minus
lanes A and B: **59 rows**. battle 8 (V1 6, V2 2), frontend 30, modes 21.

## 2. Battle: designed boundary states + mutation (8 rows)

All new cases are in `gamecore/battle/test/cases.c` / `cases3.c`, in blocks marked `batch 13 (lane C)`. Each one
starts from a real capture (`fixtures/battle_*.bin.gz`, `fl_*`) with a written edit, applied identically to the
ROM (mipsi) side and the C side. A case is kept only if the two sides are byte-identical. `gamecore/battle/test.sh`:
**641 cases, 0 failed**, and the 14-frame emulator trace is clean.

The designs follow one rule. Positions, frames and counts are set so that every compared quantity is **exact**
(integer coordinates, identity or single-axis frames, the lead read from the same ROM table with the same float
ops). That way a target can sit ON a boundary, and a mutant that moves a comparison, an offset or an operand changes
the outcome:

- **0x8038DA78 sweep_hit**: |den| == 0.001f exactly (dx = 0x3D0186E2, dz = 0x3750FFAC, found by search) and one ulp
  below it. Also: plane parameter t == 1, ry == -radius and ry == 3.5 + radius, |H-P|xz == 7.25 (hit) / 8 (miss),
  player counts 0 / 1 with the hittable player in slot 0 / 1, owner == victim, and a shield pair at 1.3495 / 1.3505
  rad in a frame pitched 0.5 rad, so a wrong y component moves the angle.
- **0x8038DDDC homing_steer**: a target on each cone face, one AT the projectile, one just outside 2000 along a cone
  edge (x or y = 1400, z = 1500), two equidistant targets on opposite sides (the `<` / `<=` tie), and counts 1 / 2
  with the target in the slot after the last one.
- **0x8038F568 auto_aim**: the local target exactly (0, 0, 100), so yaw_t == pitch_t == 0 against an aim of 0 and
  the ROM makes no store. Any change of lead, row, table or offset makes one. Also: weapons 0 / 4 / 7 / 8 (both
  lead formulas and the `w < 8` edge), each cone face, one decrement step from 0 (stores exactly -0.01, which
  catches the one-ulp step constants), pitch from 1.0, and gates (count 1, count 0 aiming from slot 1, inactive,
  same team) with an off-centre target.
- **0x8038D798 radial_damage**: last-hit poisoned at the d2 == r2 edge (a damage-0 call becomes visible). Also:
  w == 1 with magnitude 20 / 1441797, the smallest magnitudes where trunc(mag * 0.35f) differs from one ulp
  below / above 0.35f (found by search). And count 1 with only P1 in range, plus a shield direction at ±1.3495 /
  1.3505 rad in a pitched frame.
- **0x803908D0 battle_init**: outputs poisoned (previous agent of this lane), plus the language byte 0x80140BDC set
  to 1..5.
- 0x8038CB20, 0x8038E114, 0x8038FCE0: designed states written earlier in this lane's run (comments in cases.c):
  kind relabels, flag phases, the held-mine state machine, fuse at one frame, bounced kind 3.

Mutation: `gamecore/battle/test/mutate.py FN PREFIX --per 160 --seed 7`, through `tools/harvest/slot.sh`. "Equivalent"
means a byte-identical object. Outputs are in `dumps/b13c/bx/mut/` (wave 1) and `dumps/b13c/bx/mut/w2/` (after the
wave-2 cases). Rows are in the docs/068 mutation table, which `tools/coverage/lane_evidence.py` reads.

| function | before | branch outcomes now | mutation | level |
|---|---|---|---|---|
| 0x8038CB20 battle_smoke_trails | V1 (52 %) | 53/54 = 98 % | 149/158 = 94 % | **V3** |
| 0x8038DA78 sweep_hit | V1 (70 %) | 30/30 = 100 % | 110/156 = 71 % -> **143/156 = 92 %** | **V3** |
| 0x8038DDDC homing_steer | V1 (72 %) | 32/32 = 100 % | 93/117 = 79 % -> **111/117 = 95 %** | **V3** |
| 0x8038E114 weapons_update | V1 (59 %) | 127/140 = 91 % | 135/155 = 87 % | **V3** |
| 0x8038F568 auto_aim | V1 (69 %) | 36/36 = 100 % | 111/158 = 70 % -> **144/158 = 91 %** | **V3** |
| 0x8038FCE0 battle_frame | V1 (74 %) | 73/76 = 96 % | 150/158 = 95 % | **V3** |
| 0x8038D798 radial_damage | V2 (57 %) | 16/16 = 100 % | 78/106 = 74 % -> **95/106 = 90 %** | **V3** |
| 0x803908D0 battle_init | V2 (76 %) | 8/8 = 100 % | 107/137 = 78 % (unchanged) | V2 |

0x803908D0 stays V2. Its 30 survivors, by analysis, are equivalent for any observable output:

- 3 are loop bounds (`<=` / ±1 on the 0x80399B40 and 0x80399B5C limits). The extra slot is overwritten by the next
  loop, or the 4-byte stride makes ±1 the same.
- 27 are the constant arguments of the ROM string lookups 0x80092E2C / 0x800B24EC: the language-bank
  (s8)(lang - 1) ± 1, and the a1 / a3 flags.

Over the five languages the lookups run a different number of instructions but return the same handles (145 bytes
written in every case). The harness does not compare call arguments, so these mutants cannot be killed with
memory-only evidence. A call-argument trace in the battle oracle would be needed (not attempted).

Remaining survivors in the V3 rows are mostly of these kinds:

- bump-allocator sizes 12 -> 11 / 13 (`bx_scratch_alloc` rounds up to 16, so they are equivalent);
- `count*size >= base+1` rewritten as `> base+1` / `+2` / `-1` (the same for integer counts);
- one-ulp changes of the 1.35f / 0.01f / 0.03f constants where the rounded result is identical.

## 3. Frontend / modes (51 rows): not moved in this batch

No frontend or modes row changed level. The time went to the battle set (8 rows, all with a measured path to V3).
What each group needs, from the batch 13 base run (`/tmp/b13c-base`, `branches_unexecuted.txt`, mutation records
in `tools/port/data/mutation/wave1.json` / `wave2-ui.json`):

- **V1 rows where only branch coverage is short** (mutation already ≥ 80 %): func_800CC8C8 / func_800CCA04 (7/10
  outcomes; the never-taken branches are the `value == stored byte` early returns of item types 4 / 5 / 6, at
  0x800CC954 / 990 / 9CC and the matching 0x800CCA90 / ACC / B08). Also menu_load_options (6/8; 0x800CE1F8,
  0x800CE288), func_800C1B60 (71 %), menu_options_screen (70 %), save_write_data, credits_screen. The next step is
  a capture line from menu_save_options (0x800CDEEC) on a menu dump holding a type 4 / 5 / 6 item, with `regs=a1`
  set to that item's stored byte. Not done.
- **V2 rows with mutation < 80 %** (sampled with `--per 8`): func_800A150C 4/7, func_800A1644 5/7, save_load_data 5/7,
  func_800C26C4 3/5, func_800C2430 2/3, func_800FC9F8 2/3, render_mode_select 5/8, main_menu_render 4/8,
  func_800DED78 1/8. These need designed lines in a `cases_gate_*` file aimed at the survivors (docs/087 sec. 5
  pattern), then `tools/port/mutgate.py --names ...`.
- **V2 rows with 0 mutants** (sync_acquire_menu, input_aux_handler, func_800B5570, resource_type_select,
  object_create, func_800A1E94): mutgate found no executed site, so the report cannot rank them V3 (">= 1 mutant").
  Needs a look at the line-coverage mapping, not new cases.
- results_screen_update (1/3): its survivors are equivalent (docs/087 sec. 5, the 0x800BF01C argument).
- **VACUOUS** (menu_transition, func_800CCEFC, func_800CDDE8 / DE88 / DED8, track_data_decompress): ROM wrote 0
  compared bytes and returns are constant in every captured state; they need a state where they write.
- **UNTESTED** (menu_back, menu_item_value_get, track_process_main, func_800CC040, func_800CD104): no case line
  reaches them.
- fe_track_venue_models (V1, 77.9 % with 1 HWONLY), fe_car_stats 75 %, fe_car_tint 76.9 %: unchanged from docs/087
  sec. 8.

## 4. Port bugs

None found. Every new battle case agrees with the ROM byte for byte.

## 5. Tooling note (patch, not applied)

`dumps/b13c/wave2ui_w2cap.patch`: `gamecore/wave2/ui/test.sh` sets `W2CAP` but does not pass it to its first oracle
run. When the caller does not export `W2CAP`, 624 case lines are skipped and 9 validated functions show as
UNTESTED, so the suite FAILs. That is how this lane's base run failed (`dumps/b13c/base.log`). With `W2CAP` exported
(as in the gate below) it passes.

## 6. Gate

`GC_BUILD_DIR=/tmp/b13c-gate W2_EV_JOBS=3 W2CAP=dumps/m64-w2-ui/cap sh gamecore/run_all.sh`, log
`dumps/b13c/gate.log`: **21 pass, 0 fail, 2 skip** (`ai`: no test.sh; `track`: legacy /tmp/m64ctl dumps absent). battle 641 cases + trace clean, frontend fe10 PASS, ported PASS, wave2/ui PASS (W2CAP exported).

## 7. Files

- `gamecore/battle/test/cases.c`, `gamecore/battle/test/cases3.c`: designed cases.
- `docs/068-battle-completion.md`: mutation table rows; the V1 worklist emptied.
- `tools/coverage/data/lane_evidence.tsv`: regenerated.
- `docs/097` (this file).
- `dumps/b13c/` (local): mutation outputs, chain scripts, gate log, patch.
