# 104 — batch 15 drafts: the lane b13a front-end drafts validated and registered

Batch 15, drafts lane. Scope: the lane b13a "playthrough" drafts that production did not register (docs/095 sec. 2.2,
docs/106 secs. 1 and 5): the RECORDS screen (`gamecore/frontend/fe10_ptrec.c`, incl. the state handler 0x80394058), the
RECORDS / TOTALS pages (`fe10_ptpg.c`, incl. `fe_records_page` 0x803AD57C), circuit select (`fe10_ptcir.c`, incl. the
state handler 0x8039C140 and `unl_circuit_progress` 0x8039B120) and the Controller Pak manager + misc (`fe10_ptpak.c`).
Already registered before this lane and not redone: 0x80393B3C, 0x80393004 (`fe10_ptrec_validated`), 0x800D510C,
0x80398B40, 0x80398BF0, 0x80001E58 (`fe10_ptpak_validated`), docs/106 sec. 3.2. Their oracle cases were run again here
(all identical).

Rules: docs/080 (V1 / V2 / V3), docs/056 sec. 9 incl. the 2026-11-13 / 2026-11-14 owner decisions (HWONLY rows with proof
in `tools/port/data/hwonly.tsv`, reviewed equivalent mutants in `tools/port/data/mutation/equivalent_manual.tsv`).

Result: **35 functions to V3 and registered** in production (`gamecore/ported/hand/playthru_adapters.c`: the lists
`fe10_ptrec_validated` (now all 10), `fe10_ptpg_validated` (7), `fe10_ptcir_validated` (12), `fe10_ptpak_validated`
(+8)). No function of the four files stays a draft. The playthrough gate's `totals` and `circuit` scripts PASS (sec. 6).
The docs/106 sec. 6 "port bug" of `fe_records_page` is a harness error, not a port bug (sec. 5).

## 1. Method

- Merge: main's harness (lane L, docs/106: targets `pgpage` / `pak` / ..., the draft entries run through their own
  PPPortInfo thunk, `run_entry` in `gamecore/frontend/test/fe10_w_ptrec.inc`) kept; the previous drafts agent's
  branch (`worktree-agent-a12f16e58613e709b`, 7ac88e8: unl_circuit_progress + 4 text helpers ported in fe10_ptcir.c,
  designed case generators `gen_cases_fe10_pt{rec_dr,rec_in,rec_small,pg,cir,pak}.py`) renamed onto main's target
  names. Two port changes from that branch kept: `fe_pak_draw` calls the separate ROM functions 0x803A7620 /
  0x803A7180 through `pp_call`, and `MaxPathZeroControls` passes the ROM's leftover a1 (sp+0x4C) to 0x800A1F18.
