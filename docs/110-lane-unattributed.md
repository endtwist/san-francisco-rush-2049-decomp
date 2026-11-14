# 110 — Batch 15 lane U: the unattributed functions (subsystem `unknown`)

Scope: live, not-done functions whose inventory subsystem was `unknown` (`tools/plan/inventory/functions.csv`; class in
`tools/coverage/data/levels.tsv`; live = not in `dead.tsv`), without the 4 LANE + 1 E2E rows (lane L). After merging
main (batch 14 item 3 had ported 0x80101904, 0x80102448, 0x8010BC84) that is **103 functions**: 58 V1, 34 V2,
4 UNPORTED, 4 VACUOUS, 3 UNTESTED. Build dirs: `/tmp/b15U-base` (before), `/tmp/b15U-w2` (wave 2 before),
`/tmp/b15U-g` + `/tmp/b15U-gp` (final gate), `/tmp/b15U-fe10` (the four ports). Scripts and candidate files:
the session scratchpad (try / one / surv / killing-line generators), not committed.

## 0. Summary

| | functions |
|---|---|
| attributed to a real subsystem (`tools/plan/inventory/attribution.tsv`, applied to `functions.csv`) | **103 / 103** (41 high, 50 medium, 12 low confidence) |
| UNPORTED -> ported -> **V3** (sec. 2) | 4 |
| V2 -> **V3** | 18 |
| V1 -> **V3** | 12 |
| VACUOUS -> **V3** (func_8008A6A4) / **NOMUT** (func_800BEA30) / **NOOUT** (func_8010C7CC) | 3 |
| **done in scope: 37 of 103** | |
| left: V1 46, V2 16, VACUOUS 1 (func_800E7DD0), UNTESTED 3 (func_800C8918, func_800CBF2C, func_800CC50C) | 66 |

Subsystems now: frontend 37, hud 12, render 11, memory_res 10, race 9, audio 7, physics 3, objects 3, track 2,
math 2, libc 2, effects 2, camera 2, battle 1. Moves into other lanes' subsystems (audio 7, frontend 37) were
finished here, not handed over.

Port bugs found: **0** (every designed line agreed ROM vs port on its first run; no FAIL, no KFAIL). The fork that
ported the four UNPORTED functions also found none.

**Gates** (final tree): `gamecore/ported/test.sh` PASS (`/tmp/b15U-gp`, 23876 unique lines, 0 skipped);
`gamecore/wave2/{loop,world,vehicle,ui}/test.sh` PASS (`/tmp/b15U-g`: loop 58 VALIDATED / 1 KFAIL (known) / 2
UNTESTED, world 46, vehicle 49, ui 35 + 4 VACUOUS); `gamecore/frontend/test_fe10.sh` PASS (`/tmp/b15U-fe10`, 74
VALIDATED: 70 + the 4 ports). Coverage: sec. 6.

## 1. Attribution (all 103)

Method: callers / callees / data touched, from a call graph decoded from the game-image words
(`SFRush2049-decomp/asm/us/blob/*.s`: `jal`, out-of-extent `j`, lui/addiu constants and address-taken function
constants), the ported C (field names in the generated ports), and the identification table of docs/088
Appendix A (78 of the 103 rows; its proposals were never applied to the inventory). The other 25 were attributed
here (evidence column of `attribution.tsv`). Each row of `tools/plan/inventory/attribution.tsv` carries subsystem,
confidence, evidence and the game-image callers.

How it is applied: `build_inventory.py` has a new rule **lane attribution** (after every automatic rule except
the neighbour guess; attributed rows do not seed the neighbour guess, so no other row moves). A full
`build_inventory.py` run on today's tree also refreshes ~1900 unrelated cells (gamecore refs / state / ~950
subsystems from the newer STATUS files); that regeneration is a separate decision, so it was not committed. Instead
`tools/plan/inventory/apply_attribution.py` changes only the subsystem / provenance of the listed rows, with exactly
the values the rule gives (103 lines of `functions.csv` changed, CRLF kept; `--check` verifies).

