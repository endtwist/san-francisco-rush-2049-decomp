# game/frontend — STATUS

**Superseded on the boot path (docs/072 sec. 11, 2026-11-09).** The game now boots from its own
decompiled main loop (`game/boot`); there the players screen (0x8039842C and its callees) and
SELECT MODE (0x80399D10, 0x803998C0, 0x803993EC, 0x80399394) run as oracle-validated pp-style hand
ports (`game/boot/boot_players.c`, `boot_mode.c`). The T1 / T3 code below (mirror API `fe_*`,
register-level `fe_t3_gen.c`) is not used by the boot run; it stays as a reading aid and for the
app's old front-end path until that is retired. Each further screen is replaced the same way as the
boot run reaches it (docs/072 sec. 5).

Findings doc: `docs/042-frontend-screens.md`. Run `./test.sh` (from any cwd): 179
differential scenarios vs the ROM's own code + the app-API navigation demo + pixel
checks. Last run (2026-11-07): all pass, ~15 s.

Test guards added after the doc-051 review:
- `.unlike = "<idle scenario>"`: an input scenario FAILS if the ROM code's result
  (call log + bytes it wrote + step count) is identical to its idle scenario, i.e. if
  the input took no new path (this is what caught `t3_players_a` / `t3_car_a`).
- `.emu = {...}` on flows: the distinct states on RENDERED frames (0x800FD464 v0 == 1)
  must equal the emulator trace `fixtures/nav_trace.log`. Frame return values are
  compared ROM vs port as well.
- `fe_nav_demo.c` reads its expected sequence from `nav_trace.log` at run time.
- Partial callee model for 0x800CCEFC (only its no-side-effect early return; any other
  path FAILS the scenario as "unmodelled").

Tiers: **T1** = hand port (readable C). **T3** = 1:1 mechanical translation by
`tools/frontend/mips2c_fe.py` (`fe_t3_gen.c`, register-level C; runs ROM semantics, NOT
hand-decompiled). "Validated" = a differential scenario on a real emulator RDRAM dump
produced identical external calls (callee + argument registers) and identical 8 MB RDRAM
afterwards. Only the paths a scenario executed are validated: the coverage column is
the share of the function's ROM instructions those scenarios executed. Many scenarios
poke SYNTHETIC values (inputs, cursor rows, flags) into the real dump: the ROM code is
still the oracle, but callees outside the exec set are modelled, so such a path is
"ROM-vs-C equivalent under the model", not "matches the emulator". Paths compared with
the emulator itself are only the four `.emu` flows (marked EMU below).

## T1 — hand ports, validated

