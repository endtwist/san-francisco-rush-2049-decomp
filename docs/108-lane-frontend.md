# 108 — Batch 15 lane F: frontend / modes / hud evidence toward V3

Lane F of batch 15. Scope: the live, not-done functions of subsystems `frontend`, `modes` and `hud`
(`tools/plan/inventory/functions.csv`) whose class in `tools/coverage/data/levels.tsv` was V1, V2, UNTESTED or VACUOUS:
**62 rows** (frontend 40, modes 18, hud 4). Not in scope: LANE / E2E rows (lane L) and the UNPORTED drafts in
`gamecore/frontend/fe10_ptrec.c`, `fe10_ptpg.c`, `fe10_ptcir.c`, `fe10_ptpak.c` (another agent). Rules: docs/080 (levels,
oracle, mutation), docs/056 sec. 9 (owner counting rules: HWONLY, never-taken loop exits, NOMUT, ...), docs/070
batches 13 / 14, docs/095 / docs/105 (capture and feeding conventions).

Result: **26 of the 62 rows reach a done class (25 V3, 1 NOMUT; one of the V3 rows, menu_back, is a wave-2 draft that production does not ship, sec. 4), 4 more move up a level, 32 do not move (reasons in sec. 4). Live done 1059 -> 1085 of 1664. No port bug; three harness gaps fixed (callee register maps), two oracle tooling issues reported (sec. 5).**

## 1. Method

1. **Real entry captures** of every in-scope function. `dumps/b15F/emucap.py` (local, a copy of `dumps/b13a/emucap.py`:
   the cov10 frontend + the harvest10 entry-capture core in a private copy `/tmp/m64-harvest-b15F`) ran 14 cov10
   sessions from power-on with pad input only (pakcreate, ghost2, ghost, options, stunt4p, attract, pakhotplug,
   race1p, rumble, practice, battle2p, stunt, circuit, totals) with the 62 addresses armed (spread + guided captures,
   flags `e` / `r`): 2,771 captures. `dumps/b15F/convert.py` (local) renamed them into the harvest layout
   `dumps/harvest10/fe15/<session>/cap/NAME_k` (2,705 for registry names), and `tools/harvest/feed.py --shard fe15`
   (shard table `tools/harvest/shards/fe15.tsv`, new) judged them against each part's oracle and kept the lines that add
   evidence: `gamecore/ported/test/cases_gate_harvest_fe15.txt` (29 lines) and
   `gamecore/wave2/ui/test/cases_gate_harvest_fe15.txt` (7 lines; the menu_back pair carries `args=s1`, added by
   hand, sec. 2). Captures are local and never committed; lines SKIP
   without them.
