# 114 — batch 15, lane G4: objects, ai, track, camera, effects, multiplayer

Scope: every live, not-done function (class V1 / V2 / UNTESTED / VACUOUS / UNPORTED in
`tools/coverage/data/levels.tsv`, live = not in `dead.tsv`) whose `tools/plan/inventory/functions.csv` subsystem is
objects, ai, track, camera, effects or multiplayer, at the batch 14 snapshot (main b3b8adb): **62 functions** —
V1 40, V2 15, VACUOUS 2, UNPORTED 4, UNTESTED 0. Lane G (docs/109) and lane G2 (docs/112) were merged first and again
before finishing; their committed work is not redone (it is the "after G/G2" column below). Method as docs/107 /
docs/109: real dumps and entry captures plus small recorded edits (`patch=` / `poke=` / `regs=` / `stub=` /
`stopat=`) applied identically to the ROM run (mipsi) and the port; every kept line runs cleanly in the ROM and the
port agrees. Levels docs/080, exclusions docs/056 sec. 9 (owner decisions of 2026-11-14 included).

## 1. Result

| | batch 14 | after merging G / G2 | after this lane |
|---|---|---|---|
| scope done (V3 / NOMUT / registered V3 hand port) | 0 | 12 | **37** (V3 34, NOMUT 1, fe10 hand ports 2) |
| scope not done | 62 | 50 | 25 (V2 11, V1 14) |
| live inventory done (`reachmap.py report`) | 1059 | — | **1386** (lanes G, G2 and this lane merged into this tree; 0 functions lost against G2's final snapshot) |

Moves made by this lane's own lines / rows (beyond lane G's merged work): V1 -> V3 12 (entity_lod_select,
camera_transform, track_geometry_process ("particle_system"), scene_walk ("track_collision_wall"),
track_collision_setup, camera_target_track, camera_shake_start, camera_follow_path, object_render_cleanup,
drone_pathfind_main, func_800D8078, func_8010C2E4; MP_TargetSteerPos was already V3 through lane G's fpe rows),
V2 -> V3 10 (coll_quad_find ("handbrake_apply"), func_800AD5D0, camera_follow_target, camera_smooth_follow,
camera_aspect_ratio, object_data_allocate, object_byte71_set_sync, func_800EA108, func_8010C02C, func_8010E0FC),
VACUOUS -> V2 / NOMUT 2 (PrevMaxPath, InitMaxPath), UNPORTED -> registered V3 hand ports 2 (MaxPathZeroControls,
mines_object_hit), V1 -> V2 6 (anim_state_update, entity_anim_texture, drone_ai_update, particle_render,
camera_look_at_point, func_800CD798).

Gates (`GC_BUILD_DIR=/tmp/b15G4-final`, `sh gamecore/run_all.sh --only ported,wave2/vehicle,wave2/world,wave2/loop,frontend`):
all 5 PASS, 0 FAIL (ported 464 s, loop 212 s, vehicle 106 s, world 30 s, frontend incl. the fe10 oracle 159 s).

## 2. Port bugs

1. **track_collision_setup 0x800A21A4 -> track_data_decompress 0x800A1F18 call ABI** (suspected by lane G2,
   docs/112 sec. 5; confirmed and fixed here). The ROM passes the file node in **a2** (`or a2, a3, zero` at
   0x800A22E4) and the mode in the caller's stack word **sp+4** (`sw t9, 4(sp)` at 0x800A22F0); 0x800A1F18 reads a2
   first (`bne zero, a2` at 0x800A1F1C, `lw v0, 0(a2)`) and the mode from its own sp+0x74. The generated port calls it
   as `pp_call_i(0x800A1F18, "ii", node, mode)`, so the ROM fallback put the node in a0. Confirmed by a designed line
   (a dirty file of channel 0 in a used slot, the pak read 0x8000AEC4 patched to `jr ra; addiu v0, zero, K`):
   **FAIL** (2 bytes differ at 0x8014403B) before the fix, PASS after. Fix: IPA callee map `800A1F18 a2,sp+4`
   (`gamecore/wave2/vehicle/argmaps.txt` `track_data_decompress args=a2,sp+4`, and the generated
   `gamecore/wave2/vehicle/test/ipa_maps.txt`). Three lines that reach the call are in
   `gamecore/wave2/vehicle/test/cases_gate_harvest_b15g4d.txt`.
2. No other disagreement: every new line agrees ROM vs C.

## 3. Files

| file | what |
|---|---|
| `gamecore/ported/test/cases_gate_b15g4_designed.txt` | wave-1 designed / brgen lines (globbed by gather_cases.py) |
| `gamecore/wave2/vehicle/test/cases_gate_harvest_b15g4d.txt`, `gamecore/wave2/world/test/cases_gate_harvest_b15g4d.txt` | wave-2 lines (globbed by w2_evidence.sh) |
| `gamecore/frontend/test/gen_cases_fe10_ptrec.py` | mines_object_hit on two more dumps (race-track cones found in m64ctl RAM dumps), merged with lane G2's maxpath / mines designs |
| `gamecore/frontend/fe10_ptpak.c` | `fe10_ptpak_validated` += MaxPathZeroControls, mines_object_hit (production registration) |
| `gamecore/wave2/vehicle/argmaps.txt`, `test/ipa_maps.txt` | the 0x800A1F18 callee map (sec. 2) |
| `tools/port/data/hwonly.tsv` | +6 `written` value-range rows (drone_ai_update: IDO unsigned->float fix-ups of `lbu` values, owner class (a)), +6 mechanical `fpe`/arm rows (func_800E9E2C, from `hwonly.py scan` of this build, merged into the existing file without touching other rows) |
| `tools/port/data/mutation/equivalent_manual.tsv` | +12 reviewed equivalents (sec. 4) |
| `tools/port/data/mutation/wave1.json`, `wave2-vehicle.json`, `wave2-world.json` | mutation archive of every function re-measured |
| `tools/coverage/lane_evidence.py` | reads the docs/114 sec. 5 table (registered fe10 hand ports) |
| `tools/coverage/data/*` | `reachmap.py evidence --build-dir /tmp/b15G4-final --parts wave1,wave2/vehicle,wave2/world,wave2/loop`, `reachmap.py report` |

Lane tools (gitignored, `dumps/b15G4/` and `/tmp/b15G4/`): lane G2's `brgen.py` / `brgen_w2.py` / `killgen*.py`
repointed here (`BRSEED` env for a fresh candidate sample), `try.sh` / `one.sh` / `need.py` / `acc.py`, and two new
kill testers `kt.py` (wave 1) / `kt2.py` (wave 2): build each archived survivor of a function and run a candidate
file on it, so a kill line is known to kill before the expensive mutgate re-run.

## 4. Reviewed equivalents and HWONLY rows

Equivalent survivors (each row in `equivalent_manual.tsv` with the full reason; mutgate mutates the first site on a
line, which fixes which occurrence a logged mutant is):

| function | mutant | why it changes nothing |
|---|---|---|
| func_800EA108 | s16->u16 line 120 | func_8008D6FC sign-extends its a0 from 16 bits on entry |
| func_800EA108 | `<`->`<=` line 125 | the 4th iteration writes a dead stack local; vector_normalize_length reads 3 floats |
| func_800AD5D0 | u8->s8 lines 23, 46 | the high byte only enters as `b0 << 8`; results are stored as s16 / masked 0xFFFF |
| camera_smooth_follow | `<`->`<=` line 43 | height is never 0 (starts -1, then >= size/2 >= 2) |
| func_8010C2E4 | s16->u16 line 37 | `id << 11` is only compared with a value in [0, 0xF800]; neither reading of a negative id can equal it |
| scene_walk | s16->u16 line 1789 | the halfword is only tested `!= 0` |
| drone_pathfind_main | s16->u16 lines 45, 59 | func_8008D870 sign-extends a0 from 16 bits; its home-slot store is never read |
| entity_lod_select | `<`->`<=` line 48 | op == 5 does nothing on either side |

HWONLY: drone_ai_update 0x80093DDC / 0x80093E00 / 0x80093EB0 / 0x80093ED4 / 0x80093F84 / 0x80093FA8 fallthrough —
the `bgez` +2^32 fix-up of IDO u32->float on a value loaded by `lbu` (owner class (a), the docs/107 wording); and
func_800E9E2C's float->int flag-test rows (lane G's mechanical `fpe` method). No thread-only outcome was tagged; the
one met (camera_target_track 0x800AEF98 taken: the freshly allocated object's byte 8 can only become non-zero
through another thread or aliased pools) stays in the denominator (camera_target_track is V3 at 13/14 anyway).