Notable corrections of inventory names (names unchanged; renaming is names.tsv + regen): `client_sync` is
voice_volume_set (audio), `leaderboard_update` voice_is_playing (audio), `task_complete_signal` the DMA-list thread
(memory_res), `buffer_swap` car_visuals_update (render), `arb_rate_set` view_setup (render), `dispatch_handler`
set_text_color (render), `graphics_chunk` / `place_cars_in_order` / `graphics_chunk_b` the end-of-race stats commits
(race), func_800C8918 the voice-entity manager shutdown (audio), func_800F769C the TOTALS stats accumulation
(frontend).

## 2. Ports (the four UNPORTED functions)

Ported 1:1 from the disassembly (`tools/playable/mdis.py ADDR fn`) into `gamecore/frontend/fe10_ptu.c`, the
docs/105 method: every ROM store and call kept in ROM order, every value read from the mirror (no ROM data compiled
in), registered through `hand_playthru_register()` (`gamecore/ported/hand/playthru_adapters.c`, list
`fe10_ptu_entries`, origin 'h'; source in `playthru_adapters.mk`). Oracle: the fe10 oracle
(`gamecore/frontend/test_fe10.sh`; targets `test/fe10_t_ptu.inc`, wrappers `test/fe10_w_ptu.inc`, cases
`test/gen_cases_fe10_ptu.py`), REF = the ROM function in mipsi, CAND = the port with every callee as ROM code, all
8 MB + v0 compared. Mutation: `mutate_fe10.py --per 60 --seed 7` per function plus its helpers.

None of the four is entered by any recorded session (`levels.tsv` entered 0), so there is no entry capture at them.
Base states are the real emulator entry captures (`dumps/b13a/emu/<session>/cap`, cov10 sessions from power-on with
pad input only, linked as `dumps/b13a/ptend/caps/<session>_f<ADDR>_<k>`, docs/105 sec. 5) of the screen each one
belongs to, with the state that selects it designed on top (scratch structures at 0x807F0000). Every differential
was identical on the first run: no port bugs.

New IPA map: `0x800C7EC8 s0` (its file-entry argument is s0, set by its only caller 0x800C813C): added to
`tools/port/data/argmaps.txt` (`func_800C7EC8 args=s0`) and to the generated `gamecore/ported/test/ipa_maps.txt` and
`gamecore/wave2/loop/test/ipa_maps.txt` (before the trailing GENERATED line), so the wave2/loop oracle passes s0 when
0x800C813C's port calls the ROM function.


