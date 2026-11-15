# 112 — batch 15, lane G2 (gameplay evidence, second half): render

Scope at the start: live, not-done functions (`levels.tsv` class V1 / V2 / UNTESTED / VACUOUS / UNPORTED, not in
`dead.tsv`) whose `functions.csv` subsystem is render, objects, ai, track, camera, effects or multiplayer: **85**.
Mid-batch scope change (coordinator, owner wants 4 gameplay lanes): this lane keeps **render** only (23 functions);
objects, ai, track, camera, effects and multiplayer (62) go to lane G4 (sec. 6).

Method: as docs/107 / docs/109. Real dumps and entry captures plus small recorded perturbations applied to BOTH the
ROM reference and the port; the ROM code runs in mipsi and is the truth. Generators (gitignored copies of lane G's
tools, repointed to this worktree): `.build/g2/brgen.py` (wave 1, branch-directed), `.build/g2/brgen_w2.py` (new: the
same for a wave-2 batch's evidence oracle), `.build/g2/killgen.py` / `killgen_w2.py` (mutation-directed). Every kept
line is a ROM run on a real dump with one or two recorded word edits that the port agrees with.

## 1. Result

| | before (batch 14 snapshot, b3b8adb) | after |
|---|---|---|
| render scope (23) done | 0 | **16 V3** (3 with HWONLY outcomes excluded) |
| render scope not done | 23 | 7 = V2 3, V1 3, UNPORTED 1 (draw_ui_element: ported on lane G's branch, not redone) |
| live inventory done (`reachmap.py report`) | 1305 | **1323** (V3 1060 [44 HWONLY excluded]); +16 from this lane, +2 audio_start and func_800B0A88 V2 -> V3 (already-committed lane A equivalent rows picked up by the rebuilt wave-1 evidence; func_800CCB40 V1 -> V2 the same way, its docs/108 range-guard row) |
| oracles (`/tmp/b15G2-g2`: ported, wave2/world, wave2/loop) | | all PASS, 0 FAIL; wave2/world 46/46 PASS |

Moves in the scope: V1 -> V3 9 (func_80087110, buffer_swap, display_list_traverse, func_8009F058, dispatch_handler,
display_enable, high_scores_display, time_result_display, game_results_render), V2 -> V3 6 (func_80087804,
func_8008A38C, func_8008A3E4, func_8008A46C, model_bounds_calc, matrix_scale_apply), VACUOUS -> V3 1 (draw_text),
V1 -> V2 3 (func_800A5A40, func_800D63EC, display_list_flush), V1 stays 3 (render_display_list,
Input_ProcessGameplayPad, render_helper). draw_ui_element 0x800C7110 (UNPORTED) was already ported and tested on
lane G's branch (worktree-agent-acb54491ca6450e72, world override + designed lines): not redone here.

Per function (before = batch 14 `levels.tsv` / `evidence.tsv`; after = this lane's `/tmp/b15G2-g2` build folded in with
`reachmap.py evidence --parts wave1,wave2/world,wave2/loop`; kill = killed / counted of the `--per 8` sample after
reviewed equivalents):

| function | addr | part | before | branch / kill before | after | branch outcomes after (HWONLY excl.) | contexts | kill after |
|---|---|---|---|---|---|---|---|---|
| func_80087110 | 0x80087110 | world | V1 | 40 % of 20 / 1/2 | **V3** | 100 % of 20 | 6 | 2/2 |
| buffer_swap | 0x800924F4 | world | V1 | 17 % of 30 / 1/7 | **V3** | 90 % of 30 | 12 | 4/4 |
| display_list_traverse | 0x800963E8 | wave1 | V1 | 38 % of 16 / 6/6 | **V3** | 97 % of 16 | 2 | 6/7 |
| render_display_list | 0x80099BFC | wave1 | V1 | 65 % of 97 / 1/1 | **V1** | 66 % of 97 (36 HWONLY) | 38 | 1/1 |
| func_8009F058 | 0x8009F058 | loop | V1 | 55 % of 66 / 2/4 | **V3** | 90 % of 66 (7 HWONLY) | 12 | 5/6 |
| Input_ProcessGameplayPad | 0x800A04C4 | wave1 | V1 | 50 % of 57 / 4/5 | **V1** | 62 % of 57 (9 HWONLY) | 16 | 4/5 |
| func_800A5A40 | 0x800A5A40 | loop | V1 | 50 % of 2 / 1/2 | **V2** | 100 % of 2 | 20 | 1/2 |
| render_helper | 0x800B65B4 | wave1 | V1 | 50 % of 4 / 1/1 | **V1** | 57 % of 4 (1 HWONLY) | 40 | 1/1 |
| dispatch_handler | 0x800B74A0 | wave1 | V1 | 41 % of 23 / 4/6 | **V3** | 100 % of 23 (21 HWONLY) | 21 | 5/5 |
| display_enable | 0x800C8FA4 | world | V1 | 60 % of 5 / - | **V3** | 100 % of 5 | 14 | 1/1 |
| high_scores_display | 0x800D5C90 | wave1 | V1 | 50 % of 6 / 8/8 | **V3** | 100 % of 6 | 30 | 8/8 |
| func_800D63EC | 0x800D63EC | loop | V1 | 50 % of 1 / 3/6 | **V2** | 100 % of 1 | 16 | 3/6 |
| time_result_display | 0x800DA174 | world | V1 | 38 % of 4 / 7/7 | **V3** | 100 % of 4 | 20 | 8/8 |
| display_list_flush | 0x800FB2C8 | world | V1 | 49 % of 35 / 4/8 | **V2** | 90 % of 35 | 5 | 6/8 |
| game_results_render | 0x800FF298 | world | V1 | 3 % of 15 / 1/1 | **V3** | 100 % of 15 (1 HWONLY) | 7 | 6/6 |
| func_80087804 | 0x80087804 | wave1 | V2 | 91 % of 11 / 5/7 | **V3** | 100 % of 11 | 38 | 7/7 |
| func_8008A38C | 0x8008A38C | wave1 | V2 | 100 % of 1 / 3/6 | **V3** | 100 % of 1 | 5 | 6/6 |
| func_8008A3E4 | 0x8008A3E4 | wave1 | V2 | 100 % of 4 / 2/6 | **V3** | 100 % of 4 | 24 | 2/2 |
| func_8008A46C | 0x8008A46C | wave1 | V2 | 92 % of 6 / 2/5 | **V3** | 92 % of 6 | 3 | 2/2 |
| model_bounds_calc | 0x8008B26C | wave1 | V2 | 100 % of 1 / 4/6 | **V3** | 100 % of 1 | 40 | 5/6 |
| matrix_scale_apply | 0x8008D8D8 | wave1 | V2 | 100 % of 2 / 5/7 | **V3** | 100 % of 2 | 40 | 6/7 |
| draw_text | 0x800C734C | wave1 | VACUOUS | 31 % of 13 / - | **V3** | 85 % of 13 | 2 | 6/7 |


## 2. Port bug fixed

**wave2/world `buffer_swap` 0x800924F4** (the car shield / hulk visual animation; generated candidate
`gamecore/wave2/world/gen/buffer_swap.c`). Before `entity_spawn_init` 0x8008EA10 the candidate tested
`s16 0x8015A108 == 1`. The ROM reads `lui t7, 0x8015; lh t7, -0x5EF8(t7)` at 0x80092A1C / 0x80092A20, i.e. **s16
0x8014A108, the number of players**. Effect in the shipped game: in a one-player race the spawn effect of the
shield visual (0x8008EA10 with mode 6 / 7) never ran, and with 0x8015A108 == 1 it ran in multi-player races.
Fix: `gamecore/wave2/world/overrides/buffer_swap.c` (the generated body with that one address corrected; overrides win
over gen in the world Makefile and in production). Found by a designed state: every capture of buffer_swap had op 0
(the early-return path); with op 1, model state != 0 and shield flag clear (the flag-0x10 block runs) the ROM called
0x8008EA10 and the candidate did not (4 FAIL lines, the diff a whole allocated entity; isolated by replacing each
callee with `jr ra` on both sides: only stubbing 0x8008EA10 made them agree). All 21 buffer_swap lines agree after
the fix; wave2/world gate PASS.

A suspected argument bug in a G4 function (track_collision_setup) is in sec. 6.

## 3. Method notes and files

| file | what |
|---|---|
| `gamecore/ported/test/cases_gate_b15g2.txt` | wave-1 render lines: brgen / killgen lines, designed lines (func_8008A38C, model_bounds_calc, matrix_scale_apply, func_80087804, draw_text, display_list_traverse, high_scores_display, dispatch_handler); globbed by gather_cases.py |
| `gamecore/wave2/world/test/cases_gate_harvest_b15g2d.txt`, `..._b15g2k.txt` | wave2/world designed lines (game_results_render, time_result_display, display_enable, func_80087110, display_list_flush, buffer_swap) and brgen lines; picked up by w2_evidence.sh |
| `gamecore/wave2/loop/test/cases_gate_harvest_b15g2d.txt`, `..._b15g2k.txt` | wave2/loop designed lines (func_800A5A40, func_800D63EC, func_8009F058) and brgen lines |
| `gamecore/wave2/world/overrides/buffer_swap.c` | the fix (sec. 2) |
| `tools/port/data/hwonly.tsv` | +28 `written` rows, approved classes only (sec. 4) |
| `tools/port/data/mutation/equivalent_manual.tsv` | +9 reviewed-equivalent survivors (sec. 4) |
| `tools/port/data/mutation/wave1.json`, `wave2-world.json`, `wave2-loop.json` | mutation archive of the render functions re-measured (`mutgate.py` / `mutgate_w2.py --per 8`) |
| `gamecore/frontend/test/gen_cases_fe10_ptrec.py` | the two G4 drafts' lines (sec. 5) |

Techniques that made the designed states possible (all applied identically to the ROM run and the port):
- a ROM callee replaced by a 2-word routine poked into its code, `jr ra; addiu v0, zero, K` (the race loader
  0x800BB9B0 -> "loaded", the text-width callee 0x800B3FA4 -> a negative width) or `jr ra; move v0, zero` for
  osRecvMesg / osJamMesg (a queue that would block in mipsi);
- structures built in free scratch RDRAM 0x807F3000..0x807F7FFF: a save-slot chain for draw_text, a display list for
  display_list_traverse, a text-box handle with its five record pointers for time_result_display, strings for the
  upper-casing loop of game_results_render;
- the cov2 "dl_*" variant expressed as a patch (`w:80149438:80700000`, the display-list pointer) so a bare fixture
  can be used without the build-generated variant dump;
- `regs=` on capture lines to set the arguments the captures never had (op 1 for buffer_swap, view 0 for
  func_8009F058, the 513 boundary of func_80087804, blend mode 22 for dispatch_handler).

Generated lines (brgen / brgen_w2 / killgen / killgen_w2) were kept only when the ROM ran cleanly, the port agreed and
the line took a not-yet-taken ROM outcome or killed a surviving mutant. brgen's read filter skips words it classes as
invariant, which is why it missed simple flags such as game_results_render's task state 0x801105B4; those were
designed by hand.

## 4. Exclusions and equivalents (approved classes only)

**HWONLY rows (+28, method `written`, each tagged "batch 15 lane G2, docs/112", proof in the row):**

| function | rows | class (owner rule) |
|---|---|---|
| dispatch_handler | 8 | value-range int->float fix-up: `bgez` on a byte loaded with lbu (2026-11-14 (a)) |
| dispatch_handler | 4 + 8 | float->int overflow: the `andi 0x78; beq/beql` flag test's retry arm, and both outcomes of the arm's second test (2026-11-13) |
| dispatch_handler | 1 | 0x800B74C8 taken: a repeated `bnez $v0` reached only on the fallthrough of the same test (as the approved 0x8001FAE4 row) |
| func_8009F058 | 4 | value-range int->float fix-up on the four scissor coordinates loaded with lhu |
| func_8009F058 | 1 | 0x8009F34C: IDO divide overflow check, numerator in [-16648960, 128000] by range, never INT_MIN |
| render_helper | 1 | 0x800B665C taken: `bltz` after a float->u32 conversion entered only when value > 0.0 |
| game_results_render | 1 | 0x800FF538 fallthrough: the row switch inside the 4-trip row loop (constant-count loop bound) |

The int->float / float->int rows were found by `.build/g2/fixup_rows.py` (scan of the ROM bytes for the two IDO
sequences; it skips rows already in the file) and checked against the oracle's uncovered list. render_helper's other
three outcomes (the float->u32 overflow arm 0x800B6608 / 0x800B6634) are rows that lane G's branch already adds
(fpe method, docs/109); they are not duplicated here, so render_helper reaches V3 only after both branches are merged.

**Reviewed-equivalent survivors (+9, `equivalent_manual.tsv`):** func_8008A3E4 x4 and func_8008A46C x3 (clamps: at
the boundary both versions store the same value), dispatch_handler line 31 (u8 -> s8 of colour bytes that the callee
0x800B7360 masks with `andi 0xff` before storing), game_results_render line 48 (a store to a frame slot that is never
read; the mutant writes the same value to unused stack below the frame).

**Proposed, not applied:** draw_text's three remaining outcomes (0x800C7460 / 0x800C747C fallthrough, 0x800C74CC) are
the IDO 4x-unrolled path of the time-shift loop `for (m = 4; m > k; m--)`, which runs at most 4 times; the
"at most 4 trips" class was proposed by docs/107 and is not approved. draw_text is at 85 % without them.

## 5. What stays not done (render), and why

| function | level | why / next step |
|---|---|---|
| render_display_list 0x80099BFC | V1, 66 % (36 HWONLY) | the display-list builder: ~10 inlined gDPLoadTextureBlock expansions, each with a `bgtz` "at least one word" clamp and the IDO divide checks after it. Many remaining outcomes are those divide checks, whose divisor is >= 1 by the clamp just above (trap/guard rows, provable but not yet written: one proof per expansion), the rest need textures narrower than 8 bytes / odd widths in the scene lists. brgen found 1 new outcome in 800 candidates |
| Input_ProcessGameplayPad 0x800A04C4 | V1, 62 % (9 HWONLY) | really the HUD element draw. The uncovered arms are the texture-tiling path (width not a multiple of the TMEM line, `lines < 2`) with siz 0 / 1-2 / 3 and its divide checks; needs designed HUD elements with odd-width textures (element / texture pointers per capture). brgen: 7 lines, 50 -> 62 % |
| render_helper 0x800B65B4 | V1, 57 % (1 HWONLY) | every remaining outcome is the float->u32 overflow arm (0x800B6608 / 0x800B6634); lane G's branch adds those three rows (fpe). With both branches merged: 100 %, kill 1/1 -> V3 (thin) |
| func_800A5A40 0x800A5A40 | V2, 100 % | 1/2: the surviving mutant moves the store of 0 from Bounds.value[1] to value[3], which is overwritten with the height right after; value[1] appears to be 0 already (written by arb_rate_set 0x800A5908 from its constant 0.0 argument) — not proven, so not listed as equivalent |
| func_800D63EC 0x800D63EC | V2, 100 % | 3/6: `+` -> `-` on the packet field addresses of three vector copies; killgen tried 2242 perturbations without a kill (the packet comes from a free list whose neighbouring words the mutant overwrites; not shown to be unobservable) |
| display_list_flush 0x800FB2C8 | V2, 90 % | 6/8: `LBU(pv + 8)` -> `pv - 8` (the argument of music_tempo_set on the restart path) and `n > 0` -> `>= 0` (one pass with no cars) survive the designed lines; killgen_w2 tried 6000 candidates. Either the callee ignores that argument / the extra pass has no effect, or a sharper state is needed |

## 6. Handed to G4

Committed here before the hand-over (commit "WIP 1"), in `gamecore/frontend/test/gen_cases_fe10_ptrec.py` (block
"batch 15 lane G2"), run by the fe10 oracle (`gamecore/frontend/test_fe10.sh`; lane runner `.build/g2/fe10.sh T`):

| function | addr | subsystem | before | fe10 oracle after | mutation (`mutate_fe10.py`, every mutant) | state |
|---|---|---|---|---|---|---|
| MaxPathZeroControls (`maxpath_zero_controls`) | 0x800A2378 | ai | UNPORTED (draft, not registered) | VALIDATED 92/92 (4 invalid), 2/2 outcomes, 99/99 insns | 54/69 = 78.3% -> **69/69 = 100%** | V3-ready draft; still to register in `fe10_ptpak_validated` (playthru_adapters.c) and regenerate evidence |
| mines_object_hit | 0x8010DCFC | ai | UNPORTED (draft, not registered) | VALIDATED 17/17, 5/16 -> **16/16** outcomes, 165/165 insns | **150/164 = 91.5%** | same |

Designs: MaxPathZeroControls on controllers 0..3 (the handle's record byte *(a0)+0x10), the pak-file callee
0x800A1F18 stubbed with designed results (0, 1, 0x7F, 0x80, 0xFF, 0x1234: sign of the s8 return), and replaced by a
10-word recorder routine (poked into its code on both sides) that saves the record's busy / result bytes and the
mode word the caller leaves at sp+4 (kills the "store overwritten later" survivors: the callee does see them).
mines_object_hit on its attract capture (object 0x8014E1D0, a cone, player 3): cone-mines / car-mines cheats,
not-a-cone types, the player record byte 0 / 1 / negative, object kinds 0x153 / 0xED / others, no free explosion
(0x80090284 stubbed to 0). Remaining mines survivors are arguments of the unstubbed stat_lap_split 0x800FEA00 call
and constants of the model_data_load / save_write_data calls.

Harness note: stubbing osRecvMesg / osSendMesg in the fe10 oracle to log their arguments gives false FAILs (the C
side's queue calls do not reach the mipsi stub hook); not used. a1 at maxpath's pak call is a leftover register
(0x8083F6F4 = the osRecvMesg message slot), not an argument: logging it with `/3` gives a false FAIL.

**Suspected port bug (not fixed, track subsystem, for G4):** wave2/vehicle `track_collision_setup` 0x800A21A4
(`gamecore/wave2/vehicle/gen/track_collision_setup.c`) calls 0x800A1F18 as `pp_call_i(..., "ii", node, mode)`, i.e.
node in a0 and mode in a1. The ROM passes the node in **a2** (`or a2, a3, zero` at 0x800A22E4) and the mode in the
caller-frame word **sp+4** (`sw t9, sp, 4` at 0x800A22F0); 0x800A1F18 reads a2 first thing (`bne zero, a2` at
0x800A1F1C, `lw v0, 0(a2)`) and its mode from its sp+0x74. MaxPathZeroControls' draft calls it correctly. No gating
line reaches that call (track_collision_setup 7% outcomes: no context has a modified channel with dirty files), so
the oracle never saw it. Fix: pass a2 (IPA argmap entry `800A1F18=a2` + the sp+4 store, as in maxpath) and add
designed lines (channel +11 = 1, a node list, the callee replaced by a recorder routine).

Also for G4: AdjustSpeed 0x800A2680 and drone_set_catchup 0x800A2990 (ai, UNPORTED in levels.tsv) are already ported
with designed lines on lane G's branch (wave2/vehicle hand ports, docs/109); not redone. The other 58 functions of
those subsystems were not started here. Generators that G4 can reuse: `.build/g2/` in this worktree is gitignored;
the same tools are lane G's `dumps/b15G/{killgen,killgen_w2,brgen}.py` plus `brgen_w2.py` described in sec. 3
(a ~150-line wrapper of killgen_w2's runner around brgen's WANT / greedy cover).

## 7. Gates and re-run

- `sh .build/g2/base.sh /tmp/b15G2-g2 ported,wave2/world,wave2/loop` (= `gamecore/run_all.sh --only ...` with
  W2_EV_JOBS=2 GC_MAX_JOBS=2): ported PASS, wave2/loop PASS, wave2/world PASS (46/46), 0 FAIL.
- fe10 oracle for the two G4 drafts: `bash .build/g2/fe10.sh mines` / `maxpath` (VALIDATED, 0 FAIL).
- Mutation: `GC_BUILD_DIR=/tmp/b15G2-g2 python3 tools/port/mutgate.py --per 8 --names ...` (wave 1, archived to
  `wave1.json`; the build's mutation_gate.json moved aside afterwards), `mutgate_w2.py world|loop --per 8 --names ...`
  (archived; the evidence dir's mutation_gate.json moved aside so report.py reads the merged archive).
- `python3 tools/coverage/reachmap.py evidence --build-dir /tmp/b15G2-g2 --parts wave1,wave2/world,wave2/loop`, then
  `python3 tools/coverage/reachmap.py report`: live 1664, done 1323, gaps 275.
- Not run by this lane: wave2/vehicle, ui, musyx, the playable / app / side-by-side gates. The only code change is the
  one-address buffer_swap fix (sec. 2); the production build picks up `overrides/` the same way the world gate does.
