# 113 — batch 15, lane G3: race, battle and input evidence

Scope: the live, not-done functions (`tools/coverage/data/levels.tsv` class V1 / V2 / UNTESTED / VACUOUS /
UNPORTED, not in `dead.tsv`) whose inventory subsystem (`tools/plan/inventory/functions.csv`) is race, battle or
input. At the lane start that was **35 functions**: V1 19, V2 14, VACUOUS 1, UNPORTED 1. It includes 8 race
functions that lane U attributed after lane G took its scope, so lane G never saw them. Lane G
(`worktree-agent-acb54491ca6450e72`, docs/109) handed over the rest after committing: the 5 battle rows (V3 via
`gamecore/battle/test/cases4.c`), stat_race_start (ported, V3), countdown_handler, stat_race_update and the
func_800E7134 y-axis fix. Lane G was merged twice: at the start, and again after its final commit (docs/109).

Rules: docs/080 (levels) and docs/056 sec. 9, including the owner decisions of 2026-11-14 (approved
never-happens classes, reviewed equivalent mutants). Method as docs/107 and docs/109. Every case line is a real
dump or emulator entry capture with a commented edit (`patch=` / `regs=`), and that edit is applied to both the
ROM run (mipsi) and the port. A line is kept only if the ROM ran it cleanly and the port agrees.

## 1. Result

| | lane start | after |
|---|---|---|
| scope (35) done | 0 | **32** = V3 31 + NOMUT 1 |
| scope not done | 35 | **3** (V1: input_deadzone_apply, func_800E7038, game_results_input) |
| of which lane G committed before the hand-off | — | 9 (battle 5, stat_race_start, countdown_handler, stat_race_update, func_800E7134) |
| of which this lane did | — | 23 (22 V3 + 1 NOMUT) |
| live inventory done (`reachmap.py report`) | 1305 (main-side snapshot kept at the merge) | **1369**. This includes lane G's merged work in wave 1 and wave 2 ui / vehicle / world, which this lane's gate re-measured |

**Port bug fixed (1):** func_800E7038 0x800E7038, the wait on the controller bit pattern. In the ROM this is a
BYTE compare: 0x800E7100 `lbu t8,0(v1)` and 0x800E7108 `bne t8,v0(=128)`, plus the spin at 0x800E7110 / 0x800E7114
`beql`. 0x80111950 is the u8 bit-pattern out-parameter of osContInit (0x800E77BC `addiu a1,a1,0x1950` /
`jal 0x80009450`). The draft took the decomp's `extern s32 D_80111950` and compared the WORD with 128. With the
bytes `00 00 00 80` the port spins forever where the ROM returns; with `80 xx xx xx` the ROM waits and the port
does not. The fix is in `gamecore/wave2/ui/overrides/func_800E7038.c`, and the same code also lives in the static
copy inside `overrides/func_800E7134.c` (fix 3), since func_800E7134 calls it. Both overrides are copied to `gen/`,
and both are shipped (dispatch.tsv, registry). One designed line checks the fixed compare: patch
w:80111950:00000080, where the ROM returns and the old port spun. The same s32 compare is also in the unvalidated,
unshipped draft `gamecore/wave2/ui/unvalidated/func_800E73D8.c`. I reported it there and did not change it.

**Tool fix:** `tools/port/hwonly.py` `_preds`. A delay slot no longer falls through on its own: after `jr`, `j` or
`b` the next instruction is not a successor. Before the fix, the constant-flow check of the `fpe` method saw a
fake predecessor and missed real IDO float→int flag tests. This made the following mechanical:
func_800D2128 0x800D22A0 / 0x800D22D4 (fallthrough) and place_cars_in_order 0x800F5620 / 0x800F564C.

**Oracle harness note (no port bug):** input_process_controller 0x800AD734 takes IPA inputs
(s1,s2,s3,a3,s5,s6,s7,fp,f24; `tools/port2/ui/argmaps.txt`). The ui oracle gets them from its build-time
`ipa_maps.txt`, which concatenates `test/ipa_maps_ui.txt` and the shared maps. A lane script that passed a
non-existent `gamecore/wave2/ui/test/ipa_maps.txt` reported false FAILs on input_deadzone_apply. Lane scripts now
take the oracle options from the evidence dir's `opts.txt`.

## 2. Per function (before → after)

Before = `levels.tsv` class and `evidence.tsv` at the lane start (main + merged lane G WIP). After = the
regenerated snapshot. Branch % is of 2 × branches after HWONLY; kill = killed / counted mutants after reviewed
equivalents (`--per 8`).