## 5. fe10 hand ports registered (MaxPathZeroControls, mines_object_hit)

Both were lane b13a drafts in `gamecore/frontend/fe10_ptpak.c` that production did not run (docs/106 sec. 1); lane
G2 designed their cases and handed them over (docs/112 sec. 5). Re-run here with the merged case generator
(`gamecore/frontend/test_fe10.sh`, `mutate_fe10.py --funcs/--targets`, every mutant), then added to
`fe10_ptpak_validated` (registered by `hand_playthru_register()`):

| function | addr | oracle target | dumps | differentials | branch outcomes | mutation kill | level |
|---|---|---|---|---|---|---|---|
| `maxpath_zero_controls` (MaxPathZeroControls) | 0x800A2378 | maxpath | 6 | 92/92 (4 invalid: REF eret on the pak path) | 2/2 | 61/69 = 88.4% | V3 |
| `mines_object_hit` | 0x8010DCFC | mines | 3 (attract capture + rdram_T4 + rdram_true_race cones) | 27/27 | 16/16 | 150/164 = 91.5% | V3 |

MaxPathZeroControls survivors: the two dead stores of the channel's busy / result bytes overwritten before return
(lines 573 / 574 of fe10_ptpak.c), the osRecvMesg message slot / block flag, and the unused a0 = 0x304 of the pak call
(0x800A1F18 overwrites a0 before reading it). lane G2's doc reports 69/69 with its recorder designs; this tree's
measurement is 61/69, still above the bar. mines_object_hit survivors: arguments of the unstubbed stat_lap_split
call and constants of the model_data_load / save_write_data calls.

