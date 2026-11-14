# 105 — Batch 14 item 3: the post-race functions real play reaches (high-score entry, stunt / battle results, circuit draw, message box, rumble page, bcopy / bcmp)

This item ports and validates the functions that the playthrough gate (`tools/playable/playthru_gate.sh`, docs/095)
reached with no C version, so those gate rows run without stubs: docs/095 sec. 2.3 plus voice_stop (audio lane,
docs/098), which the gate hit at every race end. The 35 lane A drafts (fe10_ptrec / ptpg / ptcir / ptpak) were being
validated in parallel by another agent and are not touched here, except that the body of their missing
`fe_cir_draw` 0x803A5948 is now in its own file.

Method (docs/095 sec. 2, docs/080): each function was hand-ported 1:1 from the disassembly (dumps/b13a/dis/ADDR.s,
`tools/playable/mdis.py`), keeping every ROM store and call in ROM order and reading every value from the mirror, so
no ROM data is compiled in. The fe10 oracle (`gamecore/frontend/test_fe10.sh`, which loads
`gamecore/ported/test/ipa_maps.txt`; register maps for the IPA callees are on each target line) runs the ROM
function in mipsi and the C port on the same state. Base states are the real emulator entry captures in
`dumps/b13a/emu/<session>/cap` (cov10 sessions from power-on with pad input only), linked as
`dumps/b13a/ptend/caps/<session>_f<ADDR>_<k>`, with designed perturbations on top. Mutation is
`mutate_fe10.py --per 60 --seed 7`, per function plus its helpers. Every differential was identical on the first
run, so no port bugs were found.

## 1. What was done

| Function | Where | Registered |
|---|---|---|
| 0x800B438C, 0x80104704, 0x80102448, 0x80101904 | `gamecore/frontend/fe10_ptend.c` | `fe10_ptend_entries` (origin 'h') |
| 0x8010BC84 | `gamecore/frontend/fe10_ptrum.c` | `fe10_ptrum_entries` ('h') |
| 0x803A5948 | `gamecore/frontend/fe10_ptcird.c` (defines the `fe_cir_draw` that fe10_ptcir.c only declares; its `#ifdef FE_CIR_DRAW_PORTED` entry stays off, so the address is registered once) | `fe10_ptcird_entries` (ovl1, 'A') |
| bcopy 0x8000D2B0, bcmp 0x8000F8D0 | host shims, `gamecore/ported/shims/shims.c` (class 'a'), with direct suites in `shim_oracle.c` | the shim table |
| 0x8000D2A0 (`bzero_alt`, really `__osSpGetStatus`) | hardware shim (class 'h'), `shims.c` | the shim table |

All three hand lists are in `hand_playthru_register()` (`gamecore/ported/hand/playthru_adapters.c`), and the sources
are in `playthru_adapters.mk`. The oracle files are `gamecore/frontend/test/fe10_{w,t}_pt{end,rum,cird}.inc` and
`gen_cases_fe10_pt{end,rum,cird}.py`, listed in `fe10_targets.inc` and `gen_cases_fe10.py`.

## 2. Per function

Branch outcomes are counted on the ROM code under the oracle. "Infeasible" outcomes are explained per row; where
the ROM's own constants prove them, they are HWONLY rows (`tools/port/data/hwonly.tsv`).