| function | addr | part | before (br % / kill) | after | br % (branches) | contexts | kill | how |
|---|---|---|---|---|---|---|---|---|
| func_8008A704 | 0x8008A704 | wave1 | V2 100 / 0/1 | **NOMUT** | 100 (1) | 23 | – | the only mutant is equivalent (dead OSMesg slot) |
| Input_SetAnalogBounds | 0x80094E00 | wave1 | V2 100 / 6/8 | **V3** | 100 (4) | 24 | 6/6 | 2 equivalents (at 0 both arms store 0) |
| car_reset_position (deflate fill_window) | 0x800AA454 | wave1 | V1 41 / 6/8 | **V3** | 91 (22) | 43 | 8/8 | 9 designed deflate states in scratch RAM |
| input_process_controller | 0x800AD734 | wave2/ui | V2 80 / 6/8 | **V3** | 80 (15) | 27 | 6/7 | 1 equivalent (dead y component) |
| input_deadzone_apply | 0x800ADD58 | wave2/ui | V1 67 / 4/6 | V1 | 69 (69) | 32 | 4/6 | sec. 4 |
| menu_input_process | 0x800B6BEC | wave2/ui | V2 87 / 6/8 | **V3** | 87 (19) | 27 | 6/7 | 1 equivalent (dead strcpy buffer) |
| race_position_update | 0x800BE7BC | wave2/vehicle | V1 7 / 0/1 | **V3** | 100 (7) | 26 | 4/4 | strings + negative letter spacing; 1 equivalent |
| race_setup_2 | 0x800BEAA0 | wave1 | V2 80 / 6/8 | **V3** | 80 (23) | 33 | 7/7 | poisoned list head; 1 equivalent |
| func_800C4F68 | 0x800C4F68 | wave2/vehicle | V1 59 / 6/7 | **V3** | 94 (27) | 42 | 7/7 | start-slot mapping per player / mode |
| menu_controller_remap | 0x800CF69C | wave2/ui | V1 80 / 5/7 | **V3** | 81 (37) | 28 | 6/7 | stalled-player states |
| func_800D2128 | 0x800D2128 | wave1 | V1 43 / 6/7 | **V3** (23 HWONLY excl.) | 100 (24) | 42 | 6/6 | format 99 / 102 / other lines; 5 written + 2 fpe rows |
| func_800D348C | 0x800D348C | wave2/world | V1 52 / 4/8 | **V3** (1 HWONLY excl.) | 82 (46) | 10 | 8/8 | branch-path states, battle mode 6 |
| func_800DE860 | 0x800DE860 | wave1 | V2 81 / 3/6 | **V3** | 90 (29) | 17 | 6/6 | gap == k2 exactly, poisoned slot 6 |
| func_800E56F8 | 0x800E56F8 | wave2/vehicle | V1 43 / 5/7 | **V3** | 83 (43) | 30 | 6/7 | 24 per-car states (car 0) |
| func_800E627C | 0x800E627C | wave1 | V1 61 / 5/8 | **V3** | 96 (14) | 25 | 7/7 | d == ±0.01 exactly; 1 equivalent |
| func_800E6460 | 0x800E6460 | wave1 | V1 48 / 4/8 | **V3** | 86 (21) | 24 | 8/8 | 10 throttle / brake map states |
| func_800E7038 | 0x800E7038 | wave2/ui | V1 62 / 2/3 | V1 | 62 (4) | 31 | 2/4 | **bug fixed**; sec. 4 |
| func_800E7134 | 0x800E7134 | wave2/ui | V3 (lane G) | **V3** | 83 (15) | 27 | 7/7 | re-measured after fix 3 |
| func_800E7DD0 | 0x800E7DD0 | wave1 | VACUOUS 44 / – | **V3** | 97 (17) | 4 | 7/7 | 11 designed team / mode states |
| graphics_chunk | 0x800F497C | wave2/world | V1 77 / 6/8 | **V3** | 96 (13) | 11 | 8/8 | nonzero hit matrix etc. |
| graphics_chunk_b | 0x800F4B8C | wave1 | V2 82 / 6/8 | **V3** | 82 (11) | 4 | 7/7 | minimum-store line; 1 equivalent |
| place_cars_in_order | 0x800F54C0 | wave2/world | V1 64 / 5/8 | **V3** (3 HWONLY excl.) | 95 (11) | 10 | 7/7 | 1 equivalent; fpe rows |
| finish_state_alt | 0x800F8B70 | wave2/vehicle | V1 36 / 3/4 | **V3** | 95 (11) | 38 | 7/7 | finish path on race_t1, mode-1 slot loop; 1 equivalent |
| countdown_handler | 0x800FBC30 | wave2/vehicle | V3 (lane G) | V3 | 91 (11) | 51 | 7/8 | lane G |
| stat_race_start | 0x800FE080 | wave2/vehicle | V3 (lane G port) | V3 | 97 (17) | 3 | 11/12 | lane G |
| stat_race_update | 0x800FE5B0 | wave1 | V3 (lane G) | V3 (4 HWONLY) | 92 (15) | 28 | 7/7 | lane G |
| stat_lap_split | 0x800FEA00 | wave1 | V2 95 / 3/6 | **V3** | 95 (10) | 3 | 6/6 | exact float equalities (threshold == x²) |
| game_timer_display | 0x800FECA4 | wave2/vehicle | V1 50 / 4/6 | **V3** | 100 (2) | 22 | 6/6 | pad index ≠ 0 |
| game_results_input | 0x800FF724 | wave2/ui | V1 24 / 2/7 | V1 | 52 (31) | 20 | 2/7 | sec. 4 |
| race_finish | 0x80107AF4 | wave2/vehicle | V2 86 / 3/4 | **V3** | 86 (14) | 7 | 3/3 | 1 equivalent (callee masks the byte) |
| battle_mine_trigger, HUD handle release, battle_lock_release, sonic_ring, battle_init | 0x8010C7F4, 0x8038A95C, 0x8038AA14, 0x8038D498, 0x803908D0 | battle lane | V2 | V3 | – | – | – | lane G, `cases4.c` (docs/068 sec. 8) |