- Cases: every lane b13a entry capture of each function (`$DUMPS/b15L/caps`, `$DUMPS/b104/<group>/caps`, real cov10
  sessions from power-on with pad input only, replayed with the entry's registers), plus designed perturbations
  (generators above). New in this lane: cursor up / down with kind 0 offered from every row on the circuit screen
  (step_row's wrap and stop).
- Implicit interfaces, now global IPA maps (`gamecore/ported/test/ipa_maps.txt`, and `tools/port/data/argmaps.txt` as
  `func_XXXXXXXX args=`). Every ROM call site checked (jal + delay slot, disassembled from the captures):
  | callee | map | ROM call sites |
  |---|---|---|
  | `fe_cir_str_908` 0x8039B908 | s0, s1 | 0x8039BD78 (layout), 0x803A62D4, 0x803A68C4 (circuit draw) |
  | `fe_cir_str_988` 0x8039B988 | s0, s2 | 0x8039BD54, 0x803A6840 |
  | `fe_cir_str_a28` 0x8039BA28 | s0 | 0x8039BC4C, 0x803A6704 |
  | `fe_cir_str_ae0` 0x8039BAE0 | s0 | 0x8039BC10, 0x803A6680 |
  | `fe_pak_set_page` 0x80398B40 | s0 | 11 sites in 0x80398E70 / 0x803990D0 / pak list input, all `li/move s0` in the delay slot |
  | `fe_records_laps` 0x803ACF5C | s4 | 0x803ADB00 / 0x803ADB10 / 0x803ADB20 (s4 = 0, 1, 2) |
  | `fe_records_time` 0x803AC330 | a0, f12 | 0x803AC738, 0x803AC934, 0x803AC94C, 0x803AD058, 0x803AD318, ... (`lwc1 f12` / `div.s f12` before, a0 in the slot) |
- Branch bar: ROM conditional-branch outcomes of the oracle `-c` list, >= 80 % after HWONLY rows (sec. 3).
- Mutation: `gamecore/frontend/test/mutate_fe10.py --per 60 --seed 7`, one run per function body (`--funcs` the
  function, `--targets` its own target), plus one run per file over the file's shared static helpers against all the
  file's targets.

## 2. Per-function levels

Differentials = identical / total (invalid cases, where the ROM itself faults on the state, not counted). Branch
outcomes after the HWONLY rows of sec. 3. Mutation = killed / (mutants - equivalent).

| function | addr | oracle target | differentials (invalid) | branch outcomes | mutation (per 60, seed 7) | level |
|---|---|---|---|---|---|---|
| `fe_rec_screen` | 0x80394058 | rec_screen | 629/629 (1) | 72/72 | 56/60 = 93.3% | V3 |
| `fe_rec_records_input` | 0x8039338C | rec_input | 2262/2262 (1) | 171/172 = 99.4% | 54/60 = 90.0% | V3 |
| `fe_rec_leave` | 0x803932E4 | rec_leave | 16/16 | 8/8 | 24/24 = 100% | V3 |
| `fe_rec_page` | 0x803931C0 | rec_page | 400/400 | 14/14 | 29/32 = 90.6% | V3 |
| `fe_rec_pak_counts` | 0x803930B8 | rec_counts | 73/73 | 18/18 | 26/26 = 100% | V3 |
| `fe_rec_page_kind` | 0x80392F28 | rec_kind | 45/45 | 12/12 | 31/31 = 100% (3 equivalent) | V3 |
| `fe_rec_draw` | 0x803923B0 | rec_draw | 443/443 | 98/108 = 90.7% | 54/58 = 93.1% (2 equivalent) | V3 |
| `fe_rec_records_draw` | 0x803915E8 | rec_rdraw | 477/477 | 139/148 = 93.9% | 58/59 = 98.3% (1 equivalent) | V3 |
| `fe_records_page` | 0x803AD57C | pgpage | 280/280 (2) | 45/48 = 93.8% | 55/55 = 100% (2 equivalent) | V3 |
| `fe_records_list` | 0x803AA3D8 | pglist | 313/313 (9) | 80/86 = 93.0% | 56/60 = 93.3% | V3 |
| `fe_records_time` | 0x803AC330 | pgtime | 66/66 (8) | 11/11 (9 HWONLY) | 8/8 = 100% | V3 |
| `fe_records_laps` | 0x803ACF5C | pglaps | 120/120 | 8/8 | 38/38 = 100% | V3 |
| `fe_records_counts` | 0x803ACD5C | pgcounts | 72/72 | 11/11 (3 HWONLY) | 51/56 = 91.1% (4 equivalent) | V3 |
| `fe_records_stats` | 0x803ACA94 | pgstats | 66/66 | 17/18 = 94.4% | 50/52 = 96.2% (5 equivalent) | V3 |
| `fe_records_totals` | 0x803AD0D4 | pgtotals | 110/110 (2) | 41/44 = 93.2% | 52/56 = 92.9% | V3 |
| `fe_cir_row_ok` | 0x8039A448 | cir_row | 125/125, return varies | 10/10 | 12/12 = 100% | V3 |
| `fe_cir_models` | 0x8039A4D4 | cir_models | 260/260 | 101/110 = 91.8% | 58/60 = 96.7% | V3 |
| `fe_cir_leave` | 0x8039B00C | cir_leave | 70/70 | 14/14 | 30/30 = 100% | V3 |
| `fe_cir_build` | 0x8039B560 | cir_build | 29/29 | 10/10 | 54/60 = 90.0% | V3 |
| `fe_cir_layout` | 0x8039BB80 | cir_layout | 89/89 | 28/28 | 51/58 = 87.9% (2 equivalent) | V3 |
| `fe_cir_setup` | 0x8039BE48 | cir_setup | 102/102 (4) | 14/14 | 54/60 = 90.0% | V3 |
| `fe_cir_screen` | 0x8039C140 | cir_screen | 480/480 | 108/110 = 98.2% | 51/58 = 87.9% (2 equivalent) | V3 |
| `unl_circuit_progress` | 0x8039B120 | cir_unl | 170/170 | 14/14 | 57/57 = 100% | V3 |
| `fe_cir_str_908` | 0x8039B908 | cir_s908 | 52/52 | no cond. branch | 7/7 = 100% | V3 |
| `fe_cir_str_988` | 0x8039B988 | cir_s988 | 52/52 | no cond. branch | 17/17 = 100% | V3 |
| `fe_cir_str_a28` | 0x8039BA28 | cir_sa28 | 58/58 | 2/2 | 15/15 = 100% | V3 |
| `fe_cir_str_ae0` | 0x8039BAE0 | cir_sae0 | 58/58 | 2/2 | 11/11 = 100% | V3 |
| `fe_pak_screen` | 0x803990D0 | pak | 300/300 (3) | 28/28 | 53/56 = 94.6% | V3 |
| `fe_pak_list_input` | 0x80398C3C | paklist | 156/156 | 34/34 | 46/46 = 100% (2 equivalent) | V3 |
| `fe_pak_ctrl_input` | 0x80398E70 | pakctrl | 96/96 | 26/26 | 60/60 = 100% | V3 |
| `fe_pak_draw` | 0x803A7918 | pakdraw | 58/58 (6) | 4/4 | 29/29 = 100% | V3 |
| `fe_pak_draw_notes` | 0x803A7180 | paknotes | 44/44 (4) | 30/30 | 56/60 = 93.3% | V3 |
| `fe_pak_draw_ctrls` | 0x803A7620 | pakctrls | 62/62 (4) | 42/42 | 58/60 = 96.7% | V3 |
| `MaxPathZeroControls` | 0x800A2378 | maxpath | 258/258 (6) | 2/2 | 60/60 = 100% | V3 |
| `mines_object_hit` | 0x8010DCFC | mines | 76/76 (incl. lane G4 race-dump lines, docs/114) | 16/16 | 60/60 = 100% | V3 |

Shared static helpers (mutated against every target of their file): fe10_ptrec.c (cyc_val .. row_text, 19 helpers)
52/60 = 86.7%; fe10_ptpg.c (label .. list_note) 60/60 = 100%; fe10_ptcir.c (lang, prof, txt, maxw, step_row, row_ok,
string helpers) 24/30 = 80.0%; fe10_ptpak.c (sfx, cprint, spdh_y, list_find, msg_panel) 34/44 = 77.3% as measured,
34/34 = 100% with the 10 reviewed equivalents of sec. 4.

Re-run (unchanged, already registered): `fe_rec_setup` 42/42, 20/20; `fe_rec_rows` 198/198, 2/2; `fe_pak_set_page`
106/106, 7/8; `fe_pak_note_find` 105/105, 6/6; `apply_display_mode` 13/13; `ghost_race_setup` 92/92, 14/14.

## 3. HWONLY rows added (`tools/port/data/hwonly.tsv`, method `written`, 12 rows)

- `fe_records_time` 0x803AC330 (9 outcomes): its three IDO float->unsigned sequences (`ctc1 $31`; `cvt.w.s`; `cfc1`;
  `andi 0x78`): the fall-throughs of 0x803AC39C / 0x803AC42C / 0x803AC4C8 need an FCSR flag that the R4300 never sets
  (an out-of-range cvt.w.s traps instead), owner rule 2026-11-13; both outcomes of 0x803AC3C8 / 0x803AC458 /
  0x803AC4F4 lie inside those retry arms. The designed overflow cases (`seconds ... (overflow)`) fault in the REF
  (invalid), as the rule says.
- `fe_records_counts` 0x803ACD5C (3 outcomes): the loop `$s1 = 0 .. 2` (init 0x803ACDD0, +1 0x803ACF14, exit at 3
  0x803ACF20) dispatches on $s1 with == 0 / == 1 / == 2 / == 3 tests; after the first two failed, $s1 == 2, so the
  fall-through of 0x803ACE78 and both outcomes of the == 3 test 0x803ACE84 never run (constant trip count class).

## 4. Mutation survivors

Per function the survivors are 2..7 of 60, all above the bar. Reviewed equivalents (rows in
`tools/port/data/mutation/equivalent_manual.tsv`): the 10 survivors of `msg_panel` (fe_pak_draw's message panel,
pages 3 / 4) are its three stores of 0x800BE078's outgoing stack arguments (sp+0x10 / 0x14 / 0x18). The pp_call on
the next line places the same words in the same slots (inside PP_FRAME_ROM, `pp_fallback_sp` is `pp_sp`), so no read
ever sees the mutated store. This is the shadow-stack argument mirroring that mutate_fe10.py already exempts for
fp-relative lines. The same mutants are killed when the stores are changed to other values (checked by hand: a
second-argument change of the 0x800B669C call on the line above is killed on the panel cases).

Remaining survivors in fe10_ptcir.c's helpers (6 of 30), not listed as equivalent: `lang()` -1 -> +1 and its address
+1, and `txt`'s last argument 1 -> 2 (all three feed the text-table callee 0x800B24EC; no case distinguishes them, the
language byte designs of fe_cir_build included); the `step_row` wrap constant 3 -> 4 (not killed by the up-from-row-0
designs). Two more change nothing by inspection but are not listed either: `maxw` `<` -> `<=` (equal values store the
same word) and `step_row` `dir > 0` -> `>=` (dir is +1 / -1 at both call sites). The helper set is at the bar (80.0 %);
every circuit function is >= 87.9 % on its own body.

Tool note: the first pak-helper run measured 11/44. It overlapped a rewrite of the shared case file (a mutant that
reads a truncated case file exits 0 and counts as a survivor). Re-run on a separate copy: 34/44. The other runs only
gain from this (truncation can only add survivors), so their rates are lower bounds.

## 5. The docs/106 sec. 6 "port bug" in `fe_records_page` was the harness

docs/106 sec. 6 found `fe_records_page` writing different text from the ROM (C 0x22 where the ROM keeps 0x20 / 0x1D at
0x8012ADxx) on 3 of its 15 TOTALS captures (`totals_f803AD57C_8`, `_9`, `_11`, left out as `KFAIL_CAPS`). Cause:
`fe_records_page` calls `fe_records_laps` 0x803ACF5C, whose page is an implicit input in **s4** (ROM: `jal 0x803ACF5C`
with `move s4, zero` / `li s4, 1` / `li s4, 2` in the delay slot). The oracle runs callees as ROM code, and without an
IPA map the ROM copy of 0x803ACF5C ran on the C side with a stale s4, so it drew another page's rows. With the map
`803ACF5C s4` (only that line: tested by removing each map in turn) all 3 captures are identical. The 3 captures are
back in the case set (`KFAIL_CAPS` is empty). In production both functions are C ports that pass the page as an argument,
so the shipped code was never affected. There is no port bug in the four files.

## 6. Gates

| check | result |
|---|---|
| `sh gamecore/frontend/test.sh` (GC_BUILD_DIR=/tmp/b15D-fet2) | ALL VALIDATIONS PASSED, `PASS fe10` |
| `tools/playable/playthru_gate.sh --resources /tmp/verify13/pt/resources totals circuit` (GC_BUILD_DIR=/tmp/b15D-pt2) | PASS (table below) |
| `tools/playable/run --resources /tmp/verify13/pt/resources --modes` (GC_BUILD_DIR=/tmp/b15D-pt2m) | modes verdict PASS (11 scripts, 0 stubs) |

```
script     verdict stubs first_stub               final                      waits  end   stub_list
totals     PASS   0     -                        0x00002000                 0      yes   -
circuit    PASS   0     -                        0x00800000                 0      yes   -
playthrough gate: PASS
```
(run on the tree merged with main e9736c0, incl. f8c5f18, which restores the func_800E7038 word compare; before that merge every
playthrough script stopped at the menus for that reason, not these ports.)

Coverage data regenerated (`tools/coverage/lane_evidence.py`, `tools/coverage/reachmap.py report`; this lane ran no
report.py part, so `evidence.tsv` is unchanged): live inventory done **1407 -> 1441** of 1664 (V3 1173, 54 HWONLY
excluded); the 35 rows read from sec. 2 (MaxPathZeroControls and mines_object_hit were already V3 through lane G4,
docs/114 sec. 5). The circuit feature's anchors 0x8039C140 / 0x8039B120 are V3 now.

## 7. What stays unported here, and why

Nothing in the four draft files: every PPPortInfo entry of fe10_ptrec / ptpg / ptcir / ptpak is now in a registered
list. Two related points remain outside this lane:
- `unl_circuit_progress` also has an older port in `gamecore/unlocks/cheats.c` (docs/054), not linked into production.
  The registered one is fe10_ptcir.c's (oracle-validated here). The cheats.c copy is a duplicate to retire.
- `func_803A6F2C` (pak manager page 2 drawer, delete confirm) is called by `fe_pak_draw` but is stubbed in its cases
  ("not under test"). It has no port. The playthrough gate never reaches it (no Controller Pak), and `pakmgr` in the
  modes run does not open page 2.

## 8. Reproduce

```
GC_BUILD_DIR=/tmp/b15D-fet sh gamecore/frontend/test.sh
python3 gamecore/frontend/test/gen_cases_fe10.py > CASES            # DUMPS = the main checkout's dumps/
python3 gamecore/frontend/test/mutate_fe10.py x CASES --file gamecore/frontend/fe10_ptpg.c --funcs fe_records_page --targets pgpage --per 60 --seed 7
GC_BUILD_DIR=/tmp/b15D-pt bash tools/playable/playthru_gate.sh --resources /tmp/verify13/pt/resources totals circuit
python3 tools/coverage/reachmap.py report
```
