# 116 — final pass, lane F: frontend functions to V3

Final pass, lane F. Scope: every live, not-done function whose `tools/plan/inventory/functions.csv` subsystem is
`frontend` (class in `tools/coverage/data/levels.tsv`, live = not in `dead.tsv`) at the start of the lane: **58
functions** — V1 29, V2 11, UNPORTED 13, UNTESTED 5. Rules: docs/080 (V1 / V2 / V3), docs/056 sec. 9 with every owner
decision appended to it (HWONLY rows only for approved classes, with the proof in `tools/port/data/hwonly.tsv`; reviewed
equivalent survivors in `tools/port/data/mutation/equivalent_manual.tsv`; new exclusion ideas only proposed, in
`tools/port/data/hwonly_proposed.tsv`).

Result: **44 of the 58 rows reach V3** (all 16 front-end overlay rows, incl. the 12 UNPORTED ones now ported and
registered in production; 28 main-image rows), **2 move V1 -> V2** (func_800DA2C0, func_80105480), **11 stay V1**,
**1 is validated but not shipped** (func_800CCE5C: V3 evidence, production registry not reachable from its case
form, listed in `unshipped.tsv`) (sec. 6). Three port bugs found and fixed (sec. 3). Four wave-2 / ui drafts
promoted into production (menu_back, func_800DD0C0, attract_mode_handler, attract_demo_handler). Live done
(`reachmap.py report`) **1500 -> 1579 of 1664** against main's committed snapshot (this lane's 44 rows; the other 35
are other lanes' rows already merged into main whose levels main's snapshot had not regenerated); no function
dropped out of done (checked row by row against main's `levels.tsv`).

## 1. Method

- **Designed lines** on real dumps / entry captures, every edit (`poke=` / `patch=` / `pre=` / `regs=` / `pregs=`)
  applied identically to the ROM run in mipsi and to the port, kept only where the ROM ran cleanly (no INVALID line is
  kept) and the port agrees. Where a callee cannot run in the oracle (a Controller Pak / cartridge stream, a blocking
  message queue), the callee's ROM code is patched on both sides to a *logging stub*: it stores its arguments at a
  free RDRAM address (0x80700A00..) and returns a chosen value, so the arguments the function passes are compared too.
  Structures the function walks (menu handles, slot records, ghost lists, name caches, stats blocks) are built in free
  RDRAM at 0x80700000.
- **brgen** (lane G2's branch-directed generator, `dumps/fF/brgen*.py`, local): real contexts with one or two
  perturbed words, kept only on a clean ROM run, port agreement and a new ROM outcome; **killgen** for survivors.
- **pick** (`/tmp/fF/pick.py`, local): run a candidate file with `-S` and keep a greedy cover of the new outcomes
  (PASS lines only).
- Mutation: `tools/port/mutgate.py --per 8` (wave 1) and `tools/port/mutgate_w2.py BATCH --per 8` (wave 2), archived by
  `tools/port/mutarchive.py`; the fe10 / boot ports `mutate_fe10.py --per 60 --seed 7` / `mutate_boot.py`.
- Case files: `gamecore/ported/test/cases_gate_fF_designed.txt`, `cases_gate_fF.txt` (killgen),
  `gamecore/wave2/{ui,loop,world}/test/cases_gate_harvest_fF.txt`; the fe10 / boot generators
  `gamecore/frontend/test/gen_cases_fe10_fF.py`, `gamecore/boot/test/gen_cases_boot.py`.

## 2. Front-end overlay ports (fe10 / boot oracles)

The 16 ovl1 rows (all 16 reach V3; the 12 UNPORTED ones are ported and registered) (front-end overlay, image A). Ported from the disassembly where UNPORTED, validated on the fe10
oracle (`gamecore/frontend/test_fe10.sh`; the players-screen functions on the boot oracle `gamecore/boot/test.sh`),
and registered in production through lists that `gamecore/ported/hand/playthru_adapters.c` already registers
(`fe10_ptpak_validated`, `fe10_ptcir_validated`, `fe10_ptpg_validated`, `fe10_ptcird_entries`) or the boot front-end
list `boot_frontend_entries`. Differentials = identical / total (invalid cases not counted); branch outcomes after
the HWONLY rows; mutation = killed / (mutants - equivalent), `mutate_fe10.py --per 60 --seed 7` (`mutate_boot.py`
runs every mutant).

| function | addr | oracle target | differentials (invalid) | branch outcomes | mutation (per 60, seed 7) | level |
|---|---|---|---|---|---|---|
| `fe_track_venue_models` | 0x8038CD14 | tracksetup_models | 46/46 | 74/74 = 100% (22 HWONLY) | 50/59 = 84.7% (1 equivalent) | V3 |
| `fe_car_snd_release` | 0x80390D2C | carsndrel | 20/20 | 8/8 | 22/22 = 100% | V3 |
| `fe_car_stats` | 0x8039E444 | carstats | 45/45 | 54/58 = 93.1% | 44/48 = 91.7% (8 reviewed + 1 identical-object equivalent) | V3 |
| `fe_car_tint` | 0x8039ED20 | cartint | 24/24 | 6/6 | 21/26 = 80.8% | V3 |
| `fe_pak_box_cb` | 0x8039A24C | pakboxcb | 54/54, return varies | 6/6 | 10/10 = 100% | V3 |
| `fe_pak_draw_delete` | 0x803A6F2C | pakdel | 34/34 | 14/14 | 57/60 = 95.0% | V3 |
| `fe_cir_code_input` | 0x8039B214 | cir_code | 256/256 | 48/48 | 53/60 = 88.3% | V3 |
| `fe_cir_standings` | 0x803A5658 | cird_stand | 18/18 | 14/14 | 58/60 = 96.7% | V3 |
| `fe_records_p7` | 0x803AC7F4 | pgp7 | 26/26 | 16/16 (2 HWONLY) | 55/59 = 93.2% | V3 |
| `fe_records_p8` | 0x803AC54C | pgp8 | 24/24 | 11/11 (1 HWONLY) | 53/59 = 89.8% | V3 |
| `fe_records_p9` | 0x803ABEC8 | pgp9 | 10/10 | 23/23 (3 HWONLY) | 50/58 = 86.2% | V3 |
| `fe_records_p10` | 0x803AB848 | pgp10 | 24/24 | 91/96 = 94.8% | 49/60 = 81.7% | V3 |
| `fe_records_p11` | 0x803AB5FC | pgp11 | 32/32 | 19/20 = 95.0% (6 HWONLY) | 46/52 = 88.5% | V3 |
| `fe_records_p12` | 0x803AAF0C | pgp12 | 20/20 | 30/30 | 54/60 = 90.0% | V3 |
| `fe_players_name` | 0x803968C0 | fe_pl_name (boot oracle) | 317/317 | 95/96 = 99.0% | 196/208 = 94.2% (every mutant, mutate_boot; 1 equivalent) | V3 |
| `fe_players_car` | 0x80395E8C | fe_pl_car (boot oracle) | 563/563 | 189/192 = 98.4% | 196/219 = 89.5% (every mutant, mutate_boot; 3 equivalent) | V3 |

Harness changes made on the way (no port bug in this group): `mutate_fe10.py` keyed its object cache on
`oracle_fe10.c` only, not on the target tables it includes, so a newly added target ran a stale oracle (every mutant
"survived"; now keyed on the `.inc` files too); `oracle_fe10.c` silently truncated case lines over 8 KB and over-long
fields (now exits with an error); a counted-return stub suffix `ADDR:V0~N=V1` (the first N calls return V0, later
ones V1: fe_car_snd_release's resident-wait loop); a call to a straight-line leaf with no stores no longer stops the
caller counting as pure (fe_pak_box_cb was VACUOUS). The fixture files (gitignored `gamecore/**/fixtures/*.bin.gz`)
must be present in a worktree for `test_fe10.sh` to run (symlinked from the main checkout here).

## 3. Port bugs found and fixed

Three port bugs, all on paths no captured state reaches (found by designed lines whose ROM run was clean while the
port disagreed), each fixed with a hand override and confirmed PASS afterwards:

1. **func_800CBF2C 0x800CBF2C** (wave 1, menu item activate; `gamecore/ported/overrides/func_800CBF2C.c`). The final
   copy of the select path stores `*(o->h36)` at `(*(o->h40)) + 76` (0x800CC018 `lw t9, 36(s2)`, 0x800CC020
   `lw t6, 0(t9)`, 0x800CC028 `sw t6, 76(t8)`); the decomp source (menu_cc040 group) dereferenced the source once more,
   `**(o->h36)`. The designed lines with select set and a slot record FAILed by 4 bytes at `*(h40) + 76`. The same
   source text is in the static copy inside the unvalidated wave-2 draft `gamecore/wave2/ui/unvalidated/func_800CC040.c`
   (not production, not in this scope; it needs the same fix when that draft is worked on). Registered as an
   override (`gen/registry.c`, `gen/sources.mk`, `gen/manifest.json` edited exactly as `tools/port/regen.sh` writes
   them; a full regen was not committed because it also moved 50 unrelated generated files between subsystem
   directories, which would have dropped their mutation archive entries).
2. **credits_screen 0x800D6698** (wave 2 / ui; `gamecore/wave2/ui/overrides/credits_screen.c`, copied to
   `gen/`). The near-miss source called the message-slot allocator func_80091B00 a second time at the top of the
   `if (0x8011062C)` arm; the ROM calls it once (0x800D66B8) and the arm starts with the record loop (0x800D6700).
   Designed lines with the pending flag set (os=1) FAILed by 1-3 bytes at 0x80142DF0..F3 (a second slot marked used).
3. **func_800F0F44 0x800F0F44** (wave 2 / loop; `gamecore/wave2/loop/overrides/func_800F0F44.c`). The ghost-list
   match loop: the ROM uses R = `**0x8014A160` (0x800F0F48 / 0x800F0F64) and reads each entry's record through
   `*(q)` (0x800F1064 `lw v1, 0(v0)`: id at +16, name at +18); the port read `*0x8014A160` and `q + 16` / `q + 18`.
   The list head 0x80152028 is 0 in every dump, so only a designed 7-node list in free RDRAM reaches the loop.

Harness findings: the wave-1 capture map file (`gamecore/ported/test/capture_maps.txt`, generated) has no entry for
0x800CBF2C, so a `capture func_800CBF2C` line without an explicit `args=s1,s0,s3` FAILs (the C side read a0..a2);
the lines carry the map explicitly. The wave-2 world part has no libultra stub list (`os_stubs.txt`), so `os=1` /
`entryos` lines cannot be used there.

## 4. Exclusions

**HWONLY rows added** (`tools/port/data/hwonly.tsv`, method `written`, each with its proof in the row):

| function | outcome(s) | class |
|---|---|---|
| func_800F769C | 0x800F79E0 taken | constant trip count 1 (the StatsD loop, end = start + 24) |
| func_80105480 | 0x801055F0 / 0x80105610 fallthrough | value-range fix-ups (class (a)): fp in [0, 22] from the pure string-length helper and the clamp, so s6 = fp + 1 and 6 * (s6 >> 1) are never negative |
| func_80105480 | 0x801056B4 / 0x801056C4 fallthrough, 0x801056CC both | divide checks of a divisor range-limited on every path (the division runs only when fp > 0: s6 in [1, 11]) |
| func_800D9058 | 0x800D9108 / 0x800D9124 / 0x800D9140 fallthrough, 0x800D9118 / 0x800D9134 / 0x800D914C taken | constant-trip loop unrolled 4x (a0 = 0, 4, 8 only): tests of a0 against 5 / 6 / 7 and of the flag they set |
| func_8010A8D0 | 0x8010AA48 fallthrough | value-range fix-up of a `lbu` value (class (a)) |
| func_8010A8D0 | 0x8010AAA0 taken | jump-table range guard on the counter of a constant-trip 14-row loop |
| func_8010AEAC | 0x8010B0AC taken | the same guard / loop shape |
| fe10 / boot rows | 34 rows of the fork group (sec. 2) | trap checks of guarded divisors, constant-trip loop bound tests, jump-table guards, constant divisors |

**Reviewed equivalent survivors** (`tools/port/data/mutation/equivalent_manual.tsv`, reason per row):
results_screen_update (2: the argument of the EMPTY callee 0x800BF01C), func_800B4FB0 (`>` -> `>=` at n == 0: only a
dead local changes), func_800F42C8 (2: u8 -> s8 of a value whose low 1 / 3 bits the bit writer 0x800DC1AC stores),
func_800F0674 (2: a byte >= 0x80 is outside [A-Z0-9] under either reading; op[0] is always alphanumeric where it is
compared), fe_car_stats (8, sec. 2).

**Proposed, not applied** (`tools/port/data/hwonly_proposed.tsv`, method `proposed-dataflow`): 6 outcomes of
func_800F0674 ruled out by the function's own preceding code (a scan loop's exit condition makes the next compare
equal; a countdown set to 0 just before its first test; a pointer that has advanced past its saved copy). This is not
one of the approved classes (constant callers, callee guarantees, constant-trip loops, ...), so it is an owner
question; func_800F0674 is at 88.5 % of its outcomes without it.

## 5. Per function, before -> after

Before = `levels.tsv` / `evidence.tsv` at the lane start (main 1b801e5); after = this lane's regenerated snapshot
(`/tmp/fF-final2`). Branch % is of 2 x branches, HWONLY outcomes excluded (count shown); kill = killed / counted
mutants of the archive (`--per 8`) after reviewed equivalents. The ovl1 rows are measured on the fe10 / boot oracles
(sec. 2), not in `evidence.tsv`.

| function | addr | part | before | branches / kill before | after | branches / kill after |
|---|---|---|---|---|---|---|
| slot_state_setup | 0x800B4200 | wave2/ui | V1 | 75% of 4 / 6/9 | V3 | 100% of 4 / 7/8 |
| func_800B4DA4 | 0x800B4DA4 | wave1 | V2 | 100% of 3 / 6/8 | V3 | 100% of 3 / 8/8 |
| func_800B4FB0 | 0x800B4FB0 | wave2/loop | V2 | 80% of 15 / 6/8 | V3 | 80% of 15 / 6/7 |
| results_screen_update | 0x800BF024 | wave1 | V2 | 100% of 1 / 1/3 | V3 | 100% of 1 / 1/1 |
| playgame_state_change | 0x800CA3B4 | wave2/ui | V1 | 16% of 58 / 3/6 | V1 | 31% of 58 / 3/6 |
| menu_back | 0x800CBE08 | wave2/ui | UNPORTED | 100% of 1 / 20/20 | V3 | 100% of 1 / 8/8 |
| func_800CBF2C | 0x800CBF2C | wave1 | UNTESTED | - / - | V3 | 100% of 8 / 7/8 |
| func_800CCB40 | 0x800CCB40 | wave1 | V2 | 100% of 2 (1 HW) / - | V3 | 100% of 2 (1 HW) / 1/1 |
| func_800CCE5C | 0x800CCE5C | wave2/ui | UNTESTED | - / - | UNPORTED | 100% of 2 / 8/8 |
| func_800CCEFC | 0x800CCEFC | wave1 | V1 | 42% of 6 / - | V3 | 100% of 6 / 6/7 |
| func_800CD058 | 0x800CD058 | wave1 | V1 | 25% of 2 / 3/3 | V3 | 100% of 2 / 5/5 |
| menu_confirm_dialog | 0x800CD544 | wave1 | UNTESTED | - / - | V3 | 100% of 2 / 8/8 |
| credits_screen | 0x800D6698 | wave2/ui | V1 | 10% of 5 / 3/3 | V3 | 100% of 5 / 8/8 |
| func_800D6914 | 0x800D6914 | wave2/loop | V2 | 80% of 20 / 6/8 | V3 | 85% of 20 / 7/8 |
| func_800D7634 | 0x800D7634 | wave2/loop | V1 | 16% of 41 / 3/6 | V1 | 16% of 41 / 3/6 |
| func_800D9058 | 0x800D9058 | wave2/ui | V1 | 67% of 12 / 5/8 | V3 | 100% of 12 (6 HW) / 7/8 |
| func_800DA2C0 | 0x800DA2C0 | wave2/world | V1 | 71% of 38 (6 HW) / 5/8 | V2 | 90% of 38 (6 HW) / 6/8 |
| func_800DB1E0 | 0x800DB1E0 | wave2/loop | V1 | 38% of 26 / 3/8 | V1 | 58% of 26 / 3/8 |
| attract_mode_handler | 0x800DC88C | wave2/ui | UNTESTED | % of 2 / - | V3 | 100% of 2 / 7/7 |
| attract_demo_handler | 0x800DC99C | wave2/ui | UNTESTED | % of 15 / - | V3 | 100% of 15 / 7/8 |
| attract_video_handler | 0x800DCDF4 | wave2/ui | V1 | 50% of 9 / 4/8 | V3 | 100% of 9 / 7/8 |
| func_800DD0C0 | 0x800DD0C0 | wave2/ui | V2 | 92% of 13 / 6/8 | V3 | 100% of 13 / 8/8 |
| control_settings | 0x800DD4AC | wave2/ui | V1 | 21% of 24 / 6/6 | V1 | 33% of 24 / 6/6 |
| mode_select_handler | 0x800DEF68 | wave2/ui | V1 | 47% of 48 / 2/7 | V1 | 66% of 48 / 2/7 |
| attract_or_transition | 0x800EDDC0 | wave2/ui | V1 | 43% of 22 / 3/4 | V1 | 70% of 22 / 3/4 |
| func_800F0674 | 0x800F0674 | wave1 | V1 | 67% of 26 / 3/5 | V3 | 88% of 26 / 3/3 |
| func_800F0F44 | 0x800F0F44 | wave2/loop | V1 | 37% of 15 / 5/8 | V3 | 100% of 15 / 8/8 |
| func_800F1210 | 0x800F1210 | wave2/loop | V1 | 72% of 32 / 7/8 | V3 | 84% of 32 / 7/8 |
| func_800F1930 | 0x800F1930 | wave2/loop | V1 | 64% of 46 / 8/8 | V1 | 65% of 46 / 8/8 |
| func_800F1D04 | 0x800F1D04 | wave1 | V1 | 24% of 19 / 4/7 | V3 | 100% of 19 / 7/7 |
| func_800F207C | 0x800F207C | wave2/loop | V1 | 35% of 46 / 3/8 | V1 | 41% of 46 / 3/8 |
| func_800F42C8 | 0x800F42C8 | wave1 | V2 | 100% of 1 / 6/8 | V3 | 100% of 1 / 6/6 |
| func_800F43B8 | 0x800F43B8 | wave1 | V2 | 91% of 11 / 4/7 | V3 | 95% of 11 / 7/7 |
| func_800F45F8 | 0x800F45F8 | wave2/loop | V1 | 17% of 33 / 6/8 | V1 | 18% of 33 / 6/8 |
| func_800F769C | 0x800F769C | wave1 | V1 | 65% of 13 / 0/6 | V3 | 100% of 13 (1 HW) / 6/6 |
| debug_collision | 0x800FD024 | wave2/ui | V1 | 14% of 14 / - | V1 | 29% of 14 / - |
| func_80100564 | 0x80100564 | wave2/loop | V2 | 86% of 21 / 6/8 | V3 | 88% of 21 / 8/8 |
| func_80100B8C | 0x80100B8C | wave2/world | V1 | 50% of 1 / 4/4 | V1 | 50% of 1 / 4/4 |
| func_80105480 | 0x80105480 | wave2/world | V1 | 74% of 19 / 6/8 | V2 | 88% of 19 (6 HW) / 6/8 |
| func_8010A8D0 | 0x8010A8D0 | wave2/ui | V1 | 75% of 6 / 5/7 | V3 | 90% of 6 (2 HW) / 6/7 |
| func_8010AEAC | 0x8010AEAC | wave2/ui | V1 | 69% of 8 / 7/8 | V3 | 100% of 8 (1 HW) / 7/8 |
| func_8010B7FC | 0x8010B7FC | wave2/world | V1 | 75% of 4 / 6/8 | V3 | 88% of 4 / 8/8 |
| fe_track_venue_models | 0x8038CD14 | fe10 | V1 | - / - | V3 | sec. 2 / sec. 2 |
| fe_car_snd_release | 0x80390D2C | fe10 | V1 | - / - | V3 | sec. 2 / sec. 2 |
| fe_players_car | 0x80395E8C | boot | UNPORTED | - / - | V3 | sec. 2 / sec. 2 |
| fe_players_name | 0x803968C0 | boot | UNPORTED | - / - | V3 | sec. 2 / sec. 2 |
| fe_pak_box_cb | 0x8039A24C | fe10 | UNPORTED | - / - | V3 | sec. 2 / sec. 2 |
| fe_cir_code_input | 0x8039B214 | fe10 | UNPORTED | - / - | V3 | sec. 2 / sec. 2 |
| fe_car_stats | 0x8039E444 | fe10 | V2 | - / - | V3 | sec. 2 / sec. 2 |
| fe_car_tint | 0x8039ED20 | fe10 | V2 | - / - | V3 | sec. 2 / sec. 2 |
| fe_cir_standings | 0x803A5658 | fe10 | UNPORTED | - / - | V3 | sec. 2 / sec. 2 |
| fe_pak_draw_delete | 0x803A6F2C | fe10 | UNPORTED | - / - | V3 | sec. 2 / sec. 2 |
| fe_records_p12 | 0x803AAF0C | fe10 | UNPORTED | - / - | V3 | sec. 2 / sec. 2 |
| fe_records_p11 | 0x803AB5FC | fe10 | UNPORTED | - / - | V3 | sec. 2 / sec. 2 |
| fe_records_p10 | 0x803AB848 | fe10 | UNPORTED | - / - | V3 | sec. 2 / sec. 2 |
| fe_records_p9 | 0x803ABEC8 | fe10 | UNPORTED | - / - | V3 | sec. 2 / sec. 2 |
| fe_records_p8 | 0x803AC54C | fe10 | UNPORTED | - / - | V3 | sec. 2 / sec. 2 |
| fe_records_p7 | 0x803AC7F4 | fe10 | UNPORTED | - / - | V3 | sec. 2 / sec. 2 |

Notes on single rows:
- menu_back: V3 before only through the wave-2 report while production still stubbed 0x800CBE08 (`unshipped.tsv`).
  Now in `gamecore/wave2/ui/gen/` + `gen/registry.c` (its two fe15 entry lines appended to `test/cases.txt` so the
  production check of `test.sh` sees it PASS) and its `unshipped.tsv` row removed. func_800DD0C0 promoted the same
  way. Both moves are hand edits of what `tools/port2/ui/choose.py` would write (the full pipeline was not re-run).
- attract_mode_handler / attract_demo_handler: promoted the same way (their designed direct lines appended to
  `test/cases.txt`); mutation re-measured after the move (the archive keys on the source path).
- func_800CCE5C: V3 in the shared evidence oracle (2/2 branches, 8/8 mutants) but its designed lines patch the pak
  writer 0x800A2504 (a logging stub), and the batch's first-stage oracle (`support/oracle_w2.c` over `test/cases.txt`,
  which `test.sh` requires every `gen/` function to PASS) does not apply those edits on `direct` lines (REF faults at
  0x800CCE70), so the promotion was reverted and the row is in `tools/coverage/data/unshipped.tsv` (class UNPORTED).
  To finish it: teach `oracle_w2.c` the shared oracle's `patch=` handling for direct lines (or retire that first
  stage in favour of the evidence oracle), then promote it like menu_back.