## 6. Per function (before -> after)

Before = batch 14 `levels.tsv` class and `evidence.tsv` branch % / kill. "after G/G2" = report.py level of the base
build of this lane (lanes G and G2 merged, nothing of this lane yet). After = regenerated `levels.tsv` class and
`evidence.tsv` (`/tmp/b15G4-final`). Branch % is of 2 x branches after HWONLY exclusion; kill = killed / counted
mutants of the archive (`--per 8`), before reviewed equivalents are removed.

| function | addr | subsystem | before | br / kill before | after G/G2 | after | br / kill after |
|---|---|---|---|---|---|---|---|
| object_render | 0x80087A08 | objects | V1 | 38% of 107 (36 HW) / 4/7 | V1 | V1 | 40% of 107 (36 HW) / 5/5 |
| anim_state_update | 0x8008D93C | objects | V1 | 79% of 28 / 7/8 | V1 | V2 | 86% of 28 / 5/7 |
| entity_anim_texture | 0x80091874 | objects | V1 | 65% of 10 / 4/8 | V1 | V2 | 90% of 10 / 5/7 |
| drone_ai_update | 0x80093B20 | ai | V1 | 55% of 59 / 4/7 | V1 | V2 | 83% of 59 (15 HW) / 3/7 |
| entity_lod_select | 0x80096734 | track | V1 | 64% of 28 / 6/8 | V1 | V3 | 88% of 28 / 6/7 |
| MP_TargetSteerPos | 0x80097AFC | ai | V1 | 50% of 7 / 8/8 | V3 | V3 | 88% of 7 (6 HW) / 8/8 |
| camera_transform | 0x80097CA0 | camera | V1 | 72% of 72 / 6/8 | V1 | V3 | 85% of 72 (12 HW) / 6/7 |
| func_8009C3F8 | 0x8009C3F8 | objects | V2 | 100% of 6 / 6/8 | V2 | V2 | 100% of 6 / 6/8 |
| particle_system | 0x8009C8F0 | track | V1 | 68% of 50 / 2/2 | V1 | V3 | 84% of 50 (9 HW) / 2/2 |
| func_8009D45C | 0x8009D45C | track | V2 | 86% of 7 / 5/7 | V2 | V2 | 93% of 7 / 5/7 |
| track_collision | 0x8009DC50 | track | V2 | 88% of 4 / 5/7 | V2 | V2 | 88% of 4 / 5/7 |
| track_collision_wall | 0x8009DD88 | track | V1 | 74% of 51 / 2/3 | V1 | V3 | 84% of 51 / 2/2 |
| PrevMaxPath | 0x800A11E4 | ai | VACUOUS | 50% of 1 / – | V0 | V2 | 100% of 1 / 3/5 |
| InitMaxPath | 0x800A1244 | ai | VACUOUS | 100% of 0 / – | V0 | NOMUT | 100% of 0 / – |
| track_collision_setup | 0x800A21A4 | track | V1 | 7% of 7 / – | V1 | V3 | 93% of 7 / 5/6 |
| MaxPathZeroControls | 0x800A2378 | ai | UNPORTED | – | – | V3 | – |
| AdjustSpeed | 0x800A2680 | ai | UNPORTED | – | V3 | V3 | 100% of 10 / 7/8 |
| drone_set_catchup | 0x800A2990 | ai | UNPORTED | – | V3 | V3 | 100% of 10 / 7/7 |
| func_800A3640 | 0x800A3640 | objects | V1 | 75% of 4 / 6/6 | V1 | V1 | 75% of 4 / 6/6 |
| viewport_scale | 0x800A7508 | camera | V1 | 44% of 18 / 8/8 | V3 | V3 | 83% of 18 (12 HW) / 8/8 |
| handbrake_apply | 0x800ACA9C | track | V2 | 83% of 6 / 3/7 | V2 | V3 | 100% of 6 / 6/7 |
| func_800AD090 | 0x800AD090 | track | V1 | 100% of 0 / 2/2 | V3 | V3 | 100% of 0 / 2/2 |
| func_800AD5D0 | 0x800AD5D0 | track | V2 | 100% of 5 / 6/8 | V2 | V3 | 100% of 5 / 6/6 |
| camera_target_track | 0x800AED64 | camera | V1 | 57% of 7 / 8/8 | V1 | V3 | 93% of 7 / 8/8 |
| camera_collision_check | 0x800AEFE0 | camera | V1 | 75% of 2 / 1/1 | V3 | V3 | 100% of 2 / 1/1 |
| particle_render | 0x800B8650 | effects | V1 | 64% of 7 / 5/7 | V1 | V2 | 93% of 7 / 5/7 |
| particle_collision | 0x800B8820 | track | V1 | 67% of 9 / 6/8 | V1 | V1 | 67% of 9 / 6/8 |
| func_800B9B64 | 0x800B9B64 | multiplayer | V1 | 79% of 17 / 7/8 | V3 | V3 | 94% of 17 / 7/8 |
| camera_follow_target | 0x800BCBB8 | camera | V2 | 83% of 12 / 2/5 | V2 | V3 | 92% of 12 / 4/5 |
| camera_smooth_follow | 0x800BD104 | objects | V2 | 83% of 18 / 5/7 | V2 | V3 | 86% of 18 / 6/6 |
| race_setup_1 | 0x800BD2C8 | objects | V1 | 51% of 37 / 5/6 | V1 | V1 | 51% of 37 / 5/6 |
| camera_shake_start | 0x800BDAA8 | camera | V1 | 50% of 20 / 5/6 | V1 | V3 | 80% of 20 / 7/7 |
| camera_auto_follow | 0x800BE078 | camera | V1 | 64% of 32 / 3/8 | V1 | V1 | 66% of 32 / 4/8 |
| camera_aspect_ratio | 0x800BF394 | objects | V2 | 83% of 3 / 6/8 | V2 | V3 | 83% of 3 / 8/8 |
| camera_look_at_point | 0x800BF45C | objects | V1 | 71% of 19 / 5/8 | V1 | V2 | 87% of 19 / 5/8 |
| func_800C3AD0 | 0x800C3AD0 | track | V1 | 67% of 15 / 6/7 | V1 | V1 | 67% of 15 / 6/7 |
| camera_follow_path | 0x800C46D0 | camera | V1 | 56% of 9 / 7/7 | V1 | V3 | 89% of 9 / 7/8 |
| object_render_cleanup | 0x800C7308 | objects | V1 | 75% of 2 / 6/8 | V2 | V3 | 100% of 2 / 8/8 |
| object_data_allocate | 0x800CD748 | objects | V2 | 100% of 0 / 4/6 | V2 | V3 | 100% of 0 / 6/6 |
| func_800CD798 | 0x800CD798 | objects | V1 | 50% of 7 / 2/5 | V1 | V2 | 93% of 7 / 2/5 |
| func_800CD8EC | 0x800CD8EC | objects | V1 | 78% of 9 / 2/6 | V3 | V3 | 83% of 9 / 6/7 |
| object_byte71_set_sync | 0x800CDA90 | objects | V2 | 100% of 1 / 5/8 | V2 | V3 | 100% of 1 / 8/8 |
| drone_collision_avoid | 0x800D6E7C | ai | V2 | 87% of 19 / 5/7 | V2 | V2 | 87% of 19 / 5/7 |
| drone_pathfind_main | 0x800D71D0 | ai | V1 | 59% of 11 / 6/8 | V1 | V3 | 95% of 11 / 6/6 |
| drone_target_update | 0x800D7E88 | ai | V1 | 61% of 9 / 3/7 | V1 | V1 | 61% of 9 / 3/7 |
| func_800D8078 | 0x800D8078 | ai | V1 | 36% of 7 / 2/7 | V1 | V3 | 100% of 7 / 7/7 |
| func_800E9E2C | 0x800E9E2C | effects | V1 | 36% of 11 / 1/4 | V1 | V1 | 50% of 11 (6 HW) / 1/4 |
| func_800EA108 | 0x800EA108 | effects | V2 | 83% of 3 / 5/7 | V2 | V3 | 83% of 3 / 5/5 |
| world_object_destroy | 0x800EB690 | objects | V1 | 79% of 7 / 4/6 | V3 | V3 | 93% of 7 / 5/6 |
| emitter_update | 0x800EEDB0 | effects | V1 | 70% of 36 (12 HW) / 8/8 | V3 | V3 | 80% of 36 (12 HW) / 8/8 |
| dust_cloud_effect | 0x800EFEA8 | effects | V2 | 91% of 11 / 6/8 | V3 | V3 | 95% of 11 / 7/8 |
| skid_mark_render | 0x800F0100 | effects | V1 | 53% of 19 / 5/7 | V1 | V1 | 53% of 19 / 5/7 |
| unl_recompute | 0x800F2A28 | multiplayer | V1 | 58% of 73 (4 HW) / 4/6 | V1 | V1 | 63% of 73 (4 HW) / 4/6 |
| net_session_update | 0x800F34D8 | multiplayer | V1 | 55% of 86 (5 HW) / 3/7 | V1 | V1 | 60% of 86 (5 HW) / 5/6 |
| assign_drones | 0x800F4FEC | ai | V1 | 60% of 29 / 6/8 | V1 | V1 | 71% of 29 (3 HW) / 7/8 |
| track_texture_load | 0x800F5F90 | track | V1 | 57% of 23 / 5/8 | V1 | V1 | 67% of 23 / 7/8 |
| billboard_render | 0x800F64D4 | objects | V1 | 59% of 23 / 3/8 | V1 | V1 | 67% of 23 / 4/8 |
| linear_interp | 0x800F7C20 | ai | V1 | 62% of 8 / 7/8 | V3 | V3 | 88% of 8 / 7/8 |
| func_8010C02C | 0x8010C02C | objects | V2 | 88% of 12 / 3/5 | V2 | V3 | 88% of 12 / 5/5 |
| func_8010C2E4 | 0x8010C2E4 | camera | V1 | 33% of 12 / 3/6 | V1 | V3 | 100% of 12 / 5/5 |
| func_8010DCFC | 0x8010DCFC | ai | UNPORTED | – | – | V3 | – |
| func_8010E0FC | 0x8010E0FC | ai | V2 | 80% of 10 / 3/4 | V2 | V3 | 80% of 10 / 4/4 |