| function | addr | validation (test/scenarios.inc) | coverage | state |
|---|---|---|---|---|
| set_next_game_state | 0x800B5570 | `next_state` | 100% | done |
| front-end state dispatcher | 0x800FD238 | `dispatch_*` (all 17 state bits + none + multi) | 100% | done |
| mode item_active | 0x80399394 | `mode_item_active_*` | 100% | done |
| SELECT MODE handler | 0x80399D10 | `mode_input_*` (22 scenarios), flows | 94% | done (19 instrs = an unreached duplicate exit path) |
| SELECT MODE draw | 0x803A6B50 | `mode_draw_*` + pixel check (5/5 strings at the emulator's columns, +/-2 px) | 99% | done |
| mtx3_mul_vec | 0x800A61B0 | `ui_mtx3_*` incl. float rounding-order probe | 100% | done |
| title_pos_calc | 0x800A6244 | inside every draw scenario | 88% | done (s16 overflow clamp branches not reached) |
| main-menu item_active | 0x8038F744 | `main_item_active_*` | 100% | done |
| MAIN MENU draw | 0x803ADDA8 | `main_draw_*` + pixel check (8/8 strings) | 99% | done |

## T3 — mechanical translations, validated on the paths covered

| function | addr | role | validation | coverage |
|---|---|---|---|---|
| fe frame function | 0x800FD464 | per-frame: state change + dispatch; v0 = rendered | `flow_*` (EMU) | 72% |
| game-state change | 0x800CA3B4 | next->current + enter actions | `flow_*` (EMU) | 60% |
| race-state handler | 0x800FBF88 | states 0x40000..0x2000000 (race load/run) | `race_*` (36 synthetic: state/mode/flag pokes on the car dump, all callees modelled) + `flow_mode_track_car_race` (EMU: 0x40000 entry only) | 93% |
| attract/title (state 8) | 0x800FD024 | START -> state 4 | `flow_title_press` | 48% |
| state 4 handler | 0x8038F454 | -> main menu | `t3_state4_*` | 80% |
| MAIN MENU handler | 0x80390418 | state 0x10 | `t3_main_input_*`, `flow_main_players_mode` (EMU) | 47% |
| players handler | 0x8039842C | state 0x20 | `t3_players_*` (43, synthetic inputs/cursor/sub-state), `flow_players_a` (EMU 0x20->0x40), `flow_main_players_mode` (EMU) | 70% |
| players subs | 0x80394564 / 0x80394834 / 0x803949CC / 0x80394B00 / 0x80394DD8 / 0x80395E24 / 0x80396F44 / 0x80396FA0 / 0x80397FFC / 0x803968C0 | per-player sub-states (0x80396FA0 = sub-state 0: A/confirm/B/L/R/U/D for cursor rows 0..13) | same | 90 / 35 / 99 / 56 / 77 / 69 / 78 / 60 / 68 / 32% |
| mode 3D pill animation | 0x803993EC | | `t3_mode_anim` | 80% |
| mode screen setup | 0x803998C0 | | `t3_mode_setup` | 80% |
| SELECT TRACK handler | 0x8038E5DC | state 0x80 | `t3_track_*`, flows | 22% |
| car-select handler | 0x803A1EAC | state 0x100 | `t3_car_*` (A/B/held U/D/L/R on per-player input), flow (EMU) | 35% |
| MAIN MENU screen draw | 0x803AE1C0 | element callback | `t3_draw_main_screen` + pixel check 8/8 | 20% |
| players screen draw | 0x803A9EEC (+0x803A7B58) | element callback | `t3_draw_players_screen` (pixel 5/6, informational) | 24% (66%) |
| SELECT TRACK draw | 0x803AECE4 | element callback | `t3_draw_track_screen` | 48% |
| car-select draws | 0x803A4340 / 0x803A44FC | stat labels / option rows | `t3_draw_car_screen_*` | 96 / 44% |
| text width | 0x800B3FA4 | | `t3_text_width_*` | 79% |
| font metrics select | 0x800B3D18 | | text scenarios | 89% |
| text_center_x | 0x800B71A0 | | `t3_text_center_title` | 100% |
| line_height | 0x800B3F50 | | `t3_line_height` | 100% |
| font_height2 | 0x800B3F00 | | `t3_font_height2` | 100% |
| set_font_size | 0x800B42F0 | | real-metrics draws | 100% |
| font select | 0x800B4200 | | real-metrics draws | 57% |
| asset lookup | 0x80097694 | | real-metrics draws | 65% |

## Translated, NOT validated (compiled only)

All other ovl1 functions in `fe_t3_gen.c` (193 ovl1 functions were translated; 64 of them, the dead ones of docs/083, were removed in docs/141; the ones
above are the only validated ones). Explicitly unvalidated although present in exec lists:
0x80396EE8, 0x803A87D4, 0x803A8B74, 0x803A9088, 0x800B41C0 (0% executed) and 0x80395E8C
(sub-state 4, 4% executed: effectively unvalidated). 0x803949CC, 0x80394DD8 and 0x803968C0
gained coverage this session but were NOT added to the app allowlist (`fe_frontend.c`,
unchanged), so the app still treats them, and 0x800CCEFC, as stubs; consequently the
APP's players screen does not advance on A (the harness flows do, with the 0x800CCEFC
partial model).

## Stubs (loud, `STUB:` on stderr once) in the app path

Everything outside the allowlist: 3D objects/models (0x8008xxxx, 0x800B24EC, ...), sound
(0x80092360 + wrappers), screen setup/teardown (0x8038DFEC, 0x803A0FD8, 0x803A0498, ...),
DL building of text (0x800B71D4 is a platform service -> FeUiCmd), UI frame driver's
sprite-element path, progression (0x800F7644), boot. See docs/042 "Open items".

## Boot-path ports (frontend batch, docs/072)

The playable boot (`game/boot`) does not use `fe_t3_gen.c`. Overlay functions it
reaches are re-ported as real C in the pp runtime, oracle-validated against the ROM
(`game/boot/test.sh`): main menu set-up 0x8038FFD8, update 0x8038F79C, UI callback
0x803AE1C0, text layer 0x803ADDA8 (supersedes the T3 / T1 code here for the boot path),
title_pos_calc 0x800A6244 (supersedes `fe_title_pos_calc_800A6244` for the boot path).
Next in reach order: the players handler 0x8039842C and its statics (docs/072 sec. 5).