## 3. Counting rows added

- `tools/port/data/mutation/equivalent_manual.tsv`: 15 rows, each with its proof. func_8008A704 (dead message slot),
  Input_SetAnalogBounds ×2, menu_input_process (dead strcpy buffer sp+112), race_finish (func_800B7360 masks
  `andi 0xff`), graphics_chunk_b and place_cars_in_order (the `which == 0` swap only changes the order of identical,
  self-contained record updates), race_setup_2 (shape s16/u16: switch default either way), func_800E627C (x − x =
  +0.0), race_position_update line 66 (the count limit never truncates), finish_state_alt line 28 (i never reaches
  7), func_800D2128 (±0.0 converts to 0), input_process_controller (dead y component).
- `tools/port/data/hwonly.tsv`: 6 `written` rows in approved classes. func_800D2128 0x800D23B8 / 0x800D23E4: the
  late-scheduled float→int flag test of the hundredths conversion. func_800D2128 0x800D21DC / 0x800D22FC /
  0x800D240C: value-range fix-ups (value ≥ 0 after the clamp). func_800D348C 0x800D34E4: an lhu count is never
  negative. Plus the 5 mechanical fpe / arm rows the fixed `_preds` finds (sec. 1). I did not commit `hwonly.py
  scan` wholesale: in this clone's build it would have dropped musyx rows of lane A (stale musyx part), so only the
  scope's new rows were taken from it.
- `tools/port/data/hwonly_proposed.tsv` (owner call, read by nothing): 5 rows. func_800E7038 (3: the thread-cleared
  spin-wait), finish_state_alt 0x800F8BD4 (a loop exit at 7 that no state reaches; the proof depends on callee
  returns, which is not an approved class), func_800D348C 0x800D3700 (a redundant mode-5 test dominated by
  0x800D364C).

## 4. Not done

- **func_800E7038** (V1 5/8, kill 2/4). All 3 missing outcomes and both surviving mutants sit in the wait on byte
  0x80111950 == 128. Only another thread ends that wait, so within one thread the wait never exits. Thread-triggered
  spin-waits are not an approved class, so the rows are proposed. Once the owner approves them, this function is
  4/4 outcomes and 2/2 kills.
- **input_deadzone_apply** (V1 69 %, 95 of 138 outcomes; 111 needed). It casts a segment through the track quadtree
  against polygons. The missing outcomes need quadtree cells / polygon sets that hit specific node masks and child
  offsets, and the 12 designed start / end segments added only 2. It needs designed quadtree / polygon structures,
  not perturbations.
- **game_results_input** (V1 52 %, 32 of 62 outcomes; was 24 %). The global race-result edits doubled the coverage.
  The rest sits behind visible sprites with t7 / t6 selector fields, and pointing `a0` at a designed sprite did not
  reach them: the sprites stay hidden. It needs the real sprite addresses of the parent 0x800D91A0 (or a designed
  sprite list).

Also: 3 wave2/loop rows (arb_rate_set, func_800B9740, func_8010A7A4) show V3 → V2 in the regenerated snapshot.
They come from lane G's spliced loop evidence (docs/109), not from this lane's runs.

## 5. Files and how to reproduce

| file | what |
|---|---|
| `gamecore/ported/test/cases_gate_b15g3_designed.txt` | wave-1 designed lines (func_800E627C, stat_lap_split, func_800DE860, graphics_chunk_b, race_setup_2, func_800E6460, func_800D2128, func_800E7DD0, car_reset_position) |
| `gamecore/wave2/{ui,vehicle,world}/test/cases_gate_harvest_b15g3d.txt` | wave-2 designed lines |
| `gamecore/wave2/ui/{overrides,gen}/func_800E7038.c`, `func_800E7134.c` | bug fix (sec. 1) |
| `tools/port/hwonly.py` | `_preds` delay-slot fix |
| `tools/port/data/{hwonly,hwonly_proposed}.tsv`, `mutation/equivalent_manual.tsv`, `mutation/*.json` | counting rows, mutation archive |
| `tools/coverage/data/*` | regenerated |

Build: `/tmp/b15G3-g` (an APFS clone of lane G's gate build). Gate: `gamecore/run_all.sh --only
ported,wave2/ui,wave2/vehicle,wave2/world,battle`, all PASS. Mutation: `mutgate.py` / `mutgate_w2.py --names …
--per 8`, archived by mutarchive. The fresh build json files were moved aside before the report. Then:
`reachmap.py evidence --build-dir /tmp/b15G3-g --parts wave1,wave2/ui,wave2/vehicle,wave2/world` and
`reachmap.py report`. The line generators are local and untracked (`dumps/b15G3/gen_*.py`) and read every constant
from the dumps at generation time.