## 7. What stays not done (25) and why

**V2, kill below 80 % (11):**
- anim_state_update (86 %, 5/7), entity_anim_texture (90 %, 5/7), particle_render (93 %, 5/7), camera_look_at_point
  (87 %, 5/8), func_800CD798 (93 %, 2/5), drone_collision_avoid (87 %, 5/7), drone_ai_update (83 %, 3/7): the
  re-measure after the new branch lines picked new mutants on newly executed lines; the survivors are address
  arithmetic on records only real captures reach (record - 8, m - 1564, a rear-tire table read at tire == 2). A
  designed record would need the whole model / player record graph; not done in this batch.
- PrevMaxPath (100 % of 1, 3/5): both survivors are in the code after the cartridge inflate call (bzero size, the
  inflate source), which the oracle cannot run (the lines stop at `stopat=800026C0:1`, a PI DMA stream).
- func_8009C3F8 (6/8), func_8009D45C (5/7), scene_chain_visible ("track_collision", 5/7): lane G's (docs/109)
  functions; its kill lines are merged but the archive entries were not re-measured by this lane.

**V1, branch outcomes below 80 % (14):** object_render (40 % of 107, 36 HWONLY excluded: the full object renderer,
most arms need scene states no session or single edit reaches), race_setup_1 (51 %), net_session_update (59 %),
unl_recompute / net_state_validate (61 %), func_800E9E2C (36 %: the remaining outcomes are the unsigned-conversion
fix-up arms of the timer angle and the slot table), skid_mark_render (53 %), billboard_render (67 %), track_texture_load
(67 %), assign_drones (67 %), camera_auto_follow (66 %), func_800C3AD0 (67 %), particle_collision (67 %: the HUD
model slot is reset by 0x800B8374 before the test, a poke at entry does not survive), drone_target_update (61 %),
func_800A3640 (75 %, needs a two-node list in an indirect-kind pool: the fake lists faulted in 0x8009211C).
brgen (2 rounds, 600 / 2000 candidates per function from the real contexts) found nothing more for these.

**Not proposed as HWONLY:** camera_target_track 0x800AEF98 taken (another thread or aliased pools would have to set
the new object's byte 8); not needed (V3 at 13/14).

## 8. Re-run

```
sh gamecore/run_all.sh --only ported,wave2/vehicle,wave2/world,wave2/loop,frontend   # GC_BUILD_DIR=/tmp/b15G4-final, W2_EV_JOBS=2
GC_BUILD_DIR=... python3 tools/port/mutgate.py --per 8 --names ...          # then move ported/mutation_gate.json aside
GC_BUILD_DIR=... python3 tools/port/mutgate_w2.py vehicle|world --per 8 --names ...
python3 gamecore/frontend/test/mutate_fe10.py ORACLE CASES --file gamecore/frontend/fe10_ptpak.c --funcs maxpath_zero_controls --targets maxpath
python3 tools/coverage/reachmap.py evidence --build-dir /tmp/b15G4-final --parts wave1,wave2/vehicle,wave2/world,wave2/loop
python3 tools/coverage/reachmap.py report
```