| function | addr | subsystem (evidence) | what it does | cases (identical/total) | dumps | branch outcomes | mutation | level |
|---|---|---|---|---|---|---|---|---|
| `kills_table_draw` | 0x80102980 | frontend: post-race results (only caller `results_laptimes_draw` 0x80102F30, fe10_ptres, when the game mode s32 0x8014A110 == 6 = battle; callees only the text / box UI helpers 0x80100D5C, 0x800B74A0, 0x800B71D4, 0x800BE7BC, 0x800B4360, 0x800B65B4; data: players 0x8014A108, teams 0x8012E67C, battle kill matrix 0x80149428, battle scores 0x80152BBB) | Battle results kills table: (players + 2) rows by (players + 1) columns of 60 x 16 boxes tinted by team (0x40 on the diagonal, 0x80 elsewhere), names per row / column, the score row, and per cell the kills of player c-1 on player r-2 (colour 4 on the diagonal). | 22/22, 0 invalid | 6 captures from 2 sessions (battle2p f80101904, stunt f80102448: the same results screen) | 76/82 = 92.7 % (6 infeasible: the rounding fix-ups of the signed `/ 2` on R*16 and C*60, which are positive whenever a loop runs, since R, C <= 32769) | 55/60 = 91.7 % | V3 |
| `unlocks_msg_draw` | 0x80103D28 | frontend: post-race (only caller the post-race draw 0x80105480, state s32 0x80140B20 == 1, jump table 0x801248A0; data: the unlock tables 0x80150DD8..0x80150F45 against the previous copies 0x801426A0..0x80142DC5, flags 0x80142694) | NEW ITEMS message per flagged player: counts the newly earned items in seven groups, sizes / moves the player's box, draws the two title lines and one centred line per new item (track / car names, formatted string-table entries). | 40/40, 0 invalid | 3 captures from 3 sessions (race1p, ghost, circuit f80104704: the same post-race draw, state 3) | 94/94 = 100 % | 56/60 = 93.3 % | V3 |
| `ghost_save_draw` | 0x80104B14 | frontend: post-race ghost save (only caller 0x80105480 state 4; data: ghost record 0x801461A8, pak port 0x801460C0, pak status 0x801461C0, records 0x80146198, menu cursor 0x80144DA0, the save-flow flags 0x801460F0 / 0x801460FC / 0x80146148) | SAVE GHOST screen: title, the record's name and time (m / s / ms from the f32 time), then the saving message, the YES / NO box, the pak message, or the 4-row menu with the pak status row (jump table on the status -5..2). | 85/85, 0 invalid | 4 captures from 2 sessions (ghost, race1p f80104704) | 32/32 = 100 % | 55/58 = 94.8 % (2 uncompilable) | V3 |
| `pak_ghost_entry_add` | 0x800C7EC8 | memory_res: Controller Pak ghost manager (only caller 0x800C813C, pak_note_scan, the pak file scan; callees the pak file loader 0x800A2990, the file check / repair 0x800C7818, list insert 0x80091FBC; data: the pak slot tables 0x8013C128 / 0x8013E5D8, the ghost list 0x8012E6D8, the option bytes 0x80146108) | Adds a pak ghost file entry (IPA: entry in s0) to the sorted ghost list: returns 0 if listed or the data is missing / bad, else fills its slot record (callbacks, name / date copies), on the first entry loads the 21 option bytes from it, inserts it by name and returns the slot. | 30/30, 0 invalid | 2 captures (pakcreate f8000F8D0 3 / 4: entry 0x80144D5C with its file loaded) | 24/24 = 100 % | 59/60 = 98.3 % | V3 |

What the designed cases test, beyond the base states:
- **0x80102980:** players -3..4 with teams 0..3 and a distinct kill matrix; 4 players with teams 4..9 (no tint; their
  text colour words given a valid colour), negative kill bytes, per-car scores; 3 players on the second base.
- **0x80103D28:** player 0 with mixed / all new / nothing new / everything old items in every group; no box;
  2..4 players x layouts 0..2 with alternating flags and boxes; 0 and -1 players; the line height stubbed (both
  sides) to 7 / -13 / 0 (the `h*k / 2` rounding).
- **0x80104B14:** a designed record (name, time) on the state-3 captures; cursor -1..4 x pak status -6..3 (both ends
  of the jump table and out of range); ports 1 / 3; times 0, 59.999, 60, 3599.5, -12.25, 0.0005, 1e6; each message
  flag alone, with others, and set to a value other than 1.
- **0x800C7EC8:** entry already listed; list emptied (0x80117428 set / clear: the option-byte load); lists of one and
  two other entries with names ordered around the new one (walk past the first, insert before / after); the entry
  second on the list; port / slot 1/0, 2/3, 3/15; the file loader 0x800A2990 stubbed (both sides; it reads the pak)
  with and without data; the file header byte +0xC != 0x10 (0x800C7818 answers 1, then deletes through 0x800A2680,
  stubbed both sides, and answers 0); 0x800C7818 stubbed to 0 / 1 / 2; the stored words poisoned (record callbacks,
  0x8013FEC8, the byte past the 21 options).

Mutation survivors: shadow-frame offsets (`fp ± 0x18C / 0x1A8 / 0xB8`), the osRecvMesg block flag, `> 0` / `>= 0`
and `<= 0` / `< 0` on loop counts whose zero case runs no iteration either way, 0x1A4 -> 0x1A5 (an unaligned read
of the same positive count), the 0x80118E24 = 3 stores of the message box (the value is already 3 in every state),
the box height factor 6 -> 7 of the ghost messages, one address-offset mutant in the old-flag table bases, and
`> 0` / `>= 0` on the name compare (equal names are not a state the game builds: one file per name).

## 3. Levels, per function

Before = `levels.tsv` at the start; after = `tools/port/report.py` over the gate build (branch outcomes on the ROM
code, HWONLY excluded; kill = mutation record, archive `tools/port/data/mutation/*.json`).

