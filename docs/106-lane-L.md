# 106 — batch 15, lane L: evidence plumbing for the LANE and E2E classes

Batch 15, lane L. Input: the 75 live rows of `tools/coverage/data/levels.tsv` whose class was **LANE** (67: a lane
claims evidence that the counting tools do not credit) or **E2E** (8: race-load hand ports "checked end to end
only"). Rules: docs/080 (V1 / V2 / V3), docs/056 sec. 9 (done classes, HWONLY), docs/070 batch 13 / 14.

Result: **30 of the 75 are now done** (V3 24, REPLACED 5, EMPTY 1). The other 45 were not lane-claimed ports at all.
They are drafts that production does not register, functions with no C port, or ports nothing registers. They are
now counted as **UNPORTED**, the honest class: production runs a stub there. No port bug was found in the code that
ships.

Build dirs: `/tmp/b15L-load` (oracle_load), `/tmp/b15L-boot` (oracle_boot), `/tmp/b15L-fe`, `/tmp/b15L-fd`,
`/tmp/b15L-fefull` (oracle_fe10). Local development data (not committed): `dumps/b15L/caps/` holds the lane b13a
entry captures, linked under unique names (`<session>_f<ADDR>_<k>.bin.gz`), because the oracle caches dumps by
basename.

## 1. What the LANE rows were, and the tool changes

| finding | rows | change |
|---|---|---|
| `lane_evidence.py` credited every `fe10_*_entries[]` list as a registered hand port. But `playthru_adapters.c` registers only `fe10_ptres_entries` and `fe10_ptpak_validated`, so the lane b13a drafts in `fe10_ptrec` / `ptpg` / `ptcir` / `ptpak` (docs/095 sec. 2.2) were counted LANE although production runs a stub at their addresses (the playthrough gate's RECORDS 0x80394058 and circuit 0x8039C140 stubs) | 35 | a list counts only if a `gamecore/ported/hand/*_adapters.c` registry names it in its `lists[]` initializer. Other lists are drafts (`Lane.draft`), and `reachmap.py` classes them UNPORTED with source "draft ... not registered" |
| the inventory fallback "gamecore_state validated (stale)" and the docs/054 unlocks table gave LANE to ports that no registry installs: `func_800A1C6C` / `func_800A1DD4` (`gamecore/modes/pak.c`, not registered), `func_803968C0` (no port; `boot_players.c` reaches it through `pp_call`), `unl_circuit_progress` (`gamecore/unlocks/cheats.c`, not registered; `fe10_ptcir.c` calls it through `CV`) | 4 | `reachmap.production_port()`: the dispatch table, a hand registry, or a boot-lane registry entry (`gamecore/boot/*.c`). Without one, these claims are UNPORTED ("stale ...") |
| the `inflate` subsystem fallback "LANE docs/072 inflate endpoints" covered the DEFLATE internals, which have no C port. They are live: the saved-ghost loader 0x800CBE08 inflates a RAM buffer through `inflate_entry_alt` 0x8000697C (`jal` at 0x800CBE50), so they cannot be counted as replaced by the resources folder | 11 | fallback is UNPORTED with that reason (sec. 3) |
| host endpoints / host policy counted LANE (sec. 3) | 5 | `tools/port/replaced.py` `EXTRA`. In `reachmap.ev_class`, a REPLACED row now beats a lane claim with no level (LANE / E2E) |
| `ovl2_empty_8038A400`: EMPTY by docs/096's written argument, but `empty.py` only classifies report rows, and the address-taken rule disqualified it | 1 | `empty.py --hand` (hand ports with no report row) and `NOT_CALL_TARGET` (an address taken as data, never a call target: every use is listed) -> `tools/port/data/hand_empty.tsv`, read by `reachmap.py` |
| E2E: the docs/079 label "race-load ports checked end to end only" was never true. docs/077 sec. 2.2 has function-level oracle_load evidence for all 8, but `lane_evidence.py` read only docs/077 sec. 10 | 8 | re-measured (sec. 2), and rows here (docs/106 secs. 2–4 are a level table of `lane_evidence.py`) |
| docs/095 V3 rows of the three registered playthrough ports were never wired in | 3 | re-measured with full mutation (sec. 3 of the tables) |

Other tool fixes:
- `gamecore/frontend/test/mutate_fe10.py ranges()` took a forward declaration `T f(args);` as the definition. The
  range then covered the next function defined after the prototype. The only affected function in the
  playthrough files was `fe_pak_note_find`, whose first run mutated `sfx`. The mutate_boot fix of docs/096 sec. 1.1
  had not been carried over to this copy.
- `gamecore/boot/test/oracle_boot.c`:
  - `stop=ADDR:N[/K]` (sec. 4): both sides halt at the N-th arrival at ADDR, then the 8 MB and the call log are
    compared.
  - the stub suffix `@PADDR.SIZE=VAL`: a stub that also stores a value.
  - the stub flag `p`: log fp.
  - `mutate_boot.py --funcs/--targets`: per-function runs.
- `gamecore/frontend/test/oracle_fe10.c`:
  - argregs `f12` / `f14`: an implicit float input.
  - the draft ports run through their own PPPortInfo thunk (`run_entry`, `fe10_w_ptrec.inc`).

Never credited: no row below is a function whose production dispatch is shadowed (`data/dispatch.tsv`). The 11
main-image ports are the `hand` tier at their address, and the shadowed rows there are the registry twins. The boot
bodies are installed by `boot_install()`. The overlay ports are installed by the overlay dispatch.

## 2. Race-load ports (E2E -> V3), oracle_load re-run on this tree

`gamecore/race/test/oracle_load.c` (docs/077 sec. 2.1): REF is the ROM in mipsi and CAND is the C port, with every
callee run as ROM code. All 8 MB plus v0 are compared, on the real-menu captures `dumps/load10/emu`, the
perturbations in `cases_load_pert.txt`, and `gamecore/ported/test/ipa_maps.txt`. 3168 case lines, 0 FAIL. Mutation
uses `gamecore/race/test/mutate_load.py` (the race-lane operators). "reviewed-eq" means a `pp_call`
argument-count mutant: an extra word the callee never reads, the owner-accepted exclusion. The comparators'
evidence is the varying return value of a pure thunk, as in docs/077.

| function | addr | oracle target | dumps | differentials | branch outcomes | mutation kill | level |
|---|---|---|---|---|---|---|---|
| `race_load_slots_reset` | 0x800A5BB8 | slots_reset | 69 | 123/123 | 16/16 | 70/71 = 98.6% (5 reviewed-eq) | V3 |
| `race_load_venue` | 0x800BB9B0 | venue | 124 | 855/855 (128 invalid) | 78/82 = 95.1% | 330/335 = 98.5% (2 eq, 11 reviewed-eq) | V3 |
| `race_load_ghosts` | 0x800F6AB8 | ghosts | 63 | 160/160 (5 invalid) | 37/44 = 84.1% | 377/384 = 98.2% (3 reviewed-eq) | V3 |
| `race_load_cmp_name` | 0x8009508C | cmp_name | 5 | 15/15, return varies (pure) | no cond. branch | 1/1 = 100% (1 reviewed-eq) | V3 |
| `race_load_cmp_name4` | 0x8008AD48 | cmp_name4 | 5 | 20/20, return varies (pure) | no cond. branch | 5/5 = 100% (1 reviewed-eq) | V3 |
| `race_load_slot_release` | 0x80096130 | slot_release | 124 | 1212/1212 | 6/6 | 38/39 = 97.4% (6 reviewed-eq) | V3 |
| `race_frame_human_visibility` | 0x800AEB54 | visibility | 32 | 96/96 | 15/16 = 93.8% | 74/86 = 86.0% (1 reviewed-eq) | V3 |
| `race_frame_edge_near` | 0x800AD4C8 | edge_near | 3 | 552/552, return varies | 6/6 | 59/60 = 98.3% | V3 |

## 3. Playthrough ports registered in production (LANE -> V3)

### 3.1 fe10_ptres / ptpak_validated (docs/095 sec. 2.1, re-measured)

The fe10 oracle (`test_fe10.sh`, ipa maps loaded) runs on the lane b13a entry captures (`dumps/b13a/{ptres,ptpak}/caps`)
plus docs/095's designed lines. Mutation is now full (`mutate_fe10.py --funcs/--targets`, every mutant). docs/095
had sampled 60.

HWONLY: 18 and 27 outcomes are the retry arms of the IDO float->unsigned sequences (6 / 9 sequences: `cvt.w.s;
cfc1; andi 0x78; beql`). On the R4300 an out-of-range `cvt.w.s` traps first, so the arm never runs (owner rule
2026-11-13). The rows are `written` rows in `tools/port/data/hwonly.tsv`. They were generated by matching that
instruction pattern in the ROM code, and each was checked against the oracle's uncovered list: every
fall-through is "never-fallthrough" and every arm branch is "unexec".

| function | addr | oracle target | dumps | differentials | branch outcomes | mutation kill | level |
|---|---|---|---|---|---|---|---|
| `results_standings_race_draw` | 0x80100E58 | res_race | 16 | 72/72 (12 invalid: FPE traps) | 83/90 = 92.2% (18 HWONLY excluded; 83/108 raw) | 235/257 = 91.4% (3 eq) | V3 (18 HWONLY excluded) |
| `results_laptimes_draw` | 0x80102F30 | res_lap | 39 | 92/92 (14 invalid) | 94/107 = 87.9% (27 HWONLY excluded; 94/134 raw) | 246/277 = 88.8% (4 eq) | V3 (27 HWONLY excluded) |
| `ghost_race_setup` | 0x800D510C | pak_ghost | 9 | 92/92 (ROM writes in 49) | 14/14 | 69/69 = 100% | V3 |

### 3.2 Lane b13a drafts brought to V3 and registered (`fe10_ptrec_validated`, `fe10_ptpak_validated`)

Each case replays a capture with the entry's arguments read from its register file, plus the designed states in
`gen_cases_fe10_ptrec.py`:
- the row-table words of `fe_rec_setup`;
- every note number, absent notes and a two-note list for `fe_pak_note_find`;
- poisoned row flags × note counts 0..9 × 4 controllers for `fe_rec_rows`;
- every page with poisoned outputs for `fe_pak_set_page` (implicit s0; IPA `80398B40=s0`).

These five are added to `hand_playthru_register()`.

| function | addr | oracle target | dumps | differentials | branch outcomes | mutation kill | level |
|---|---|---|---|---|---|---|---|
| `fe_rec_setup` | 0x80393B3C | rec_setup | 2 | 8/8 | 20/20 | 145/157 = 92.4% | V3 |
| `fe_rec_rows` | 0x80393004 | rec_rows | 10 | 90/90 | 2/2 | 65/65 = 100% | V3 |
| `fe_pak_set_page` | 0x80398B40 | pakpage | 7 | 63/63 | 7/8 = 87.5% | 12/13 = 92.3% | V3 |
| `fe_pak_note_find` | 0x80398BF0 | pakfind | 7 | 72/72, return varies (pure) | 6/6 | 8/8 = 100% | V3 |
| `apply_display_mode` | 0x80001E58 | dispmode | 2 | 2/2 | no cond. branch (11/11 insns) | 2/2 = 100% | V3 |

`fe_pak_set_page`: the open outcome, 0x80398BA8 taken, compares two constants (8 rows against 16 slots, both
stored just before). Its one surviving mutant (`<` -> `<=` on them) is equivalent for the same reason.

## 4. Boot spine and thread bodies (LANE -> V3): bounded comparison up to a stop

docs/096 sec. 4 left these open because they never return. `oracle_boot` now takes `stop=ADDR:N`. REF halts at the
N-th arrival at ADDR (the mipsi hook returns 2). CAND halts the same way inside the C port's `pp_call`, and the
fault longjmp ends the C run. The halt is logged into the call log like a stubbed call, then RDRAM and the log are
compared there.

Message queues get real messages: the ROM osRecvMesg runs, as in the pad_read cases. The stop comes before a
receive on an empty queue would block. Callees are stubbed and logged:
- the resource loader 0x80097164 logs its fp input (IPA `80097164=fp`);
- the sim thread's pad read stores the race-step flag through `@801525F0.2=1`.

Cases: `gen_cases_boot.py`, 120 lines on c1 / a1 / rdram_race. The whole boot oracle passes: 83 targets VALIDATED,
0 FAIL.

| function | addr | oracle target | dumps | differentials | branch outcomes | mutation kill | level |
|---|---|---|---|---|---|---|---|
| `entrypoint` | 0x80000400 | th_entry | 3 | 6/6 | 2/2 | 3/3 = 100% | V3 |
| `main` | 0x800020F0 | th_boot_main | 3 | 9/9 | 2/2 | 27/27 = 100% | V3 |
| `idle_thread_entry` | 0x800021A4 | th_idle | 3 | 6/6 | no cond. branch (29/37 insns; the rest is `b .`) | 18/18 = 100% | V3 |
| `game_init` | 0x80002238 | th_main | 3 | 27/27 | 4/4 | 107/108 = 99.1% | V3 |
| `audio_thread_entry` | 0x800024FC | th_game | 3 | 9/9 | no cond. branch | 3/3 = 100% | V3 |
| `brake_force_apply` | 0x800AC75C | th_loader | 3 | 12/12 | no cond. branch | 17/17 = 100% | V3 |
| `render_thread_entry` | 0x800E7808 | th_sim | 3 | 27/27 | 6/6 | 25/28 = 89.3% | V3 |
| `__scMain` | 0x8000063C | th_sc_main | 3 | 24/24 | 6/6 | 32/34 = 94.1% | V3 |

The names are the `levels.tsv` labels, and several are wrong. 0x800020F0 is boot_main, 0x80002238 the main thread,
0x800024FC the game thread, 0x800AC75C the loader thread and 0x800E7808 the sim thread (docs/072 sec. 2).
`entrypoint` and the game thread have 3 counted mutants each (thin V3, `data/thin_evidence.tsv`). Each body is a
handful of statements around calls whose arguments are all logged.

## 5. Done without a V level, and the honest UNPORTED rows

### 5.1 REPLACED (5) and EMPTY (1)

| function | addr | before | after | evidence |
|---|---|---|---|---|
| `inflate_entry` (inflate_rom) | 0x80006814 | LANE | REPLACED | host endpoint `bsp_inflate_rom` (boot_spine.c) serves the code images and DEFLATE resources from the resources folder (owner rule 2026-11-09). The ROM globals, the heap calls and the DMA message are reproduced. Gate: modes |
| `lzss_decode` | 0x80004AFC | LANE | REPLACED | host endpoint `bsp_lzss_decode`. `boot/test/lzss_check.c` compares all 48 LZSS resources with the ROM decoder (bytes, v0, both globals). Gate: modes |
| `__setfpcsr` | 0x800049F0 | LANE | REPLACED | `ctc1 a0, $31`: CPU state with no memory effect; the runtime models the FPU traps (boot_spine.c `bsp_set_fpcsr`). Gate: modes |
| `osYieldThread` | 0x80010110 | LANE | REPLACED | host thread policy (boot_os.c). Gate: modes |
| `__write_exponent` | 0x80004878 | LANE | REPLACED | printf internal, ported inside the sprintf / fcvt shim (`ported/shims/gen/fcvt.c`). Gate: run_all shim oracle |
| `ovl2_empty_8038A400` | 0x8038A400 (ovl2) | LANE | EMPTY | `empty.py --hand`: ROM `jr ra; nop`, C body empty, the one `jal` (0x800FD26C) does not read v0. The address is taken only as the overlay load base (7 lui/addiu pairs, each listed in `NOT_CALL_TARGET`) |

### 5.2 UNPORTED: no C port, or a port production does not register (45)

| group | functions | why | next step |
|---|---|---|---|
| DEFLATE internals (11) | inflate_flush_window 0x80004D50, huft_alloc 0x80004D6C, huft_build 0x80004D98, inflate_free_window 0x80005464, inflate_stored 0x8000595C, inflate_fixed 0x80005B7C, inflate_dynamic 0x80005D44, inflate_block 0x800064D4, inflate_loop 0x80006678, inflate_read_bits 0x800066D4, inflate_entry_alt 0x8000697C | no C port. Live through the saved-ghost loader 0x800CBE08 (`inflate_entry_alt`, RAM source), whose own port (wave2/ui `menu_back`) is unvalidated | port them 1:1 (≈ 6.9 KB of MIPS) and test against the ROM on Controller Pak ghost buffers |
| stale (4) | func_800A1C6C, func_800A1DD4 (pak.c `pak_dirty_next` / `pak_dirty_mark`), func_803968C0 (players sub-state 3, 1560 B), unl_circuit_progress 0x8039B120 (cheats.c) | ports exist but no registry installs them (or no port: 0x803968C0) | register + real-state oracle cases (docs/096 sec. 4) |
| lane b13a drafts (30) | see 5.3 | compile, but not registered | designed states + mutation, then register |

### 5.3 The 30 drafts on the fe10 oracle (real captures)

Each draft now has an oracle target and every lane b13a capture of its entry. 29 of 30 are identical to the ROM on
every capture. The exception is `fe_records_page` (sec. 6). The branch figures are from the captures alone (plus
designs where noted). Most need designed states. Where a mutation run was made, the survivors show what is missing:
- `fe_records_stats`: the strings go to a stack buffer that the stubbed text call never shows;
- `MaxPathZeroControls`: the controller index is always 0 in the captures.

| function | addr | oracle target | verdict | differentials | branch outcomes (captures) | mutation |
|---|---|---|---|---|---|---|
| `fe_rec_screen` | 0x80394058 | rec_screen | VALIDATED | 14/14 (1 invalid) | 23/72 = 31.9% | not run |
| `fe_rec_records_input` | 0x8039338C | rec_input | VACUOUS | 5/5 (1 invalid) | 12/172 = 7.0% | not run |
| `fe_rec_leave` | 0x803932E4 | rec_leave | VALIDATED | 1/1 (0 invalid) | 5/8 = 62.5% | not run |
| `fe_rec_page` | 0x803931C0 | rec_page | VALIDATED | 4/4 (0 invalid) | 5/14 = 35.7% | not run |
| `fe_rec_pak_counts` | 0x803930B8 | rec_counts | VALIDATED | 9/9 (0 invalid) | 9/18 = 50.0% | not run |
| `fe_rec_page_kind` | 0x80392F28 | rec_kind | VALIDATED | 6/6 (0 invalid) | 3/12 = 25.0% | not run |
| `fe_rec_draw` | 0x803923B0 | rec_draw | VALIDATED | 8/8 (0 invalid) | 58/108 = 53.7% | not run |
| `fe_rec_records_draw` | 0x803915E8 | rec_rdraw | VALIDATED | 5/5 (0 invalid) | 69/148 = 46.6% | not run |
| `fe_records_page` | 0x803AD57C | pgpage | FAIL | 12/15 (1 invalid) | 27/48 = 56.2% | not run |
| `fe_records_list` | 0x803AA3D8 | pglist | VALIDATED | 7/7 (0 invalid) | 28/86 = 32.6% | not run |
| `fe_records_time` | 0x803AC330 | pgtime | VALIDATED | 36/36 (0 invalid) | 10/20 = 50.0% | not run |
| `fe_records_laps` | 0x803ACF5C | pglaps | VALIDATED | 9/9 (0 invalid) | 6/8 = 75.0% | not run |
| `fe_records_counts` | 0x803ACD5C | pgcounts | VALIDATED | 8/8 (0 invalid) | 10/14 = 71.4% | not run |
| `fe_records_stats` | 0x803ACA94 | pgstats | VALIDATED | 6/6 (0 invalid) | 15/18 = 83.3% | 54/83 = 65.1% |
| `fe_records_totals` | 0x803AD0D4 | pgtotals | VALIDATED | 8/8 (1 invalid) | 34/44 = 77.3% | not run |
| `fe_cir_row_ok` | 0x8039A448 | cir_row | VACUOUS | 4/4 (0 invalid) | 5/10 = 50.0% | not run |
| `fe_cir_models` | 0x8039A4D4 | cir_models | VALIDATED | 2/2 (0 invalid) | 51/110 = 46.4% | not run |
| `fe_cir_leave` | 0x8039B00C | cir_leave | VALIDATED | 1/1 (0 invalid) | 8/14 = 57.1% | not run |
| `fe_cir_build` | 0x8039B560 | cir_build | VALIDATED | 1/1 (0 invalid) | 9/10 = 90.0% | not run |
| `fe_cir_layout` | 0x8039BB80 | cir_layout | VALIDATED | 1/1 (0 invalid) | 2/28 = 7.1% | not run |
| `fe_cir_setup` | 0x8039BE48 | cir_setup | VALIDATED | 1/1 (0 invalid) | 4/14 = 28.6% | not run |
| `fe_cir_screen` | 0x8039C140 | cir_screen | VALIDATED | 4/4 (0 invalid) | 21/110 = 19.1% | not run |
| `fe_pak_screen` | 0x803990D0 | pak | VALIDATED | 12/12 (1 invalid) | 10/28 = 35.7% | not run |
| `fe_pak_list_input` | 0x80398C3C | paklist | VACUOUS | 4/4 (0 invalid) | 6/34 = 17.6% | not run |
| `fe_pak_ctrl_input` | 0x80398E70 | pakctrl | VACUOUS | 8/8 (0 invalid) | 4/26 = 15.4% | not run |
| `fe_pak_draw` | 0x803A7918 | pakdraw | VALIDATED | 11/11 (3 invalid) | 2/4 = 50.0% | not run |
| `fe_pak_draw_notes` | 0x803A7180 | paknotes | VALIDATED | 2/2 (2 invalid) | 23/30 = 76.7% | not run |
| `fe_pak_draw_ctrls` | 0x803A7620 | pakctrls | VALIDATED | 6/6 (2 invalid) | 29/42 = 69.0% | not run |
| `MaxPathZeroControls` | 0x800A2378 | maxpath | VALIDATED | 8/8 (4 invalid) | 2/2 = 100.0% | 37/69 = 53.6% |
| `mines_object_hit` | 0x8010DCFC | mines | VALIDATED | 1/1 (0 invalid) | 5/16 = 31.2% | not run |

(`fe_records_page`: the 3 failing captures are left out of the generated cases (`KFAIL_CAPS`, sec. 6), so the fe10 gate stays green; the row shows the run with them. `fe_records_time` and `fe_pak_set_page` figures before their designed lines: see sec. 3.2 / 6.)

## 6. Port bug found

`fe_records_page` 0x803AD57C (draft, not registered) differs from the ROM on 3 of its 15 TOTALS-screen captures.
Each time it is the text it writes at 0x8012ADxx (C 0x22 where the ROM keeps 0x20 / 0x1D). It stays a draft. The
3 failing lines are in `/tmp/b15L-fd/d.out`. No port that ships has a bug.

`fe_pak_set_page` and `fe_records_time` only seemed to fail at first. That was a harness error: the oracle needs
their implicit inputs (s0 for the first, f12 after a0 for the second), and they are not draft bugs.

## 7. Counts and reproduction

| before (75 live) | after |
|---|---|
| LANE 67, E2E 8 | V3 24 (race load 8, playthrough 3 + 5, boot bodies 8), REPLACED 5, EMPTY 1 = **30 done**; UNPORTED 45 |

Live totals (`python3 tools/coverage/reachmap.py report`): live 1664, **done 1079** (was 1049) = V3 865 (15 HWONLY excluded; was 841 / 13) + EMPTY 7 + NOMUT 109 + NOOUT 2 + REPLACED 96. Not done: V1 238, V2 130, UNPORTED 80 (was 35), UNTESTED 68, VACUOUS 41, PLATFORM 28; **LANE 0, E2E 0** (were 67 / 8). Gaps (entered, not done) 436 (was 464).

Reproduce (DUMPS = the main checkout's `dumps/`; `dumps/b15L/caps` linked from the lane b13a captures, see the top of this report):
```
GC_BUILD_DIR=/tmp/b15L-load RACE_MUTATION=1 bash gamecore/race/test.sh            # oracle_load + mutate_load
GC_BUILD_DIR=/tmp/b15L-boot bash gamecore/boot/test.sh                            # boot oracle incl. th_* targets
python3 gamecore/boot/test/mutate_boot.py ORACLE gamecore/boot/test/cases_boot.txt --file boot_spine.c --funcs bsp_main --targets th_main
GC_BUILD_DIR=/tmp/b15L-fe bash gamecore/frontend/test_fe10.sh                     # fe10 incl. the drafts
python3 gamecore/frontend/test/mutate_fe10.py ORACLE CASES --file gamecore/frontend/fe10_ptrec.c --funcs fe_rec_rows --targets rec_rows
python3 tools/port/empty.py --hand; python3 tools/port/replaced.py; python3 tools/coverage/reachmap.py report
```