2. **Designed lines** (docs/087 sec. 5 pattern): a real state (one of the captures above or a repo fixture) with a written
   edit applied identically to the ROM (mipsi) side and the C side, kept only if the two agree. Wave 1:
   `gamecore/ported/test/cases_gate_fe15.txt` (new, 677 case lines, each block commented with the outcome or the survivor
   it aims at). Wave 2 / ui: a marked block at the end of `gamecore/wave2/ui/test/cases_designed.txt` (94 lines; that file
   is the batch's designed-case input of `tools/port/w2_evidence.sh`).
3. **Mutation**: `tools/port/mutgate.py --per 20 --names ...` (wave 1) and `tools/port/mutgate_w2.py ui --per 20 --names ...`
   (wave 2), archived by `tools/port/mutarchive.py` into `tools/port/data/mutation/wave1.json` / `wave2-ui.json`.
   `--per 20` (instead of the default 8) samples more of each function's executed sites; the bar is unchanged
   (kill rate >= 80 %).
4. **Gates**: `gamecore/ported/test.sh` PASS (0 FAIL), `gamecore/wave2/ui/test.sh` PASS, with
   `GC_BUILD_DIR=/tmp/b15F-base`, `JOBS=2`, `W2_EV_JOBS=2`.

## 2. Harness fixes (no port source changed)

- **Register maps of IPA ROM callees** (`tools/port/data/argmaps.txt` -> regenerated `gamecore/ported/test/ipa_maps.txt`;
  `gamecore/wave2/ui/test/ipa_maps_ui.txt`). Without them the C side's call of the ROM callee placed the arguments in
  a0..a3 and the ROM code read garbage:
  - `func_800CBF2C` 0x800CBF2C = `s1, s0, s3` (handle, back flag, select flag; callers 0x800CC194 / 0x800CC824 /
    0x800F6F10). menu_item_value_get's two real captures FAILED ("bad address 0 at 0x800CBF34") until the map existed.
  - `draw_speedometer` 0x800C7818 = `fp, sp+4` (handle in fp, flag in the caller's sp+4; 0x800CCF8C / 0x800CCFA0).
    func_800CCEFC's bind path FAILED the same way.
  - `menu_back` 0x800CBE08 = `s1` (also in the wave-2 map file). The feed's "finding" for menu_back (C faults at
    address 1) was a capture line without `args=s1`; with it both captures agree.
- **HWONLY `written` rows** (`tools/port/data/hwonly.tsv`, owner rule "never-taken loop outcomes", 2026-11-13):
  - 0x800CE1EC (menu_load_options) 0x800CE288 taken: constant trip count 3, loop peeled by IDO ($v0 = sp+0x38 incremented
    to sp+0x3C before the first test against $a0 = sp+0x44).
  - 0x800CADA4 (hud_render) 0x800CB084 taken: constant trip count 3 ($v1 = 0 incremented to 1 before the first test
    against $s0 = 3, set at 0x800CAE1C and never written again).

## 3. Per function

Before = the committed `levels.tsv` / `evidence.tsv` at the start of the lane; after = the regenerated snapshot
(sec. 6). Branch outcomes are ROM conditional-branch outcomes under the oracle (HWONLY outcomes excluded where
noted); mutation = killed / non-equivalent mutants on executed lines (the archived run that counts).

| function | addr | before | branch outcomes before | mutation before | after | branch outcomes after | mutation after |
|---|---|---|---|---|---|---|---|
| render_mode_select | 0x8008E19C | V2 | 83 % of 6 | 5/8 | V3 | 100 % of 6 | 18/20 |
| func_80097694 | 0x80097694 | V1 | 65 % of 34 | - | V3 | 100 % of 34 | 16/18 |
| check_mpath_save | 0x800A13E8 | V1 | 50 % of 8 | 2/3 | V1 | 62 % of 8 | 2/3 |
| func_800A150C | 0x800A150C | V2 | 93 % of 30 | 4/7 | V3 | 97 % of 30 | 13/16 |
| func_800A1644 | 0x800A1644 | V2 | 87 % of 38 | 5/7 | V3 | 92 % of 38 | 17/17 |
| unl_memcmp | 0x800A1910 | V2 | 90 % of 20 | 6/8 | V3 | 100 % of 20 | 8/8 |
| func_800A1BB4 | 0x800A1BB4 | V1 | 50 % of 12 | 2/6 | V1 | 50 % of 12 | 2/6 |
| track_data_decompress | 0x800A1F18 | VACUOUS | 15 % of 26 | - | VACUOUS | 15 % of 26 | - |
| track_process_main | 0x800A2D4C | UNTESTED |  | - | UNTESTED |  | - |
| track_render_process | 0x800A377C | V1 | 16 % of 134 | 2/5 | V1 | 16 % of 134 | 2/5 |
| save_write_data | 0x800AF06C | V1 | 33 % of 30 | 7/7 | V1 | 33 % of 30 | 7/7 |
| save_load_data | 0x800AF690 | V2 | 88 % of 8 | 5/7 | V3 | 100 % of 8 | 18/19 |
| cpak_read | 0x800B0180 | V1 | 72 % of 32 | 3/8 | V2 | 97 % of 32 | 11/19 |
| object_manager_update | 0x800B3FA4 | V1 | 71 % of 38 | 4/7 | V3 | 100 % of 38 | 16/18 |
| slot_state_setup | 0x800B4200 | V1 | 75 % of 8 | 6/8 | V1 | 75 % of 8 | 6/9 |
| results_screen_update | 0x800BF024 | V2 | 100 % of 2 | 1/3 | V2 | 100 % of 2 | 1/3 |
| func_800C1B60 | 0x800C1B60 | V1 | 71 % of 70 | 7/7 | V3 | 94 % of 70 | 7/7 |
| func_800C2430 | 0x800C2430 | V2 | 93 % of 30 | 2/3 | V3 | 100 % of 30 | 12/13 |
| func_800C26C4 | 0x800C26C4 | V2 | 80 % of 30 | 3/5 | V3 | 100 % of 30 | 14/14 |
| draw_speedometer | 0x800C7818 | UNTESTED |  | - | UNTESTED |  | - |
| playgame_state_change | 0x800CA3B4 | V1 | 16 % of 116 | 3/6 | V1 | 16 % of 116 | 3/6 |
| hud_render | 0x800CADA4 | V1 | 79 % of 68 | 5/7 | V2 | 87 % of 68 | 12/16 |
| menu_item_select | 0x800CBBD4 | V1 | 75 % of 20 | 7/7 | V3 | 95 % of 20 | 7/7 |
| menu_back | 0x800CBE08 | UNTESTED |  | - | V3 | 100 % of 2 | 20/20 |
| menu_transition | 0x800CBE8C | VACUOUS | 25 % of 4 | - | V3 | 100 % of 4 | 18/18 |
| func_800CC040 | 0x800CC040 | UNTESTED |  | - | V1 | 3 % of 36 | - |
| menu_item_value_get | 0x800CC804 | UNTESTED |  | - | NOMUT | 0 branches | - |
| func_800CC8C8 | 0x800CC8C8 | V1 | 70 % of 10 | 6/6 | V3 | 100 % of 10 | 6/6 |
| func_800CCA04 | 0x800CCA04 | V1 | 70 % of 10 | 5/5 | V3 | 100 % of 10 | 5/5 |
| func_800CCB40 | 0x800CCB40 | V1 | 25 % of 4 | - | V1 | 75 % of 4 | - |
| func_800CCE5C | 0x800CCE5C | UNTESTED |  | - | UNTESTED |  | - |
| func_800CCEFC | 0x800CCEFC | VACUOUS | 8 % of 12 | - | V1 | 42 % of 12 | - |
| func_800CD058 | 0x800CD058 | V1 | 25 % of 4 | 3/3 | V1 | 25 % of 4 | 3/3 |
| func_800CD104 | 0x800CD104 | UNTESTED |  | - | UNTESTED |  | - |
| menu_confirm_dialog | 0x800CD544 | UNTESTED |  | - | UNTESTED |  | - |
| func_800CDDE8 | 0x800CDDE8 | VACUOUS | 67 % of 6 | - | V3 | 100 % of 6 | 12/12 |
| func_800CDE88 | 0x800CDE88 | VACUOUS | 83 % of 6 | - | V3 | 100 % of 6 | 13/13 |
| func_800CDED8 | 0x800CDED8 | VACUOUS | 0 branches | - | V3 | 0 branches | 4/4 |
| menu_load_options | 0x800CE1EC | V1 | 75 % of 8 | 5/6 | V3 | 100 % of 8 | 5/6 |
| menu_options_screen | 0x800CE358 | V1 | 70 % of 108 | 8/8 | V3 | 91 % of 108 | 8/8 |
| difficulty_select | 0x800D2A74 | V1 | 62 % of 16 | - | V3 | 100 % of 16 | 18/19 |
| credits_screen | 0x800D6698 | V1 | 10 % of 10 | 3/3 | V1 | 10 % of 10 | 3/3 |
| replay_save_prompt | 0x800DABDC | V1 | 64 % of 36 | 6/8 | V1 | 64 % of 36 | 6/8 |
| attract_mode_handler | 0x800DC88C | UNTESTED |  % of 4 | - | UNTESTED |  % of 4 | - |
| attract_demo_handler | 0x800DC99C | UNTESTED |  % of 30 | - | UNTESTED |  % of 30 | - |
| func_800DCCE0 | 0x800DCCE0 | V2 | 100 % of 2 | 6/8 | V3 | 100 % of 2 | 9/9 |
| attract_video_handler | 0x800DCDF4 | V1 | 50 % of 18 | 4/8 | V1 | 50 % of 18 | 4/8 |
| func_800DD0C0 | 0x800DD0C0 | V2 | 92 % of 26 | 6/8 | V2 | 92 % of 26 | 6/8 |
| control_settings | 0x800DD4AC | V1 | 21 % of 48 | 6/6 | V1 | 21 % of 48 | 6/6 |
| save_settings | 0x800DE20C | UNTESTED |  % of 22 | - | UNTESTED |  % of 22 | - |
| main_menu_render | 0x800DEC8C | V2 | 83 % of 6 | 4/8 | V3 | 100 % of 6 | 16/19 |
| func_800DED78 | 0x800DED78 | V2 | 82 % of 28 | 1/8 | V3 | 100 % of 28 | 17/17 |
| mode_select_handler | 0x800DEF68 | V1 | 47 % of 96 | 2/7 | V1 | 47 % of 96 | 2/7 |
| attract_or_transition | 0x800EDDC0 | V1 | 41 % of 44 | 3/4 | V1 | 43 % of 44 | 3/4 |
| explosion_effect | 0x800EF8F4 | V2 | 80 % of 42 | 3/6 | V2 | 80 % of 42 | 3/6 |
| func_800FC9F8 | 0x800FC9F8 | V2 | 94 % of 32 | 2/3 | V3 | 100 % of 32 | 8/8 |
| debug_collision | 0x800FD024 | V1 | 25 % of 28 | - | V1 | 25 % of 28 | - |
| func_80109468 | 0x80109468 | V1 | 58 % of 114 | 5/7 | V1 | 66 % of 114 | 5/7 |
| fe_track_venue_models | 0x8038CD14 | V1 |  | - | V1 |  | - |
| fe_car_snd_release | 0x80390D2C | V1 |  | - | V1 |  | - |
| fe_car_stats | 0x8039E444 | V2 |  | - | V2 |  | - |
| fe_car_tint | 0x8039ED20 | V2 |  | - | V2 |  | - |

## 4. Notes per function (what the new lines do, why a row did not move)

**Moved to V3 / done (26).** Wave 1 unless marked.

- func_800CC8C8 / func_800CCA04: the `value == stored byte` early returns of item types 4 / 5 / 6 (docs/097 sec. 3) on
  two real pakcreate entries; mutation already 6/6, 5/5.
- func_800CDDE8 / func_800CDE88 / func_800CDED8 (VACUOUS): pure byte getters; types 4 / 5 / 6 / other with distinct
  field values, one >= 0x80. The return now varies (docs/080 sec. 2 rule).
- func_80097694: sub >= 0 (never seen) with the match in each of the 4 unrolled slots, an id >= 0x80, no match.
- func_800A150C / func_800A1644 (name <-> index strings): bytes >= 0x80 that match, the 0xFF two-byte form, a code that
  only equals the u16 past the table (`index < 256` survivor), out[len + 1] / out[-len] poisoned.
- unl_memcmp (func_800A1910): equal bytes >= 0x80 before the difference, every unrolled slot, counts 0 / 3 / 4 / 8.
- save_load_data: state 6 / 4 x model count, a model id >= 0x8000.
- render_mode_select: root list non-empty / empty / -2, list heads -1 / chain / -2. Its 2 survivors are equivalent (sec. 5).
- main_menu_render: 2 / 3 models with nodes, a node past the count, model byte 0x81, counts 0 / -1.
- func_800C1B60 (stunt scorer): code 11 with every count pattern (hits 0..10, every switch arm), air time at the 1.0 /
  3.0 limits, done set, codes 0..10 with cnt 0 / lastcode equal.
- func_800C2430 / func_800C26C4: angles exactly at the 0.4712389 limit, the trick arm with the other angles non-zero,
  window edges, the race-state gates, car flag 0x100000.
- menu_transition (VACUOUS): the slot arm (a slot record at free RDRAM 0x80700000), +36 == 0.
- menu_item_value_get (UNTESTED): 2 real ghost2 results entries, after the 0x800CBF2C register map. It has no mutable
  site (a call with constants: 0/0 mutants) and no branch: **NOMUT** (docs/056 sec. 9).
- menu_item_select (heap block resize): the tag-0 block 0x8017A780 of a real dump, next block freed / its next cleared,
  shrink / grow / grow past the neighbour: 95 %.
- menu_load_options: the one open outcome is a never-taken loop exit (sec. 2): 100 %.
- menu_options_screen (car contact): the battle block (state 6, teams different), each conjunct of both arms; the hit test
  is kept false so the battle-overlay call 0x8038D3A4 is not entered on a race dump: 91 %.
- object_manager_update (text width): 0xFF form, space / >= 256 / newline / unmapped glyph, maxlen 0..2, monospace /
  kerning with a glyph-0 pair.
- difficulty_select (pure, recursive): every arm with fields below / at / above the point, both sides of the anchor, and
  negative fields / points for the s16 loads (first run 13/19 = 68 %; after the negative cases 18/19).
- func_800DCCE0: record (a, b) with both non-zero and the two mutant neighbours 0.
- func_800FC9F8: the HUD marker list with all 4 points past each edge, on the 2048 edges, x >= 0x8000.
- func_800DED78 (wave 2 / ui): (player, index) (1, 2) / (3, 4), target record designed, every other record's flag set:
  17/17, 28/28.
- menu_back (wave 2 / ui, UNTESTED): 2 real ghost2 entries with `args=s1`; 2/2 outcomes, 20/20 mutants. **Owner note:**
  its port is the `unvalidated/` draft, which is not in the production registry (merge.py lists only `gen/`), so
  production still stubs 0x800CBE08; `reachmap.py` counts the report row because no hand port is registered at the
  address (its batch-11 rule). Promoting it needs the wave-2 pipeline (`tools/port2/ui/choose.py`, a `test/cases.txt`
  line); not done here.

**Moved, not done (4).** cpak_read V1 -> V2 (97 %; mutation 11/19: the wheel-effect spawn calls 0x8008EA10 leave no
compared byte in these states, so the record-offset survivors live on); hud_render V1 -> V2 (dt / venue variants, one
HWONLY loop exit; mutation 12/16: survivors need a puff with car >= 1 of type 1 and a puff timer reaching 0); func_800CC040
UNTESTED -> V1 (2 real captures, 3 % of 36); func_800CCEFC VACUOUS -> V1 (the bind path, 42 %).

**Not moved (32), why:**
- func_800CCB40 (75 %): the open outcome is the jump-table guard `selector >= 41`; all three callers pass loop indices
  0..40. It is a compiler range guard, not a trap or a loop exit, so no owner rule excludes it; proposed for an owner
  decision (with the guard excluded it is 2/2 and NOMUT-like: pure constant returns).
- check_mpath_save (62 %), func_800CCEFC, func_800CD058, menu_confirm_dialog, slot_state_setup (75 %): the open arms
  run osMotorInit / pak reads or block in osRecvMesg (REF INVALID in mipsi: SI hardware, threads). slot_state_setup's
  alloc arms were reached only by INVALID runs, which the oracle would credit (sec. 5): not added.
- results_screen_update: equivalent survivors (sec. 5).
- func_80109468 (58 -> 66 %): mini-map; the open outcomes are mostly the signed `/ 2` fix-ups and the dot-edge nibble
  tests; needs more designed map states.
- wave 2 / ui V1 rows far from 80 % (track_render_process 16 %, playgame_state_change 16 %, credits_screen 10 %,
  control_settings 21 %, debug_collision 25 %, save_write_data 33 %, mode_select_handler 47 %, attract_or_transition
  43 %, attract_video_handler 50 %, func_800A1BB4 50 %, replay_save_prompt 64 %): large state machines; the new captures
  of credits_screen / replay_save_prompt / func_800CD104 / track_process_main are REF INVALID (blocking queues), the rest
  added no outcome. replay_save_prompt reached 72 % with designed item lists, but half of those lines were INVALID:
  not added.
- explosion_effect (V2, 3/6) and func_800DD0C0 (V2, not in production): not attempted.
- UNTESTED drafts with no valid context: track_process_main, draw_speedometer, func_800CCE5C, func_800CD104,
  attract_mode_handler, attract_demo_handler, save_settings; VACUOUS track_data_decompress (its captures are REF
  INVALID). All are `unvalidated/` drafts outside production.
- ovl1 rows fe_track_venue_models, fe_car_snd_release, fe_car_stats, fe_car_tint (fe10 oracle, docs/076 / docs/087
  sec. 8): not attempted in this lane (the new captures of 0x8038CD14 / 0x8039E444 / 0x8039ED20 are in
  dumps/harvest10/fe15 for a follow-up).

## 5. Findings

- **Port bugs: none.** Every new line agrees with the ROM byte for byte. The three disagreements seen during the lane
  were harness gaps (sec. 2: two missing callee register maps, one capture line without its `args=`).
- **Oracle: branch coverage is credited from INVALID differentials.** `gamecore/ported/rt/oracle.c` points the mipsi
  coverage buffer at the function's table before the REF run (`mipsi_cov = s->st.cov`, line 623) and does not undo
  it when the REF run then faults (INVALID). Outcomes reached only by runs that end INVALID are counted in
  `br_outcomes`. Shown with slot_state_setup: four entry lines whose REF blocks in osRecvMesg (eret) raise its coverage
  from 6/8 to 8/8 while adding 0 differentials. Not changed here (it moves other lanes' numbers); this lane removed every
  INVALID line of its own files (an audit run over both case files: 706 pass, 0 invalid after removing three
  save_load_data lines). Suggested fix: run REF with a private coverage buffer and OR it in only when `rr == 0`.
- **Oracle: `patch=` is silently truncated** at 64 operations (`g_pops[64]`) or 2,048 characters (`parse_ops`). A
  designed line with more edits loses the rest without a warning (found when a 124-operation line for func_800DED78 had
  no effect). Suggested fix: exit with an error, like `ignore=` does.
- **Equivalent survivors** (cannot be killed with memory-only evidence): results_screen_update (2 of its 3 mutants
  change the argument of 0x800BF01C, whose ROM body is `jr ra; nop`: EMPTY); render_mode_select lines 24 / 35 (the s16
  argument of 0x8008E144, which re-truncates it with `sll/sra 16`).

## 6. Counts

`tools/coverage/reachmap.py report` on the regenerated snapshot: **live 1664, done 1059 -> 1085** (V3 848 -> 873,
NOMUT 112 -> 113; VACUOUS 41 -> 36, UNTESTED 67 -> 64, V1 238 -> 229, V2 130 -> 121). Every level change is one of this
lane's rows (30 changes, listed in sec. 3); no other row moved.

How the snapshot was made: `tools/port/report.py --tsv` with `GC_BUILD_DIR=/tmp/b15F-base` after the two gates and the
mutation runs (the `--names` mutation_gate.json files moved aside, so report.py reads the archives). That build dir
holds wave 1 and wave 2 / ui only, so `tools/coverage/data/evidence.tsv` got the **wave1 and wave2/ui rows** from it and
keeps every other part's rows as committed (`dumps/b15F/splice.py`, local; the same thing `reachmap.py evidence` does for a full
run). `tools/coverage/data/dispatch.tsv` is the build's production table (it adds the five batch 14 item 3 hand
adapters the committed copy lacked; no level changes from that).

