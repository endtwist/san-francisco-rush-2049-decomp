# 117 — final pass, lane H: HUD and game modes

Scope: every live, not-done function (`tools/coverage/data/levels.tsv` class V1 / V2 / UNTESTED / VACUOUS /
UNPORTED, not in `dead.tsv`) whose `tools/plan/inventory/functions.csv` subsystem is `hud` or `modes`: **28** at the
start (main 1b801e5) — hud 15 (V1 12, V2 2, UNTESTED 1), modes 13 (V1 6, V2 1, UNPORTED 2, UNTESTED 3, VACUOUS 1).
Rules: docs/080 (V1 / V2 / V3), docs/056 sec. 9 and every owner decision appended to it (only approved exclusion
classes used; no thread-only outcome tagged). Method as docs/112 / docs/114: real dumps and entry captures with small
recorded edits (`patch=` / `poke=` / `regs=` / `stub=` / code routines poked into free RDRAM) applied identically to
the ROM run (mipsi) and the port; every kept line runs cleanly in the ROM and the port agrees.

## 1. Result

| | at the lane start (main 1b801e5) | after |
|---|---|---|
| scope (28) done | 0 | **22 V3** (6 of them new hand ports registered in production, sec. 2) |
| scope not done | 28 (V1 18, V2 3, UNTESTED 4, UNPORTED 2, VACUOUS 1) | **6**: V1 4, UNTESTED 2 (sec. 6) |
| live inventory done (`reachmap.py report`) | 1500 of 1664 (main after merging lanes O / P) | **1557** of 1664 |

The +57 is this lane's 22 plus 35 functions of other lanes whose committed lines and archive records the
regenerated wave1 / ui / loop / world evidence picks up (they were done on the lane branches but main's evidence had
not been rebuilt from all of them). The worktree first lacked 20 gitignored `.regs` fixtures of
`gamecore/wave2/world/test/fixtures/` (3 world functions dropped to V1 in a first regeneration); with them linked, no
function lost its class against main (`levels.tsv` compared before / after the regeneration).

Moves: UNPORTED -> V3 2 (func_800A1C6C, func_800A1DD4), VACUOUS -> V3 1 (track_data_decompress), UNTESTED -> V3 2
(func_800CD104, save_settings), V1 -> V3 14, V2 -> V3 3 (cpak_read, hud_render, explosion_effect).

## 2. Hand ports registered in production (fe10 oracle, `gamecore/frontend/fe10_ptpak.c`)

The pak-file layer and the ghost-save screens had no production port: 0x800A1C6C / 0x800A1DD4 were stale claims of
`gamecore/modes/pak.c` (no registry), 0x800A1F18 / 0x800CC040 / 0x800CD104 / 0x800DE20C were `wave2/ui/unvalidated/`
drafts (truncated or wrong-interface, never run; production hit a stub there). Each is now a 1:1 hand port from the
disassembly (`tools/playable/mdis.py`), every ROM store / call in ROM order, registered through
`fe10_ptpak_validated` (`hand_playthru_register()`), with an fe10 oracle target (`test/fe10_t_ptpak.inc`) and designed
cases (`test/gen_cases_fe10_ptrec.py`, block "final pass lane H"). Mutation: `mutate_fe10.py --funcs/--targets`, every
mutant.

| function | addr | oracle target | differentials | branch outcomes | mutation | level |
|---|---|---|---|---|---|---|
| `func_800A1C6C` | 0x800A1C6C | pakdnext | 36/36 | 18/18 | 54/63 = 85.7% (with 0x800A1DD4) | V3 |
| `func_800A1DD4` | 0x800A1DD4 | pakdmark | 66/66 | 10/10 | 54/63 = 85.7% (with 0x800A1C6C) | V3 |
| `track_data_decompress` | 0x800A1F18 | paktdd | 92/92 | 26/26 | 155/155 = 100% | V3 |
| `func_800CC040` | 0x800CC040 | ghostsave | 28/28 | 31/36 = 86.1% | 177/177 = 100% (1 equivalent) | V3 |
| `func_800CD104` | 0x800CD104 | ghostnew | 23/23 | 61/62 = 98.4% | 184/196 = 93.9% (2 equivalent) | V3 |
| `save_settings` | 0x800DE20C | saveset | 52/52 | 21/22 = 95.5% | 89/92 = 96.7% | V3 |