- func_800CCB40: its one remaining mutant is killed (1/1); the jump-table guard row was approved in batch 15.

## 6. What stays not done, and why

**V2, kill below 80 % (2):**
- func_800DA2C0 (90 % of 38 outcomes, 6/8): survivors are a float constant scaled by 1.0001 in an angle compare
  (line 133) and a `+` -> `-` on a record offset (line 83) that only a second populated record would show.
- func_80105480 (88 %, 6/8): `<` -> `<=` at line 68 and s16 -> u16 at line 71 need a row count / position at the exact
  boundary in a menu state no capture holds; brgen found none.

**V1 (11):**
- playgame_state_change (31 % of 58), mode_select_handler (66 % of 48), attract_or_transition (70 % of 22),
  control_settings (33 % of 24), debug_collision (29 % of 14): large front-end state machines (2-3 KB each). The
  open outcomes are mode / screen states no capture or single designed edit reaches (each needs a coherent menu,
  object and pad state); brgen (800 candidates each) and designed lines moved them as far as shown.
- func_800D7634 (16 % of 41), func_800DB1E0 (58 % of 26), func_800F1930 (65 % of 46), func_800F207C (41 % of 46),
  func_800F45F8 (18 % of 33): wave-2 loop screen handlers (results / pause / save prompts). Most of their contexts are
  REF INVALID (blocking message queues in the game loop; the loop part has `os=1` stubs but the open arms also need
  pak / ghost data the oracle cannot produce); brgen added the outcomes shown.
