# 116 — final pass, lane F: frontend functions to V3

Final pass, lane F. Scope: every live, not-done function whose `tools/plan/inventory/functions.csv` subsystem is
`frontend` (class in `tools/coverage/data/levels.tsv`, live = not in `dead.tsv`) at the start of the lane: **58
functions** — V1 29, V2 11, UNPORTED 13, UNTESTED 5. Rules: docs/080 (V1 / V2 / V3), docs/056 sec. 9 with every owner
decision appended to it (HWONLY rows only for approved classes, with the proof in `tools/port/data/hwonly.tsv`; reviewed
equivalent survivors in `tools/port/data/mutation/equivalent_manual.tsv`; new exclusion ideas only proposed, in
`tools/port/data/hwonly_proposed.tsv`).

@@RESULT@@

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

The 16 ovl1 rows (front-end overlay, image A). Ported from the disassembly where UNPORTED, validated on the fe10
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
@@E8C@@

Harness changes made on the way (no port bug in this group): `mutate_fe10.py` keyed its object cache on
`oracle_fe10.c` only, not on the target tables it includes, so a newly added target ran a stale oracle (every mutant
"survived"; now keyed on the `.inc` files too); `oracle_fe10.c` silently truncated case lines over 8 KB and over-long
fields (now exits with an error); a counted-return stub suffix `ADDR:V0~N=V1` (the first N calls return V0, later
ones V1: fe_car_snd_release's resident-wait loop); a call to a straight-line leaf with no stores no longer stops the
caller counting as pure (fe_pak_box_cb was VACUOUS). The fixture files (gitignored `gamecore/**/fixtures/*.bin.gz`)
must be present in a worktree for `test_fe10.sh` to run (symlinked from the main checkout here).

## 3. Port bugs found and fixed

@@BUGS@@

## 4. Exclusions

@@EXCL@@

## 5. Per function, before -> after

@@TABLE@@

## 6. What stays not done, and why

@@NOTDONE@@

## 7. Gates and counts

@@GATES@@