What they are (from the code): 0x800A1C6C finds the first run of dirty 32-byte blocks in a note's write-back bitmap
(implicit interface a0 / a1 / t1 / t2; it also clobbers s0); 0x800A1DD4 sets / clears a block range (t3 = set);
0x800A1F18 ("track_data_decompress" is a historical name) is the note flush: write every dirty run with
osPfsReadWriteFile, error -> the pak error box through the callback *0x80144008 with a retry flag, handle in a2 and the
mode in the caller's sp+4; 0x800DE20C is that error box (the modal loop around control_settings); 0x800CD104 creates a
new ghost note ("RUSH2049" + the typed name, retry numbers over the tail on a clash); 0x800CC040 saves a ghost record
to it (replacing an older ghost of the same track / car / name).

Designed states: real pak-flush / ghost captures (dumps/b15L/caps, dumps/harvest10/fe15, dumps/m64-w2-ui/cap) with the
blocking SI callees replaced on both sides by small routines poked into free RDRAM (osPfsReadWriteFile returning an
error then success and recording its arguments; the error callback setting the retry byte; control_settings setting
`done` after N polls; track_process_main copying the note name it receives and returning an open handle), or stubbed
with their arguments logged (`stub=ADDR:V/N`).

## 3. Port bugs and harness fixes

- **No ROM-vs-port disagreement in any production port.** The six drafts above were not bugs in shipped code (they never
  shipped); they are replaced.
- **MaxPathZeroControls 0x800A2378 called 0x800A1F18 with leftover registers as arguments** (`"iii"`, 0x304 / sp+0x4C /
  handle). Correct for the ROM fallback, wrong for a C callee: with a hand port registered at 0x800A1F18 the dispatch
  would pass 0x304 as the handle. Now `("ii", handle, mode)` with the IPA map `800A1F18 a2,sp+4` placing them for the ROM
  (`tools/port/data/argmaps.txt`, `gamecore/ported/test/ipa_maps.txt`, also `800A1C6C a0,a1,t1,t2` and
  `800A1DD4 a0,a1,a2,t3`); the same interface track_collision_setup already uses (docs/114 sec. 2).