- func_80100B8C (50 % of 1): the one open outcome (0x80100BD4 fallthrough, byte 0x801613E8 == 1) runs draws that
  fault in mipsi on every dump tried (0x8000532C / 0x80096C80: a screen state the captures do not hold); the world
  part has no libultra stub list, so the blocking queue cannot be stubbed either.

**Not done, outside the bar:** none of the 58 is EMPTY / NOMUT / NOOUT; no row was moved by an unapproved exclusion
(the func_800F0674 data-flow rows are only proposed, sec. 4).

## 7. Gates and counts

All with `GC_BUILD_DIR=/tmp/fF-final2` after `git merge main` (eb452e0): `gamecore/run_all.sh --only
ported,wave2/ui,wave2/loop,wave2/world,frontend,boot` **6/6 PASS** (ported 0 FAIL; ui 36 validated functions after the promotions;
fe10 PASS; boot 600-field smoke 0 stubs). `tools/playable/playthru_gate.sh --resources /tmp/verify13/pt/resources`
(`GC_BUILD_DIR=/tmp/fF-pt`) **6/6 PASS** (battle2p, circuit, ghost, race_end, stunt, totals; 0 stubs);
`tools/playable/run --resources /tmp/verify13/pt/resources --modes` **PASS**.

Mutation: wave 1 `mutgate.py --per 8` on /tmp/fF-w1 (9 functions, 53/57) and /tmp/fF-final (func_800B4DA4 8/8);
wave 2 `mutgate_w2.py --per 8` on /tmp/fF-final / fF-final2 (ui 11 + slot_state_setup, loop 4, world 3), archived by
the tools into `tools/port/data/mutation/*.json`; the build-dir `mutation_gate.json` files were moved aside before
the snapshot so `report.py` reads the archives.

Snapshot: `python3 tools/coverage/reachmap.py evidence --build-dir /tmp/fF-final2 --parts
wave1,wave2/ui,wave2/loop,wave2/world`, then `python3 tools/coverage/reachmap.py report`: live 1664, done 1579
(V3 1308 [86 HWONLY excluded], EMPTY 7, NOMUT 133, NOOUT 7, REPLACED 124); VACUOUS 5. `tools/coverage/lane_evidence.py`
now reads this doc's sec. 2 table (the fe10 / boot ports).
