# 117 — final pass, lane H: HUD and game modes

Scope: every live, not-done function (`tools/coverage/data/levels.tsv` class V1 / V2 / UNTESTED / VACUOUS /
UNPORTED, not in `dead.tsv`) whose `tools/plan/inventory/functions.csv` subsystem is `hud` or `modes`: **28** at the
start (main 1b801e5) — hud 15 (V1 12, V2 2, UNTESTED 1), modes 13 (V1 6, V2 1, UNPORTED 2, UNTESTED 3, VACUOUS 1).
Rules: docs/080 (V1 / V2 / V3), docs/056 sec. 9 and every owner decision appended to it (only approved exclusion
classes used; no thread-only outcome tagged). Method as docs/112 / docs/114: real dumps and entry captures with small
recorded edits (`patch=` / `poke=` / `regs=` / `stub=` / code routines poked into free RDRAM) applied identically to
the ROM run (mipsi) and the port; every kept line runs cleanly in the ROM and the port agrees.

## 1. Result

RESULT_TABLE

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
| func_80106D94 | 52800 -> 52805.28 line 68 | feeds only the first conjunct of `d/52800 %10 == 9 && d/5280 %10 == 9 && ...`; the second conjunct puts d/52800 in [m+0.9, m+1), where d/52805.28 has the same floor |

PER_FUNCTION

## 7. Files

| file | what |
|---|---|
| `gamecore/frontend/fe10_ptpak.c` | the six hand ports + entries; MaxPathZeroControls' call interface |
| `gamecore/frontend/test/fe10_t_ptpak.inc`, `fe10_w_ptpak.inc`, `gen_cases_fe10_ptrec.py`, `gen_cases_fe10_ptpak.py`, `oracle_fe10.c` | fe10 targets, cases, stub flags |
| `gamecore/ported/test/cases_gate_fhd.txt`, `cases_gate_fhb.txt`, `cases_gate_fhk.txt` | wave-1 designed / brgen / killgen lines |
| `gamecore/wave2/{ui,loop,world}/test/cases_gate_harvest_fh{d,b,k}.txt` | wave-2 designed / brgen / killgen lines |
| `tools/port/data/argmaps.txt`, `gamecore/ported/test/ipa_maps.txt` | the three IPA maps |
| `tools/port/data/mutation/*.json`, `equivalent_manual.tsv` | mutation archive, 3 reviewed equivalents |
| `tools/coverage/lane_evidence.py` | reads this doc's sec. 2 table |
| `tools/coverage/data/*` | `reachmap.py evidence --parts wave1,wave2/ui,wave2/loop,wave2/world`, `reachmap.py report` |

Lane tools (gitignored): `dumps/fH/` (brgen / brgen_w2 / killgen / killgen_w2 / try / one / hwmerge, repointed from
docs/114's), `.build/fH/` (base / fe10 / mutfe / brw2 / mutw2 / kgw scripts).

GATES