| addr | name | subsystem | conf. | before | after | ROM branch | kill |
|---|---|---|---|---|---|---|---|
| 0x8008A6A4 | `func_8008A6A4` | memory_res | high | VACUOUS | V3 | 100 % of 0 | 4/4 |
| 0x8008AC74 | `task_complete_signal` | memory_res | medium | V2 | V3 | 100 % of 1 | 5/5 |
| 0x8008C768 | `func_8008C768` | math | high | V2 | V2 | 100 % of 6 | 5/8 |
| 0x80090770 | `func_80090770` | battle | medium | V1 | V3 | 100 % of 0 | 4/4 |
| 0x80091E5C | `client_sync` | audio | medium | V2 | V3 | 100 % of 2 | 6/7 |
| 0x80091FBC | `func_80091FBC` | memory_res | high | V1 | V3 | 92 % of 18 | 4/4 |
| 0x8009211C | `func_8009211C` | memory_res | high | V1 | V3 | 97 % of 18 | 3/3 |
| 0x800924F4 | `buffer_swap` | render | medium | V1 | V1 | 17 % of 30 | 1/7 |
| 0x8009F058 | `func_8009F058` | render | high | V1 | V1 | 55 % of 66 | 2/4 |
| 0x800A3424 | `func_800A3424` | memory_res | high | V2 | V3 | 93 % of 7 | 7/8 |
| 0x800A3640 | `func_800A3640` | objects | medium | V1 | V1 | 75 % of 4 | 6/6 |
| 0x800A3724 | `func_800A3724` | memory_res | high | V2 | V3 | 100 % of 0 | 6/6 |
| 0x800A47C0 | `func_800A47C0` | libc | high | V1 | V3 | 93 % of 14 | 5/6 |
| 0x800A557C | `func_800A557C` | math | medium | V2 | V2 | 100 % of 5 | 4/6 |
| 0x800A5908 | `arb_rate_set` | render | medium | V2 | V3 | 100 % of 0 | 7/7 |
| 0x800A5A40 | `func_800A5A40` | render | medium | V1 | V1 | 50 % of 2 | 1/2 |
| 0x800A7428 | `func_800A7428` | render | high | V1 | V3 | 100 % of 0 | 4/4 |
| 0x800A78BC | `func_800A78BC` | render | medium | V2 | V3 | 93 % of 7 | 6/7 |
| 0x800B4DA4 | `func_800B4DA4` | frontend | medium | V2 | V2 | 100 % of 3 | 6/8 |
| 0x800B4FB0 | `func_800B4FB0` | frontend | medium | V2 | V2 | 80 % of 15 | 6/8 |
| 0x800B66B0 | `func_800B66B0` | libc | high | V1 | V3 | 100 % of 8 | 6/6 |
| 0x800B74A0 | `dispatch_handler` | render | high | V1 | V1 | 41 % of 23 | 4/6 |
| 0x800B9740 | `func_800B9740` | track | medium | V2 | V3 | 100 % of 12 | 8/8 |
| 0x800BC21C | `func_800BC21C` | camera | medium | V2 | V3 | 100 % of 4 | 7/7 |
| 0x800BEA30 | `func_800BEA30` | render | medium | VACUOUS | NOMUT | 100 % of 0 | - |
| 0x800BF148 | `leaderboard_update` | audio | medium | V2 | V2 | 100 % of 1 | 1/3 |
| 0x800C4CF8 | `func_800C4CF8` | track | low | V2 | V3 | 100 % of 7 | 7/8 |
| 0x800C4F68 | `func_800C4F68` | race | medium | V1 | V1 | 59 % of 27 | 6/7 |
| 0x800C7EC8 | `func_800C7EC8` | memory_res | high | UNPORTED | V3 (sec. 2) | sec. 2 | sec. 2 |
| 0x800C813C | `func_800C813C` | memory_res | medium | V1 | V1 | 23 % of 22 | 4/8 |
| 0x800C8918 | `func_800C8918` | audio | medium | UNTESTED | UNTESTED | - % of 6 | - |
| 0x800CB748 | `func_800CB748` | memory_res | low | V1 | V1 | 50 % of 11 | 6/8 |
| 0x800CBF2C | `func_800CBF2C` | frontend | medium | UNTESTED | UNTESTED | - | - |
| 0x800CC50C | `func_800CC50C` | memory_res | low | UNTESTED | UNTESTED | - | - |
| 0x800D11BC | `func_800D11BC` | physics | medium | V2 | V2 | 100 % of 0 | 6/8 |
| 0x800D348C | `func_800D348C` | race | high | V1 | V1 | 52 % of 46 | 4/8 |
| 0x800D6160 | `func_800D6160` | audio | medium | V1 | V1 | 42 % of 6 | 7/8 |
| 0x800D63EC | `func_800D63EC` | render | low | V1 | V1 | 50 % of 1 | 3/6 |
| 0x800D6914 | `func_800D6914` | frontend | low | V2 | V2 | 80 % of 20 | 6/8 |
| 0x800D7634 | `func_800D7634` | frontend | medium | V1 | V1 | 16 % of 41 | 3/6 |
| 0x800D9058 | `func_800D9058` | frontend | medium | V1 | V1 | 67 % of 12 | 5/8 |
| 0x800DA2C0 | `func_800DA2C0` | frontend | low | V1 | V1 | 66 % of 38 | 5/8 |
| 0x800DB1E0 | `func_800DB1E0` | frontend | high | V1 | V1 | 38 % of 26 | 3/8 |
| 0x800DC57C | `func_800DC57C` | frontend | high | V1 | V3 | 100 % of 4 | 7/8 |
| 0x800DC628 | `func_800DC628` | frontend | medium | V2 | V3 | 92 % of 6 | 8/8 |
| 0x800DDEA4 | `func_800DDEA4` | frontend | medium | V1 | V3 | 100 % of 5 | 8/8 |
| 0x800DDF28 | `func_800DDF28` | frontend | medium | V1 | V3 | 100 % of 5 | 8/8 |
| 0x800DE860 | `func_800DE860` | race | low | V2 | V2 | 81 % of 29 | 3/6 |
| 0x800E0050 | `func_800E0050` | audio | high | V1 | V1 | 77 % of 28 | 5/7 |
| 0x800E05F0 | `func_800E05F0` | audio | medium | V1 | V1 | 64 % of 25 | 4/7 |
| 0x800E1F80 | `func_800E1F80` | physics | low | V2 | V2 | 85 % of 10 | 3/4 |
| 0x800E56F8 | `func_800E56F8` | race | high | V1 | V1 | 43 % of 43 | 5/7 |
| 0x800E5C9C | `func_800E5C9C` | physics | low | V2 | V2 | 92 % of 6 | 3/8 |
| 0x800E7DD0 | `func_800E7DD0` | race | medium | VACUOUS | VACUOUS | 44 % of 17 | - |
| 0x800E9E2C | `func_800E9E2C` | effects | low | V1 | V1 | 36 % of 11 | 1/4 |
| 0x800EA108 | `func_800EA108` | effects | low | V2 | V2 | 83 % of 3 | 5/7 |
| 0x800ED66C | `func_800ED66C` | render | high | V1 | V3 | 100 % of 5 | 3/3 |
| 0x800EF288 | `func_800EF288` | hud | high | V1 | V1 | 70 % of 10 | 3/7 |
| 0x800EF62C | `func_800EF62C` | hud | high | V1 | V1 | 72 % of 16 | 6/8 |
| 0x800F0674 | `func_800F0674` | frontend | high | V1 | V1 | 67 % of 26 | 3/5 |
| 0x800F084C | `func_800F084C` | frontend | high | V2 | V3 | 83 % of 3 | 4/4 |
| 0x800F0914 | `func_800F0914` | frontend | high | V1 | V1 | 58 % of 27 | 8/8 |
| 0x800F0F44 | `func_800F0F44` | frontend | medium | V1 | V1 | 37 % of 15 | 5/8 |
| 0x800F1210 | `func_800F1210` | frontend | medium | V1 | V1 | 72 % of 32 | 7/8 |
| 0x800F1930 | `func_800F1930` | frontend | medium | V1 | V1 | 64 % of 46 | 8/8 |
| 0x800F1D04 | `func_800F1D04` | frontend | medium | V1 | V1 | 24 % of 19 | 4/7 |
| 0x800F207C | `func_800F207C` | frontend | medium | V1 | V1 | 35 % of 46 | 3/8 |
| 0x800F2718 | `func_800F2718` | frontend | medium | V2 | V3 | 89 % of 14 | 7/8 |
| 0x800F42C8 | `func_800F42C8` | frontend | medium | V2 | V2 | 100 % of 1 | 6/8 |
| 0x800F43B8 | `func_800F43B8` | frontend | medium | V2 | V2 | 91 % of 11 | 4/7 |
| 0x800F45F8 | `func_800F45F8` | frontend | medium | V1 | V1 | 17 % of 33 | 6/8 |
| 0x800F497C | `graphics_chunk` | race | medium | V1 | V1 | 77 % of 13 | 6/8 |
| 0x800F4B8C | `graphics_chunk_b` | race | medium | V2 | V2 | 82 % of 11 | 6/8 |
| 0x800F54C0 | `place_cars_in_order` | race | medium | V1 | V1 | 64 % of 11 | 5/8 |
| 0x800F6928 | `func_800F6928` | render | medium | V1 | V3 | 93 % of 9 | 8/8 |
| 0x800F7564 | `unl_any_circuit` | frontend | high | V2 | V3 | 100 % of 3 | 6/6 |
| 0x800F7644 | `unl_any_circuit` | frontend | high | V2 | V3 | 100 % of 3 | 7/7 |
| 0x800F769C | `func_800F769C` | frontend | medium | V1 | V1 | 65 % of 13 | 0/6 |
| 0x800FDF88 | `func_800FDF88` | race | medium | V2 | V3 | 100 % of 1 | 8/8 |
| 0x80100564 | `func_80100564` | frontend | medium | V2 | V2 | 86 % of 21 | 6/8 |
| 0x80100B8C | `func_80100B8C` | frontend | medium | V1 | V3 | 100 % of 1 | 4/4 |
| 0x80102980 | `func_80102980` | frontend | high | UNPORTED | V3 (sec. 2) | sec. 2 | sec. 2 |
| 0x80103D28 | `func_80103D28` | frontend | high | UNPORTED | V3 (sec. 2) | sec. 2 | sec. 2 |
| 0x80104B14 | `func_80104B14` | frontend | high | UNPORTED | V3 (sec. 2) | sec. 2 | sec. 2 |
| 0x80105480 | `func_80105480` | frontend | high | V1 | V1 | 74 % of 19 | 6/8 |
| 0x80105EA8 | `func_80105EA8` | hud | high | V1 | V1 | 45 % of 43 | 5/8 |
| 0x80106874 | `func_80106874` | hud | medium | V1 | V1 | 79 % of 14 | 2/8 |
| 0x80106D94 | `func_80106D94` | hud | high | V1 | V1 | 78 % of 44 | 6/8 |
| 0x80107EDC | `func_80107EDC` | hud | high | V1 | V1 | 75 % of 10 | 3/6 |
| 0x80108154 | `func_80108154` | hud | medium | V1 | V1 | 64 % of 14 | - |
| 0x80108AB0 | `func_80108AB0` | hud | high | V2 | V3 | 86 % of 11 | 7/8 |
| 0x80108F40 | `func_80108F40` | hud | high | V1 | V1 | 80 % of 22 | 4/7 |
| 0x80109A60 | `func_80109A60` | hud | high | V1 | V1 | 78 % of 27 | 7/8 |
| 0x80109F54 | `func_80109F54` | hud | high | V1 | V1 | 57 % of 29 | 6/8 |
| 0x8010A7A4 | `func_8010A7A4` | frontend | high | V2 | V3 | 100 % of 3 | 7/7 |
| 0x8010A8D0 | `func_8010A8D0` | frontend | high | V1 | V1 | 75 % of 6 | 5/7 |
| 0x8010AEAC | `func_8010AEAC` | frontend | high | V1 | V1 | 69 % of 8 | 7/8 |
| 0x8010B5D0 | `func_8010B5D0` | hud | high | V1 | V1 | 75 % of 6 | 5/8 |
| 0x8010B7FC | `func_8010B7FC` | frontend | medium | V1 | V1 | 75 % of 4 | 6/8 |
| 0x8010C02C | `func_8010C02C` | objects | high | V2 | V2 | 88 % of 12 | 3/5 |
| 0x8010C2E4 | `func_8010C2E4` | camera | medium | V1 | V1 | 33 % of 12 | 3/6 |
| 0x8010C7CC | `func_8010C7CC` | objects | low | VACUOUS | NOOUT | 100 % of 0 | - |
| 0x8010FBE0 | `func_8010FBE0` | audio | medium | V2 | V3 | 100 % of 0 | 1/1 |