One regression surfaced and was fixed: three wave-2 / ui archive entries were stale (their sources changed in batch 14
item 2 without a new mutation run): func_80101D84 would have dropped V3 -> V2. Re-run with the batch's original
sampling (`mutgate_w2.py ui --per 8 --names func_80101D84,func_800E7134,menu_controller_remap`): func_80101D84 6/6
(stays V3), func_800E7134 4/6 and menu_controller_remap 5/7 (archives refreshed; their levels did not change).

Gates: `gamecore/ported/test.sh` **PASS** (0 FAIL, 12 KFAIL as before; run before the last edit, which only removed the three INVALID save_load_data lines of sec. 5), `gamecore/wave2/ui/test.sh`
**PASS** (32 validated functions identical, xcheck PASS).

## 7. Re-run

```
# captures (local; needs the harvest10 capture core copied to /tmp/m64-harvest-b15F)
python3 dumps/b15F/emucap.py pakcreate ghost2 ghost options stunt4p attract pakhotplug race1p rumble practice battle2p stunt circuit totals
# feed (wave 1 + wave 2 / ui oracles built by their test.sh in GC_BUILD_DIR)
GC_BUILD_DIR=/tmp/b15F-base python3 tools/harvest/feed.py --shard fe15 --jobs 2
# gates
GC_BUILD_DIR=/tmp/b15F-base JOBS=2 GC_MAX_JOBS=2 sh gamecore/ported/test.sh
GC_BUILD_DIR=/tmp/b15F-base W2_EV_JOBS=2 GC_MAX_JOBS=2 W2CAP=$PWD/dumps/m64-w2-ui/cap sh gamecore/wave2/ui/test.sh
# mutation (move $GCB/ported/mutation_gate.json aside after a --names run: report.py prefers it over the archive)
GC_BUILD_DIR=/tmp/b15F-base python3 tools/port/mutgate.py --per 20 --jobs 2 --names func_800CDDE8,func_800CDE88,func_800CDED8,func_80097694,func_800A150C,func_800A1644,func_800A1910,save_load_data,render_mode_select,main_menu_render,menu_item_value_get,func_800C2430,func_800C26C4,menu_transition,difficulty_select,hud_render,object_manager_update,func_800DCCE0,func_800FC9F8
GC_BUILD_DIR=/tmp/b15F-base python3 tools/port/mutgate_w2.py ui --per 20 --jobs 1 --names func_800DED78,slot_state_setup,cpak_read,menu_back
# coverage snapshot (wave1 + wave2/ui rows of evidence.tsv refreshed from this build dir, the other parts kept)
GC_BUILD_DIR=/tmp/b15F-base python3 tools/port/report.py --tsv /tmp/b15F-evidence.tsv
python3 dumps/b15F/splice.py OLD_evidence.tsv /tmp/b15F-evidence.tsv tools/coverage/data/evidence.tsv wave1,wave2/ui
cp $GC_BUILD_DIR/ported/dispatch.tsv tools/coverage/data/dispatch.tsv
python3 tools/coverage/reachmap.py report
```