- **oracle_fe10 stub flags** `z` (neither a0 nor a1 is an argument) and `w` (log the caller's outgoing word sp+4): the
  maxpath lines logged 0x800A1F18's leftover a0 / a1, which now differ by harness, not by port.
- Harness note: `mutate_fe10.py` caches `oracle_fe10.o` (objcache) by path; after adding a target the cache must be
  cleared or every mutant "survives" (0 killed). Lane tools `try.sh` / `one.sh` (gitignored) passed the wrong IPA map
  file for wave2/ui; fixed locally.
- ROM behaviour noted (not a port bug): 0x800CD104 loops forever when the typed name is empty and a note "RUSH2049"
  already exists (the retry digits never reach the C string: the prefix's 9th byte stays 0). The ROM does the same.

## 4. Exclusions and reviewed equivalents

No HWONLY row added (`dumps/fH/hwmerge.py` re-scan of the 21 scope functions: no new provable row). Reviewed
equivalent survivors (`tools/port/data/mutation/equivalent_manual.tsv`):

| function | mutant | why it changes nothing |
|---|---|---|
| func_8010B5D0 | `+`->`-` line 25 | store of slot_state_setup's result to frame word fp+0x44 that nothing reads; the mutant writes the scratch stack below the frame |
| func_8010B5D0 | `+`->`-` line 30 | spill of x to fp+0x90, never reloaded (x stays in a C variable) |
| explosion_effect | s16 -> u16 line 47 | `np` is read inside `for (i = 0; i < s16 players; ...)`: there the count is > i >= 0, same value as s16 and u16 |
| func_80106D94 | 52800 -> 52805.28 line 68 | feeds only the first conjunct of `d/52800 %10 == 9 && d/5280 %10 == 9 && ...`; the second conjunct puts d/52800 in [m+0.9, m+1), where d/52805.28 has the same floor |

## 5. Per function (before -> after)

Before = main's `evidence.tsv` / `levels.tsv` at the lane start; after = regenerated from `/tmp/fH-g3` (the merged tree,
`reachmap.py evidence --parts wave1,wave2/ui,wave2/loop,wave2/world`). Branch % is of 2 x branches after HWONLY exclusion
("HW" = excluded rows); kill = killed / counted (`--per 8`), reviewed equivalents removed in the after column.

| function | addr | subsystem | part | before | branch / kill before | after | branch / kill after |
|---|---|---|---|---|---|---|---|
| check_mpath_save | 0x800A13E8 | modes | wave1 | V1 | 62% of 4 / 2/3 | V3 | 100% of 4 / 3/3 |
| func_800A1BB4 | 0x800A1BB4 | modes | wave2/ui | V1 | 50% of 6 / 2/6 | V3 | 100% of 6 / 6/6 (2 equiv.) |
| func_800A1C6C | 0x800A1C6C | modes | fe10 | UNPORTED | - | V3 | fe10 hand port (sec. 2) |
| func_800A1DD4 | 0x800A1DD4 | modes | fe10 | UNPORTED | - | V3 | fe10 hand port (sec. 2) |
| track_data_decompress | 0x800A1F18 | modes | fe10 | VACUOUS | 8% of 13 | V3 | fe10 hand port (sec. 2) |
| track_process_main | 0x800A2D4C | modes |  | UNTESTED | - | UNTESTED | - |
| track_render_process | 0x800A377C | modes | wave2/ui | V1 | 16% of 67 | V1 | 22% of 67 |
| save_write_data | 0x800AF06C | modes | wave2/ui | V1 | 33% of 15 / 7/7 | V3 | 90% of 15 / 7/7 (1 equiv.) |
| cpak_read | 0x800B0180 | modes | wave2/ui | V2 | 97% of 16 / 11/19 | V3 | 97% of 16 / 8/8 |
| draw_speedometer | 0x800C7818 | hud |  | UNTESTED | - | UNTESTED | - |
| hud_render | 0x800CADA4 | hud | wave1 | V2 | 87% of 34 (1 HW) / 12/16 | V3 | 94% of 34 (1 HW) / 8/8 |
| func_800CC040 | 0x800CC040 | modes | fe10 | V1 | 3% of 18 | V3 | fe10 hand port (sec. 2) |
| func_800CD104 | 0x800CD104 | modes | fe10 | UNTESTED | - | V3 | fe10 hand port (sec. 2) |
| replay_save_prompt | 0x800DABDC | modes | wave2/ui | V1 | 64% of 18 / 6/8 | V1 | 72% of 18 / 6/8 |
| save_settings | 0x800DE20C | modes | fe10 | UNTESTED | - | V3 | fe10 hand port (sec. 2) |
| func_800EF288 | 0x800EF288 | hud | wave2/loop | V1 | 60% of 10 / 3/7 | V3 | 95% of 10 / 6/7 (1 equiv.) |
| func_800EF62C | 0x800EF62C | hud | wave1 | V1 | 72% of 16 / 6/8 | V3 | 97% of 16 / 7/8 |
| explosion_effect | 0x800EF8F4 | hud | wave2/ui | V2 | 80% of 21 (12 HW) / 3/6 | V3 | 90% of 21 (12 HW) / 4/5 (3 equiv.) |
| func_80105EA8 | 0x80105EA8 | hud | wave2/world | V1 | 50% of 43 (12 HW) / 5/8 | V1 | 50% of 43 (12 HW) / 5/8 |
| func_80106874 | 0x80106874 | hud | wave2/loop | V1 | 79% of 14 / 2/8 | V3 | 89% of 14 / 7/8 |
| func_80106D94 | 0x80106D94 | hud | wave1 | V1 | 78% of 44 (28 HW) / 6/8 | V3 | 80% of 44 (28 HW) / 7/7 (1 equiv.) |
| func_80107EDC | 0x80107EDC | hud | wave2/world | V1 | 75% of 10 / 3/6 | V3 | 100% of 10 / 5/6 (2 equiv.) |
| func_80108154 | 0x80108154 | hud | wave2/world | V1 | 72% of 14 (3 HW) | V3 | 96% of 14 (3 HW) / 8/8 |
| func_80108F40 | 0x80108F40 | hud | wave2/loop | V1 | 80% of 22 / 4/7 | V3 | 89% of 22 / 7/7 (1 equiv.) |
| func_80109468 | 0x80109468 | hud | wave1 | V1 | 66% of 57 / 5/7 | V1 | 67% of 57 / 5/7 (1 equiv.) |
| func_80109A60 | 0x80109A60 | hud | wave1 | V1 | 78% of 27 / 7/8 | V3 | 91% of 27 / 8/8 |
| func_80109F54 | 0x80109F54 | hud | wave2/world | V1 | 57% of 29 / 6/8 | V3 | 86% of 29 / 7/8 |
| func_8010B5D0 | 0x8010B5D0 | hud | wave2/world | V1 | 75% of 6 / 5/8 | V3 | 83% of 6 / 5/6 (2 equiv.) |

## 6. What stays not done (6) and why

| function | addr | level | why |
|---|---|---|---|
| track_process_main | 0x800A2D4C | UNTESTED | the pak note open / create (1752 B: lock queue, osPfsFindFile / osPfsAllocateFile 0x8000A970 / 0x8000B240 / 0x8000A520, pak_err_map, the error callback with retry, the 16-slot note table). Only an `unvalidated/` draft exists and it is a truncated 10-line body: a full hand port from the disassembly is needed (the fe10 pattern of sec. 2 applies directly: its callers 0x800CC040 / 0x800CD104 were validated with it replaced by a routine). Not reached in the time of this pass |
| draw_speedometer | 0x800C7818 | UNTESTED | the menu-item draw callback (1704 B; implicit interface fp / caller sp+4, docs/108). No session enters it (entered 0: a blind spot), only an unvalidated draft; needs a hand port and designed menu-item states. Not reached |
| track_render_process | 0x800A377C | V1 (22 % of 67) | a large state machine (the pak / ghost menu render loop with blocking queues); brgen found 3 outcomes in 800 candidates; most arms need menu states no capture reaches |
| replay_save_prompt | 0x800DABDC | V1 (72 % of 18, 6/8) | the remaining outcomes: two IDO divide traps by the font line height 0x800B3F50 (`break 7` arms: the ROM faults, never a valid case), its -1 divisor arms (reachable only by making the font height -1; on every dump with a usable font the text layout 0x800B24EC then faults first), the cursor-wrap arm 0x800DAD80 (reachable only when all 14 items are off, where the search loop never ends in the ROM too) and 0x800DAE24 taken |
| func_80105EA8 | 0x80105EA8 | V1 (50 % of 43, 12 HW) | the HUD position / lap panel; ~35 outcomes in whole unexecuted blocks (per-mode panels); brgen 800 candidates found none; needs designed panel states per game mode |
| func_80109468 | 0x80109468 | V1 (67 % of 57) | the mini-map dot pass: the open outcomes are the IDO divide checks of the scaled coordinates (trap arms, data-dependent: not HWONLY) and per-dot edge tests; needs designed map states (docs/108 found the same) |

Not proposed as HWONLY: no thread-only outcome met; the divide-trap arms above are data-dependent (not an approved class).

## 7. Gates (merged tree, main 7c60fc4 merged)

- `sh gamecore/run_all.sh --only ported,wave2/ui,wave2/loop,wave2/world` (`GC_BUILD_DIR=/tmp/fH-g3`, W2_EV_JOBS=2): 4 PASS,
  0 FAIL (ported 570 s, loop 481 s, ui 408 s, world 22 s; world re-run after the `.regs` fixtures: 46/47 PASS, 1 UNTESTED).
- `gamecore/frontend/test_fe10.sh` (`/tmp/fH-fe10full`): PASS fe10 (every target VALIDATED).
- `GC_BUILD_DIR=/tmp/fH-pt2 tools/playable/playthru_gate.sh --resources /tmp/verify13/pt/resources`: **6/6 PASS**, 0 stubs.
- `GC_BUILD_DIR=/tmp/fH-pt2 tools/playable/run --resources /tmp/verify13/pt/resources --modes`: **PASS** (11 modes, 0 own stubs).
- `python3 tools/coverage/reachmap.py evidence --build-dir /tmp/fH-g3 --parts wave1,wave2/ui,wave2/loop,wave2/world`, then `report`.


## 8. Files

| file | what |
|---|---|
| `gamecore/frontend/fe10_ptpak.c` | the six hand ports + entries; MaxPathZeroControls' call interface |
| `gamecore/frontend/test/fe10_t_ptpak.inc`, `fe10_w_ptpak.inc`, `gen_cases_fe10_ptrec.py`, `gen_cases_fe10_ptpak.py`, `oracle_fe10.c` | fe10 targets, cases, stub flags |
| `gamecore/ported/test/cases_gate_fhd.txt`, `cases_gate_fhb.txt`, `cases_gate_fhk.txt` | wave-1 designed / brgen / killgen lines |
| `gamecore/wave2/{ui,loop,world}/test/cases_gate_harvest_fh{d,b,k}.txt` | wave-2 designed / brgen / killgen lines |
| `tools/port/data/argmaps.txt`, `gamecore/ported/test/ipa_maps.txt` | the three IPA maps |
| `tools/port/data/mutation/*.json`, `equivalent_manual.tsv` | mutation archive, 4 reviewed equivalents |
| `tools/coverage/lane_evidence.py` | reads this doc's sec. 2 table |
| `tools/coverage/data/*` | `reachmap.py evidence --parts wave1,wave2/ui,wave2/loop,wave2/world`, `reachmap.py report` |

Lane tools (gitignored): `dumps/fH/` (brgen / brgen_w2 / killgen / killgen_w2 / try / one / hwmerge, repointed from
docs/114's), `.build/fH/` (base / fe10 / mutfe / brw2 / mutw2 / kgw scripts).