## 4. What was done per class

Designed lines: `gamecore/ported/test/cases_gate_lane15u.txt` (167 lines), `gamecore/wave2/world/test/
cases_gate_harvest_lane15u.txt` (19), `gamecore/wave2/loop/test/cases_gate_harvest_lane15u.txt` (8). Each comment
names the outcome or the surviving mutant it targets. Methods:

- **Survivors of an address offset** (`base + i*k` -> `base - i*k`, `+5` -> `+9`): a second element (i >= 1) with a
  distinct value, and the bytes below / beside the record poisoned (func_800A3424, func_800A3724, arb_rate_set,
  func_800F2718, func_800F42C8, func_800FDF88, func_8010FBE0, task_complete_signal, func_800F7564 / func_800F7644).
- **Boundaries** (`<` vs `<=`): the value exactly at the limit, read from the mirror (func_800DC628 (a+b+7)>>3 == 32
  and b == 32, func_800BC21C z == +-400 with a value where `v * 0.0025f` and `v / 400` differ by one ulp (9.0, 2.5),
  client_sync opacity -0.0 and 1.00003 (inside the `1.0 * 1.0001` mutant), func_80108AB0 heading == +-pi/2,
  func_8010A7A4 slide == 0x801248D4, func_800A78BC a full 200-record pool).
