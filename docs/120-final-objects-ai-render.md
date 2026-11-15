# 120 — final pass, lane O: objects, AI, render, track, input, effects, camera, multiplayer, unattributed

Scope: every live, not-done function (class in `tools/coverage/data/levels.tsv`, live = not in `dead.tsv`) whose
`tools/plan/inventory/functions.csv` subsystem is objects (9), ai (5), render (5), track (5), input (4), effects (3),
multiplayer (2), camera (1) or unknown (2): **36 functions** at main 1b801e5 (V1 21, V2 15). Earlier notes: docs/112,
docs/113, docs/114, docs/115. Rules docs/080, docs/056 sec. 9 and the owner decisions at the end of docs/056.

## 1. Result

| | before (main 1b801e5) | after this lane |
|---|---|---|
| scope done (V3) | 0 / 36 | **35 / 36** |
| scope not done | 36 (V1 21, V2 15) | 1 (func_800E7038, V1, thread-only cap) |
| live inventory done (`reachmap.py report`) | 1459 | **1494** (+35; no function lost a level: the only `levels.tsv` changes are the 35 scope rows -> V3) |

Measured on one final build of this branch, `GC_BUILD_DIR=/tmp/fO-g`
(`sh gamecore/run_all.sh --only ported,wave2/vehicle,wave2/world,wave2/loop,wave2/ui`: **5 pass, 0 fail**), mutation
`mutgate.py --per 8` (wave 1; render_display_list `--per 24`, see sec. 4) and `mutgate_w2.py <part> --per 8` (loop,
ui, vehicle, world) on that build, archived by mutarchive; then
`reachmap.py evidence --build-dir /tmp/fO-g --parts wave1,wave2/vehicle,wave2/world,wave2/loop,wave2/ui` and
`reachmap.py report`. The partial build-dir `mutation_gate.json` files (scope names only) were moved aside before the
evidence step so report.py reads the merged repo archive for every function of these parts (a partial build-dir file
would otherwise hide every other function's mutation record).

Gates: playthrough gate (`tools/playable/playthru_gate.sh --resources /tmp/verify13/pt/resources`) **6/6 PASS**
(battle2p, circuit, ghost, race_end, stunt, totals: 0 stubs, every session ended); `tools/playable/run --modes`
**PASS**.

## 2. Per function (after; evidence.tsv of /tmp/fO-g)

Branch = ROM outcomes of 2 x branches after HWONLY; kill = killed / counted mutants after reviewed equivalents.

| function | addr | part | before | branches after | kill after | level |
|---|---|---|---|---|---|---|
| object_render | 0x80087A08 | wave1 | V1 (40 %) | 94 % of 107 (36 HW) | 6/6 | V3 |
| render_display_list | 0x80099BFC | wave1 | V1 (66 %) | 94 % of 97 (36 HW) | 1/1 | V3 |
| Input_ProcessGameplayPad | 0x800A04C4 | wave1 | V1 (62 %) | 97 % of 57 (9 HW) | 4/5 | V3 |
| race_setup_1 | 0x800BD2C8 | wave1 | V1 (51 %) | 100 % of 37 | 6/6 | V3 |
| func_800E9E2C | 0x800E9E2C | wave1 | V1 (50 %, 1/4) | 88 % of 11 (6 HW) | 5/5 | V3 |
| net_session_update | 0x800F34D8 | wave1 | V1 (60 %) | 92 % of 86 (5 HW) | 6/7 | V3 |
| net_state_validate (unl_recompute) | 0x800F2A28 | wave1 | V1 (63 %) | 99 % of 73 (4 HW) | 5/6 | V3 |
| PrevMaxPath | 0x800A11E4 | wave1 | V2 (3/5) | 100 % of 1 | 4/4 | V3 |
| func_8009C3F8 | 0x8009C3F8 | wave1 | V2 (6/8) | 100 % of 6 | 7/7 | V3 |
| func_8009D45C | 0x8009D45C | wave1 | V2 (5/7) | 93 % of 7 | 7/7 | V3 |
| scene_chain_visible (track_collision) | 0x8009DC50 | wave1 | V2 (5/7) | 100 % of 4 | 6/6 | V3 |
| func_800979A0 | 0x800979A0 | loop | V1 (67 %) | 100 % of 3 | 7/7 | V3 |
| func_800A3640 | 0x800A3640 | loop | V1 (75 %) | 88 % of 4 | 6/6 | V3 |
| func_800D5A04 | 0x800D5A04 | loop | V1 (58 %) | 100 % of 6 | 7/8 | V3 |
| func_800A5A40 | 0x800A5A40 | loop | V2 (1/2) | 100 % of 2 | 2/2 | V3 |
| func_800D63EC | 0x800D63EC | loop | V2 (3/6) | 100 % of 1 | 6/6 | V3 |
| game_results_input | 0x800FF724 | ui | V1 (52 %) | 87 % of 31 | 6/7 | V3 |
| input_deadzone_apply | 0x800ADD58 | ui | V1 (69 %) | 84 % of 69 | 4/5 | V3 |
| func_800E7134 | 0x800E7134 | ui | V2 (no mutants after docs/115) | 83 % of 15 | 6/7 | V3 |
| **func_800E7038** | 0x800E7038 | ui | V1 (62 %) | **62 % of 4** | 3/4 | **V1** (sec. 5) |
| drone_ai_update | 0x80093B20 | vehicle | V2 (3/7) | 90 % of 59 (15 HW) | 5/6 | V3 |
| drone_collision_avoid | 0x800D6E7C | vehicle | V2 (5/7) | 87 % of 19 | 5/5 | V3 |
| particle_collision | 0x800B8820 | vehicle | V1 (67 %) | 94 % of 9 | 7/7 | V3 |
| camera_auto_follow | 0x800BE078 | vehicle | V1 (66 %) | 100 % of 32 | 7/7 | V3 |
| func_800C3AD0 | 0x800C3AD0 | vehicle | V1 (67 %) | 93 % of 15 | 5/6 | V3 |
| drone_target_update | 0x800D7E88 | vehicle | V1 (61 %) | 100 % of 9 | 7/7 | V3 |
| assign_drones | 0x800F4FEC | vehicle | V1 (71 %) | 93 % of 29 (3 HW) | 8/8 | V3 |
| track_texture_load | 0x800F5F90 | vehicle | V1 (67 %) | 93 % of 23 | 7/7 | V3 |
| anim_state_update | 0x8008D93C | world | V2 (5/7) | 88 % of 28 | 7/7 | V3 |
| entity_anim_texture | 0x80091874 | world | V2 (5/7) | 90 % of 10 | 7/7 | V3 |
| particle_render | 0x800B8650 | world | V2 (5/7) | 93 % of 7 | 6/6 | V3 |
| camera_look_at_point | 0x800BF45C | world | V2 (5/8) | 92 % of 19 | 8/8 | V3 |
| func_800CD798 | 0x800CD798 | world | V2 (2/5) | 93 % of 7 | 5/5 | V3 |
| display_list_flush | 0x800FB2C8 | world | V2 (6/8) | 93 % of 35 | 8/8 | V3 |
| skid_mark_render | 0x800F0100 | world | V1 (53 %) | 97 % of 19 | 7/7 | V3 |
| billboard_render | 0x800F64D4 | world | V1 (67 %) | 98 % of 23 | 7/7 | V3 |

No new HWONLY rows were needed (every V3 above uses only rows already in `hwonly.tsv`).

## 3. What the lines do

All lines are real dumps with recorded edits applied identically to the ROM run (mipsi) and the port (`patch=`,
`pre=`, `regs=`, scratch structures at 0x80400000+, poisoned neighbour words); every kept line runs cleanly in the ROM
and the port agrees. Generators were seeded and greedy (keep a candidate only if it adds a wanted outcome / kill).

- **object_render / render_display_list / Input_ProcessGameplayPad** (the texture-block loader, the material texture
  loader and the HUD sprite-list renderer): designed sprite records and texture descriptors (every siz / fmt, odd and
  narrow widths, chunk loops, clamps, zero height, hi-res 480 lines), captured under the HUD renderer with `pre=`;
  render_display_list redirected by `regs=` to a designed descriptor / sub-rectangle.
- **race_setup_1**: two designed animator tables in scratch covering every jump-table state (0..10 + default).
- **net_state_validate / net_session_update**: the player save-record chain built in scratch, unlock flags, record bit
  counters at every threshold, mode / count / LCG seed bytes (net_session_update: 5 lines from 4 100 seeded candidates).
- **func_800E9E2C**: car / slot bytes and the state table 0x80110680 / latched-time table 0x80110668 / timer
  0x801543CC set for every arm (state 0 / 1 / 2, latched or timer angle, negative times -> the u32 conversion clamp),
  with the table and slot neighbours poisoned so a wrong-sign index changes the result.
- **PrevMaxPath**: the cartridge inflate 0x800026C0 (a PI DMA stream the oracle cannot run) replaced, on both sides,
  by a 5-word recorder (`lui t0,0x8040; sw a0/a1/a2 -> 0x80400000..08; jr ra`): the code after the call (bzero, the
  loaded flag) now runs and the inflate arguments are compared.
- **func_8009D45C**: absolute positions exactly at the -2048 bound (inclusive), and just inside it.
- **scene_chain_visible**: a designed root node in scratch whose left child is track node 0 and whose bytes 22 / 24
  before the node hold other indices; right index -1 / 0x8000 with the node below the table made visible.
- **loop**: func_800979A0 busy byte / no-sequence (-1) / ids 13 and 20 (sequence id + 10 loaded, id - 10 not);
  func_800A3640 pools 20 (5 objects) and 15 (2 objects) found in real dumps; func_800D5A04 attract flag 0x80114650;
  func_800A5A40 viewport bounds poisoned; func_800D63EC the four packet vectors pointed at 12 distinct floats.
- **ui**: game_results_input designed selector words on all 8 captured sprites plus the HUD globals;
  input_deadzone_apply segment start / end moved around real entry captures (grid-aligned diagonals through corners).
- **vehicle / world**: see the comments in the case files (drone tables, rank tables, text layout for
  camera_auto_follow, hint timers, ghost record from a harvest10 capture for billboard_render state 3, the
  sim-thread queue 0x801427A8 set to its empty sentinel so camera_look_at_point's real state-0 captures do not switch
  threads).

## 4. Reviewed equivalents (13 rows, `tools/port/data/mutation/equivalent_manual.tsv`)

| function | mutant | why it changes nothing |
|---|---|---|
| PrevMaxPath | `+ 0` -> `+ 4` line 23 | compares a frame address with 0; never 0 on either side |
| func_8009C3F8 | `>=` -> `>` line 27 | at \|x\| == 1 both arms give bit-identical results (table {0, pi/4, pi/2, pi/4}); the x = +-1 lines confirm |
| func_8009C3F8 | `<` -> `<=` line 48 | at x == +-0 both pick pi/4 pairs (T[1] == T[3]); the x = 0 lines confirm |
| scene_chain_visible | s16 -> u16 line 25 | the index was just tested `>= 0` as s16 from the same halfword |
| particle_collision | s16 -> u16 line 44 | func_8008D870 sign-extends a0 on entry |
| drone_ai_update | u8 -> s8 line 218 | func_80092B80 uses a1 only as `andi 0xff` |
| drone_collision_avoid | `<` -> `<=` lines 43, 79 | on equality it re-measures the same string (side-effect-free) and stores the same width |
| track_texture_load | `<` -> `<=` line 53 | the 7th byte lands in a frame slot the only reader never reads |
| particle_render | `<` -> `<=` line 37 | same as drone_collision_avoid (pure width measurement) |
| billboard_render | 15.0 -> 15.0015 line 103 | viScheduleTick truncates secs x fps; fps is only 50 / 60, both truncate equal |

Two wave-1 survivors are not listed because the bar holds without them: Input_ProcessGameplayPad s16->u16 line 327
(4/5 = 80 %) and net_session_update `<`->`<=` line 68 (6/7).

render_display_list: at `--per 8` all 8 picked sites of this 3 313-site generated port compiled to identical objects
(0 counted mutants, which report.py would have turned into NOMUT although the function is not mutation-free); at
`--per 24`, 23 picks compile identically and the one real mutant (`!=`->`==` line 746) is killed: 1/1, V3. The earlier
archive (batch 14) had it at 1/1 with `--per 8` too.

## 5. Not done: func_800E7038 (V1, 5 of 8 outcomes, kill 3/4)

The three missing outcomes are the controller bit-pattern spin-wait (0x800E7108 fallthrough, 0x800E7114 taken /
fallthrough): the byte 0x80111950 == 0x80 enters a `lbu / beql` loop that only another thread (osContInit's SI path)
can end. They are already proposed in `tools/port/data/hwonly_proposed.tsv` (thread-only class, **not approved**;
docs/113, docs/115). The single surviving mutant (`pp_ld_u8`->`pp_ld_s8` on that byte compare) differs only inside the
same spin. **If the owner approves the thread-only class, the function is 5/5 branches and the survivor is
equivalent -> V3.** No single-thread state can reach these outcomes.

## 6. Port bugs and ROM findings

No port bug: every designed line agrees ROM vs port. Two ROM behaviours recorded:

1. **Format-1 (YUV) textures in 0x80087A08** never set the mode local sp+0x274 (0x80087BD8 `bnel`) and pass the stale
   stack word on to 0x80086A50, which stores it at 0x8014A248. A designed fmt-1 sprite therefore differs by stack
   garbage (3 bytes), not by a port fault; the game never draws YUV sprites, the lines avoid fmt 1.
2. **net_session_update with 5 human players** (one drone slot) hangs the ROM in the shuffle loop 0x800F37C4
   (`rand % 1` never differs from 0); impossible on a 4-controller console.

Checked and not a bug: func_800979A0's `beq` at 0x800979D0 lands on the `addiu a0, s0, 10` that is also the delay
slot of the next branch, so the +10 is applied on the -1 path too (the port's unconditional +10 is right; designed
-1 lines pass).

## 7. Proposals (owner call; none needed for the bar)

From the wave-1 work (`/tmp/fO/hwonly_w1.tsv`, `/tmp/fO/proposed_w1.tsv`, not merged):
- net_session_update: four divide guards (`rand % s7`, `t0 % s7`, INT_MIN/-1) proven unreachable from the arm
  conditions — fit the existing trap-break/range method.
- object_render / render_display_list: about 20 IDO signed-division fix-ups (`bgez; addiu 7; sra 3`) of values derived
  from `lhu` widths (never negative) — a value-range class like the approved float->int class (a), but for integer
  division; proposed as a new class.
- func_800E9E2C 0x800E9F74 / 0x800EA058 fallthrough: the u32->float `bgez` fix-up of a `divu ... 6000` remainder
  (< 6000) — already approved class (a); not added because the function is V3 without it.

## 8. Files

| file | what |
|---|---|
| `gamecore/ported/test/cases_gate_fO_designed.txt` | wave-1 kill / branch lines (PrevMaxPath, func_800E9E2C, func_8009C3F8, func_8009D45C, scene_chain_visible) |
| `gamecore/ported/test/cases_gate_fO_w1.txt` | wave-1 renderer / save-record lines (66) |
| `gamecore/wave2/{loop,ui,vehicle,world}/test/cases_gate_harvest_fO.txt` | wave-2 lines (18 / 25 / 74 / 49) |
| `tools/port/data/mutation/equivalent_manual.tsv` | +13 reviewed equivalents (sec. 4) |
| `tools/port/data/mutation/wave1.json`, `wave2-{loop,ui,vehicle,world}.json` | mutation archive of every function re-measured |
| `tools/coverage/data/*` | evidence --parts wave1,wave2/vehicle,wave2/world,wave2/loop,wave2/ui, report |

Lane tools (gitignored, `dumps/fO/`, `/tmp/fO/`): rdis.py (capstone disassembly), kt1.py / kt2.py (kill testers:
build each archived survivor and run a candidate file on it), the per-function generators and greedy pickers.

## 9. Re-run

```
GC_BUILD_DIR=/tmp/fO-g W2_EV_JOBS=2 sh gamecore/run_all.sh --only ported,wave2/vehicle,wave2/world,wave2/loop,wave2/ui
GC_BUILD_DIR=/tmp/fO-g python3 tools/port/mutgate.py --per 8 --names ...        # render_display_list: --per 24
GC_BUILD_DIR=/tmp/fO-g python3 tools/port/mutgate_w2.py loop|ui|vehicle|world --per 8 --names ...
# move the partial build-dir mutation_gate.json files aside, then (GC_ROM = the ROM path when run from a worktree):
python3 tools/coverage/reachmap.py evidence --build-dir /tmp/fO-g --parts wave1,wave2/vehicle,wave2/world,wave2/loop,wave2/ui
python3 tools/coverage/reachmap.py report
```