| function | addr | what it does | cases (identical/total) | dumps | branch outcomes | mutation | level |
|---|---|---|---|---|---|---|---|
| `voice_stop` | 0x800B438C | Inventory name only. It sizes the message box behind the pause and controller messages: "CONTROLLER %d %s" when s8 0x80117350 is set, else the pause-state text (states 7 / 8), nothing (state 6), or "<player> <text>". It creates the box 0x8011734C with 0x800B3B4C once, then moves it with 0x800B39BC to the text width ± 8 around s16 0x80117280 / 0x80117282, or hides it when the width is 0. | 43/43, 0 invalid | 8 captures from 4 sessions (circuit, stunt, battle2p, rumble; the rumble ones have the box already made) | 14/14 = 100 % | 56/60 = 93.3 % | V3 |
| `func_80104704` | 0x80104704 | High-score ENTER YOUR NAME draw. IPA: player in s5. Draws the title, the name typed so far (0x80143A50 + 13 p), the 54-character grid of *0x80117420 (rows of 9, cursor s16 0x80144010 [p] in colour 0x16), and SPC / DEL / END (cursor -3 / -2 / -1), every text centred, at the layout of s16 0x80151AD0. Its tail 0x80104A58 is the inventory's `highscore_entry_anim`; that address is not a function entry (wave2/world STATUS.md), and this port and its evidence cover it. | 50/50, 0 invalid | 19 captures from 3 sessions (race1p, ghost, circuit) | 14/18 = 77.8 % raw; 14/14 = 100 % with 4 HWONLY outcomes (IDO's divide-by-zero / overflow checks on `% 9`; divisor constant 9, `trap-break/const`, `trap-ovf/const`, `arm`) | 59/60 = 98.3 % | V3 (4 HWONLY excluded) |
| `func_80102448` | 0x80102448 | Stunt results table: 13 rows by (players + 1) columns. Pass 1 draws a box per cell, tinted by the player column, with a separator above row 3. Pass 2 draws the names, the labels (POINTS, BEST STUNT, then the stunt names from the string table), and "%d" of the per-player stunt counters (0x78-byte records from 0x80152038). Each cell is drawn under the text lock. | 19/19, 0 invalid | 4 captures (stunt) | 57/60 = 95.0 % (3 infeasible: the rounding fix-up of signed `/ 2` on (players + 1) * 60, which is positive whenever the loop runs) | 59/60 = 98.3 % | V3 |
| `func_80101904` | 0x80101904 | 2P battle results table: (s8 0x80152744 + 1) rows by 3 columns. Boxes are tinted by team. Name rows are DRONE when the row's player is ≥ the player count. The score is s8 0x80152BBB [car]. The kill column is the sum of \|s8 0x80149428 [4k + p]\| over the players. | 44/44, 0 invalid | 2 captures (battle2p) | 52/54 = 96.3 % (2 infeasible: `s4 == 2` tests in row 0 / the data columns, where the column count is the constant 3) | 54/59 = 91.5 % (1 equivalent) | V3 |
| `func_8010BC84` | 0x8010BC84 | Pause menu RUMBLE PAK page: the blit's draw callback. It hides or shows the blit by the pause state (0x80094EC8 when that changes). It shows "no pak" when any player's pak record has s8 +6 == 0, then each player's name and pak status (texts +0x2A8 / +0x2AC) at the per-player layout 0x80117100. Returns 1. | 63/63, 0 invalid | 4 captures (rumble) | 20/20 = 100 % | 59/60 = 98.3 % | V3 |
| `fe_cir_draw` | 0x803A5948 | CIRCUIT select draw callback (ovl1). Draws the title, then one of: the name-entry keyboard (s8 0x803B3414), the YES / NO box (s8 0x803B3418), or the 4 circuit rows (highlight and alpha, race count, circuit kind) plus one of the messages (circuit complete, points needed, kind info pages, none), sizing the message box from the line widths. Returns 1. | 138/138, 0 invalid | 3 captures (circuit). Capture 0 is left out: another thread holds the text lock there, so the ROM's osRecvMesg would block (eret, INVALID) | 93/94 = 98.9 % (1 infeasible: `bgez` on a `lbu` alpha before its float conversion) | 56/60 = 93.3 % | V3 |
| `bcopy` | 0x8000D2B0 | Shim. Direction by the ROM's signed address compares, then a byte copy; this leaves the same bytes as the ROM's byte, halfword and word paths. Returns dst; a negative length faults (the ROM's loop runs off memory). | 400/400 direct differentials (every length 0..40 plus random ones, every alignment pair, dst below / inside / at the end of / equal to src, overlapping and disjoint), ROM wrote RAM in 317 | race_t1 | SHIM (tested against the ROM, nothing to mutate) | – | SHIM → NOMUT |
| `bcmp` | 0x8000F8D0 | Shim. Returns 0 when the first n bytes are equal or n ≤ 0, else 1. | 400/400 direct (equal ranges and one byte changed at the first / last / random position, negative lengths) | race_t1 | SHIM | – | SHIM → NOMUT |
| `__osSpGetStatus` (inventory `bzero_alt`) | 0x8000D2A0 | Reads SP_STATUS_REG. Its only caller, osSpTaskYielded 0x80007730, is replaced by `boot_os.c`. The shim returns SP_STATUS_HALT (1, never YIELDED or TASKDONE), matching the host osSpTaskYielded. | 8/8 RDRAM-neutral runs of the ROM routine (`suite_hw_neutral`) | race_t1 | hardware | – | SHIM → NOMUT |
| `highscore_entry_anim` | 0x80104A58 | Not a function: the tail of 0x80104704 (`b` from 0x80104A48). Its instructions are under the 0x80104704 target above. | (0x80104704) | | (0x80104704) | (0x80104704) | V3 (0x80104704) |

The level column of this table is read by `tools/coverage/lane_evidence.py` (`docs/105` sec. 2; `reachmap.py`
attributes `docs/105` to the fe10 lane).

What the designed cases test, beyond the captures:
- **0x800B438C:** pause states 0..10, the controller flag, controllers 0 / 1 / 3 with their name records, the box
  already made, positions at the s16 limits, and string widths stubbed (both sides) to odd, negative and huge
  values. The negative ones take the `w / 2` fix-up.
- **0x80104704:** cursor positions -4..0x7FFF (every key, row wrap and the three special keys), players 0..3 ×
  layouts 0..2, extreme positions, and a typed name. The captures show an empty name; the first mutation run
  (51/60) showed that the empty name hid the name line.
- **0x80102448:** players -2..6 (players 5 / 6 need two extra colour-table words), and counter values at the
  32-bit and 16-bit limits.
- **0x80101904:** rows -1..6, teams 0..3 (tint) and others (no tint, with no players so that no team colour is
  indexed), each row-player / player-count pair, kill counts with negative bytes, and distinct per-row players,
  cars and scores. The second mutation round was run after these were added.
- **0x8010BC84:** pause states × the hidden byte, players -1..4 × six pak patterns, layout extremes, and line
  heights stubbed to odd / negative / 0.
- **0x803A5948:** models not built; the name entry with both flags, every cursor class and END, typed text, no
  box; YES / NO with each choice; each row's highlight at and around the three float limits; alpha 0 / 1 / 0x80 /
  0xFF; race count vs progress; kinds 0..3; scale 0 / 1 / 2.5 / -3; points needed for kinds × unlock flag × need
  4 / 5 / 9; circuit complete; kind info with and without 0x803B3424; page 1 (0x803A5658 stubbed on both sides,
  since it waits on the text lock); no message; widths stubbed to 5 / 13 / 14 / 200 / -16 (the unsigned compare).

Mutation survivors are the shadow-stack offsets (`fp + 0x114`, `fp + 0x158`), the osRecvMesg block flag (the
queue holds a message in every state), the copy limit 0x3C (names are shorter), and `0x14 → 0x15` in a width
that is halved.

## 3. Gate changes and remaining items

- **battle2p script:** the scripted `waitstate 2000000 600` after the fight timed out in the reference emulator
  session itself (`dumps/b13a/emu/battle2p/trace.log`: "TIMEOUT line 195: waitstate 2000000 600"). The scripted
  fight never ends the battle, and the session quits through the pause menu. The gate copy now waits the same
  600 fields with a plain `wait`. The timeline is unchanged, and the script no longer claims a screen that never
  comes. The battle results drawer 0x80101904 runs on that QUIT path; the batch 14 item 2 run had it as a stub
  there.
- **circuit:** still blocked by the unregistered draft 0x8039C140 (the other agent's validation). Experiment only,
  not committed: with `fe10_ptcir_entries` registered, the circuit row plays to its end with 0 wait timeouts.
  Its only stub is then 0x8039B120 (`unl_circuit_progress`), which was not in the 47 and is not in this item.
- **totals:** blocked by the draft 0x80394058 (RECORDS, the other agent's validation).
- The callers of the four ovl1 IPA helpers 0x8039B908 / 0x8039B988 / 0x8039BA28 / 0x8039BAE0 and of 0x803A5658
  in `fe_cir_draw` are the kind-info and circuit-complete messages, which no recorded session reached; the helpers
  have no port yet (never entered, count 0). Production would hit them as stubs if play reached those messages.

## 4. Playthrough table

`GC_BUILD_DIR=/tmp/b14p-gate2 bash tools/playable/playthru_gate.sh --resources /tmp/verify13/pt/resources` (final tree):

| script | verdict | stubs | final | waits | end | stub list |
|---|---|---|---|---|---|---|
| battle2p | PASS | 0 | 0x00000010 | 0 | yes | – |
| circuit | FAIL | 1 | 0x00004000 | 4 | yes | 0x8039C140 (draft, other agent) |
| ghost | PASS | 0 | 0x00800000 | 0 | yes | – |
| race_end | PASS | 0 | 0x00000010 | 0 | yes | – |
| stunt | PASS | 0 | 0x00800000 | 0 | yes | – |
| totals | FAIL | 1 | 0x00002000 | 0 | yes | 0x80394058 (draft, other agent) |

That is 4 of 6 PASS; batch 14 item 2 had 1 of 6. The two FAILs are only the drafts under validation elsewhere.

Other checks on this tree:
- `gamecore/frontend/test_fe10.sh`: PASS, 70 targets VALIDATED (the 6 new ones included).
- `gamecore/ported/shims/test.sh`: shim oracle 39 PASS / 0 FAIL, with bcopy, bcmp and __osSpGetStatus as above.
- `tools/playable/run --modes`: PASS, 0 stubs in every mode.

**Coverage** (`tools/coverage/reachmap.py report`, committed snapshot): live 1664, done **1049 → 1059**. That is
V3 841 → 848 (14 HWONLY excluded; the 7 rows of sec. 2, with 0x80104A58 as the tail of 0x80104704) and NOMUT
109 → 112 (bcopy, bcmp, 0x8000D2A0 as shims). voice_stop was UNTESTED: its old wave2/musyx draft computed an
unrelated audio mix and stays out of production (merge.py drops UNTESTED rows), and the hand port is searched first.

## 5. Re-run

```
# oracle + coverage (fe10 suite; or only these targets: oracle_fe10 CASES -f end_msg,end_hs,end_stunt,end_battle,rum_draw,cird_draw)
GC_BUILD_DIR=/tmp/b14p-fe10 bash gamecore/frontend/test_fe10.sh
# mutation, per function (ORACLE / CASES from the run above, $GC_BUILD_DIR/fe10-test/)
python3 gamecore/frontend/test/mutate_fe10.py ORACLE CASES --file gamecore/frontend/fe10_ptend.c --targets end_msg --funcs lock,width,msg_box_draw --per 60 --seed 7
python3 gamecore/frontend/test/mutate_fe10.py ORACLE CASES --file gamecore/frontend/fe10_ptend.c --targets end_hs --funcs lock,width,colour,text,hs_rec,hs_text,hs_key,hs_entry_draw --per 60 --seed 7
python3 gamecore/frontend/test/mutate_fe10.py ORACLE CASES --file gamecore/frontend/fe10_ptend.c --targets end_stunt --funcs lock,bgbox,colour,text,box4,tint4,stunt_results_draw --per 60 --seed 7
python3 gamecore/frontend/test/mutate_fe10.py ORACLE CASES --file gamecore/frontend/fe10_ptend.c --targets end_battle --funcs lock,bgbox,colour,text,box4,tint4,battle_results_draw --per 60 --seed 7
python3 gamecore/frontend/test/mutate_fe10.py ORACLE CASES --file gamecore/frontend/fe10_ptrum.c --targets rum_draw --funcs lock,centre,line_h,pause_rumble_draw --per 60 --seed 7
python3 gamecore/frontend/test/mutate_fe10.py ORACLE CASES --file gamecore/frontend/fe10_ptcird.c --targets cird_draw --funcs font,colour,text_at,centre_x,width,line_h,mode,txt,str_tab,max_w,project,list_x,msg_line,box_at,msg_box,fe_cir_draw --per 60 --seed 7
# shims (bcopy / bcmp / __osSpGetStatus)
GC_BUILD_DIR=/tmp/b14p-shim M64CTL=dumps/m64ctl bash gamecore/ported/shims/test.sh
# gates
GC_BUILD_DIR=/tmp/b14p-gate bash tools/playable/playthru_gate.sh --resources /tmp/verify13/pt/resources
GC_BUILD_DIR=/tmp/b14p-m tools/playable/run --modes
```
The base-state links are made by linking `dumps/b13a/emu/<session>/cap/f<ADDR>_<k>.{bin.gz,regs}` to
`dumps/b13a/ptend/caps/<session>_f<ADDR>_<k>.*` for 0x80104704, 0x80102448, 0x80101904, 0x803A5948 and 0x8010BC84
(scratch, untracked).