- **Sign extension** (s16 -> u16): negative counts / coordinates (func_800C4CF8, func_800F7564 / func_800F7644,
  func_8010A7A4 row -1).
- **Pure functions built from scratch**: the generic list insert / remove (func_80091FBC / func_8009211C: direct /
  indirect x singly / doubly lists, head / middle / tail / empty / absent; 21 -> 33 and 23 -> 35 of 36 outcomes),
  memmove func_800A47C0 (overlap both ways, alignments, n = 0 / 3 / 4), the code-bit reader func_800DC57C, the option
  getters func_800DDEA4 / func_800DDF28, text_byte_len func_800B66B0 (plain / 0xFF double-byte, max 0 / -1 / n),
  the pak byte getter func_8008A6A4, the fade / dim curve func_800ED66C / func_800F6928 (display-list head
  0x80149438 pointed at scratch, as the existing func_8010A7A4 lines do), the profanity filter func_800F084C (the
  first pattern string itself, passed in place from the mirror so no ROM text is copied into the case file: kills the `p + 4` mutants).
- **Second dumps** for functions whose only gap was one dump (func_80090770, func_800A7428).
- **HWONLY rows** (`tools/port/data/hwonly.tsv`, method `written`, 8 rows): the IDO float->unsigned conversions of
  func_800ED66C and func_800F6928 (the flag fall-through and its retry arm trap on the R4300, owner rule 2026-11-13;
  the sign test of the direct result is never taken because both paths are guarded by x >= 0 / value > 0).
- **NOOUT** (`tools/port/data/noout.tsv`): func_8010C7CC = four home-slot stores and `return 0`; no direct call,
  address-taken, pointer-call readers always read 0.

Mutation: `mutgate.py --per 8` (wave 1) and `mutgate_w2.py --per 8` (world, loop), archived by mutarchive.

## 5. What is left, and why

| function(s) | state | why |
|---|---|---|
| func_800A557C (tanf) | V2 4/6 | the two survivors are the exact-limit compares: at |x| == 6.7465e9 the ROM's float->int conversion traps (FPE), and |xnum| == 2.33e-10 gives the same bits on both paths |
| func_800B4DA4 | V2 6/8 | the survivors change the arguments of update_viewport 0x80001F2C, whose effect does not depend on them in any dump |
| func_800F42C8 | V2 6/8 | u8 -> s8 of fields packed into 1 / 3 bits by 0x800DC1AC: only the high bits differ, which the packer drops (equivalent) |
| func_800E5C9C | V2 3/8 (not re-run) | 2 of the survivors are provably equivalent (value 0 -> magnitude 0; 5000 - 5000 = 0 times a positive constant), so 7/8 is the ceiling only if all 3 others are killed |
| leaderboard_update | V2 1/3 | both survivors change the argument of func_800BF01C, which is EMPTY (jr ra): equivalent |
| func_800EA108 | V2 5/7 | a negative +246 (the s16 mutant) makes 0x8008D6FC index its table below its start: the ROM faults, so no valid line can kill it |
| func_8008C768 (atan2f) | V2 5/8 | `y > 0` after the `y == 0` return and `y > 0` vs `>= 0` on y = +-0 are equivalent; only a NaN line could kill one |
| func_800D11BC, func_800D6914, func_800B4FB0, func_80100564, func_800DE860, func_800E1F80, func_800F43B8, graphics_chunk_b, func_8010C02C | V2 | not attempted (time) or first designs invalid (func_800D11BC: the race_car_reset capture's object is not the car array) |
| func_8010AEAC | V1 69 % | designed entry patches (controller-removed warning, scroll, row count) ran but reached no new outcome; the warning path faults in the ROM's string formatter on these captures |
| the other 45 V1 rows | V1 | not attempted this batch: large render / results / HUD / audio functions (func_8009F058, func_800C813C, func_800D7634, func_800E56F8, func_800F1210, ...) whose missing outcomes need race / menu states no dump holds |
| func_800E7DD0 | VACUOUS | the oracle's static check sees a non-stack store, so the return-value rule does not apply (as docs/100) |
| func_800C8918, func_800CBF2C, func_800CC50C | UNTESTED | no valid line: func_800C8918's 48 lines are all REF-invalid (it waits on the manager), func_800CBF2C has no line (heap / menu-table callee chain), func_800CC50C is not in the loop registry |

## 6. Coverage

`tools/coverage/data/evidence.tsv`: the 36 scope rows refreshed from `report.py --tsv` over the gate build
(row-level merge; the rest of the snapshot is untouched because the gate build has no musyx / frontend suites).
`lane_evidence.py` reads sec. 2 of this file (fe10 lane, `reachmap.py` LANE_OF). Then
`python3 tools/coverage/reachmap.py report`: live 1664, **done 1059 -> 1096** (+37: V3 848 -> 883 with 16 HWONLY
excluded, NOMUT 112 -> 113, NOOUT 2 -> 3), VACUOUS 38, gaps (entered, not done) 431, thin V3 137.

## 7. Files

New: `docs/110-lane-unattributed.md`, `tools/plan/inventory/attribution.tsv`, `tools/plan/inventory/
apply_attribution.py`, `gamecore/ported/test/cases_gate_lane15u.txt`, `gamecore/wave2/{world,loop}/test/
cases_gate_harvest_lane15u.txt`, `gamecore/frontend/fe10_ptu.c`, `gamecore/frontend/test/{fe10_t_ptu.inc,
fe10_w_ptu.inc,gen_cases_fe10_ptu.py}`. Changed: `tools/plan/inventory/{build_inventory.py,functions.csv}`,
`tools/port/data/{hwonly.tsv,noout.tsv,argmaps.txt}`, `tools/port/data/mutation/{wave1,wave2-world,wave2-loop}.json`,
`gamecore/ported/test/ipa_maps.txt`, `gamecore/wave2/loop/test/ipa_maps.txt`, `gamecore/frontend/test/
{fe10_targets.inc,gen_cases_fe10.py}`, `gamecore/ported/hand/playthru_adapters.{c,mk}`,
`tools/coverage/{lane_evidence.py,reachmap.py}`, `tools/coverage/data/*` (regenerated).
