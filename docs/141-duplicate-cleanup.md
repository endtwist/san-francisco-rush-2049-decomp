# 141 — duplicate and never-run code removed from game/

Owner decisions 2026-11-16: (1) delete the production ports that a hand port shadows, the dead compiled-and-registered
ports and the second hand port of 0x800C0AC0; (2) extension, "a": delete the code of every dead function (docs/083), not
only the registered ones. `game/` is the original game (docs/121 sec. 11), so none of this may change behaviour: the proof
is G-ram (22 of 22 sessions identical in every field) plus the whole-game gates; the removed code was never run.

Tool: `tools/refactor/remove_ports.py PLAN.json` removes a set of port files and every list that names them (sec. 6).
Baseline: main at c1ddd20e.

## 1. Result

| | |
|---|---|
| port files deleted | **417**: 59 shadowed by a hand port, 294 dead ports registered in production, 64 validation-only drafts of dead functions under `unshipped/` (63 MusyX, 1 memory); the six `_generated` files are among the 59 |
| other code deleted | 64 `fe_t3_gen.c` translations of dead functions, 12 dead hand-written functions (sec. 3.2), the second `anim_object_update` with the rest of the objects lane's path animation (sec. 4), the test driver `objects/test_objects.c` |
| production registry | 1,525 -> 1,172 entries (`runtime/registry_prod.c`, `ports.mk`, `manifest.tsv`); validation registries: wave-1 930 -> 622, musyx 462 -> 368, loop 61 -> 58, vehicle 52 -> 43, ui 32 -> 30 (37 -> 35), world 47 -> 46 |
| dispatch list (`run --list-ports`, the app's list) | 1,925 -> 1,620 rows. **Every live address: identical** (same implementation, same registration, 0 changed rows). The 305 rows gone are dead addresses (294 registry ports, 11 hand entries). The `shadows` column loses its entries (58 rows) |
| live functions | **1,664 of 1,664**, class of every live function identical by (image, address): 0 changes. V3 1,391 (109 HWONLY), NOMUT 120, NOOUT 7, EMPTY 7, REPLACED 139 |
| dead functions | 468 (still; they are facts about the ROM). 367 dead rows lose their port, so their class in `levels.tsv` becomes UNPORTED (they were VACUOUS, UNTESTED, KFAIL, V1..V3, NOMUT, EMPTY, LANE: sec. 3.4); they are outside every denominator |
| source lines | 38,820 deleted, 1,007 added (the added lines are data edits and the test changes of sec. 4) |

## 2. The 59 shadowed ports

Rule: production dispatches by `pp_lookup(addr)`: the hand table first, then the registry. A registry port at an address that
has a hand entry never runs through the dispatcher. The list is built from the production dispatch, not from file names:
`boot_list_ports` (`tools/playable/run --list-ports`, and the Mac app's list, `tools/gate/shipped.sh`; `shipped_ports.tsv`)
has a `shadows` column that names the registry entry a hand entry hides: 60 rows in the runner's list, 64 in the app's (the
four extra are the gcb wrappers `route_next`, `car_integrate`, `car_pre_phase`, `car_update`, which call the registry port
on purpose, below). Two further checks, because a registry port can run without the dispatcher:

- `pp_lookup_generated(addr)` callers in production (the three wrappers in `Rush2049-Mac/Sources/GameCoreBridge/gcb.c`,
  `boot_overlay.c` listing, the online driver) and `pp_lookup` captured before `gcb_init` (`g_car_update_port`):
  0x800B9338 `path_section_next`, 0x800D0424 `positions`, 0x800E32CC `drivetrain`, 0x800E56F8 `update_model` run through
  those wrappers in the app. They are not shadowed in the runner's list (the registry port runs), so they stay.
- direct C calls (`pp_<name>` from another file; `pp_info_*`, `pp_thunk_*` from anywhere but the registries and the
  validation suites): the only hit is **0x8008B3C8 `vec3_length`**, called directly by `camera/fix_camera_in_space.c` and
  `camera/View3Cam.c`. It is the one shadowed port that stays (its registry port runs, through those calls).

The other 59, with the implementation that runs and where it is registered (hand entries; the registry entry removed from
`game/runtime/registry_prod.c`, `ports.mk`, `manifest.tsv`; "part" is the manifest's batch):

| address | removed registry port (file, part) | the implementation that runs | registered at |
|---|---|---|---|
| 0x8000F680 | `libultra/__osContRamWrite.c` (wave2/musyx) | hand `__osContRamWrite` | `game/boot/boot_pfs.c boot_pfs_entries` |
| 0x8008AD48 | `render/pointer_offset_wrapper.c` (wave1) | hand `race_load_cmp_name4` | `game/race/snapfree_adapters.c` |
| 0x8009508C | `libc/pointer_compare_thunk.c` (wave1) | hand `race_load_cmp_name` | `game/race/snapfree_adapters.c` |
| 0x80096130 | `memory/res_slot_release.c` (wave2/musyx) | hand `res_slot_release` | `game/race/snapfree_adapters.c` |
| 0x80098A54 | `math/vec3_normalize_safe.c` (wave1) | hand `vec3_normalize_safe` | `game/runtime/hand_adapters.c (built-ins)` |
| 0x800A5BB8 | `race/race_load_slots_reset.c` (wave2/vehicle) | hand `race_load_slots_reset` | `game/race/snapfree_adapters.c` |
| 0x800B4360 | `frontend/text_sprintf.c` (wave1) | hand `text_sprintf` | `game/render/render_adapters.c` |
| 0x800B9F60 | `race/race_road_next.c` (wave1) | hand `race_road_next` | `game/runtime/hand_adapters.c (built-ins)` |
| 0x800BA00C | `race/race_road_length.c` (wave1) | hand `race_road_length` | `game/runtime/hand_adapters.c (built-ins)` |
| 0x800BCEE4 | `physics/contact_impulse.c` (wave1) | hand `phys_contact_impulse` | `game/physics/physai_adapters.c` |
| 0x800BE9E8 | `audio/music_tempo_adjust.c` (wave1) | hand `text_printf` | `game/render/render_adapters.c` |
| 0x800C2BE0 | `race/race_stunt_frame.c` (wave1) | hand `race_stunt_frame` | `game/race/race_adapters.c` |
| 0x800C55E4 | `battle/battle_kill_credit.c` (wave1) | hand `battle_kill_credit` | `game/battle/battle_adapters.c` |
| 0x800C6404 | `physics/wheel_pre_pass.c` (wave2/vehicle) | hand `wheel_pre_pass` | `game/physics/physai_adapters.c` |
| 0x800C6AA0 | `physics/wheel_force.c` (wave1) | hand `phys_wheel_force` | `game/physics/physai_adapters.c` |
| 0x800CED3C | `physics/car_car_contact.c` (wave1) | hand `phys_phase_a_tail` | `game/physics/physai_adapters.c` |
| 0x800CF06C | `physics/road.c` (wave2/vehicle) | hand `road` | `game/physics/physai_adapters.c` |
| 0x800CF290 | `math/matrix_renormalise.c` (wave1) | hand `phys_flag_reset` | `game/physics/physai_adapters.c` |
| 0x800CF604 | `race/race_car_tracked.c` (wave1) | hand `race_car_tracked` | `game/runtime/hand_adapters.c (built-ins)` |
| 0x800D138C | `crash/crash_wreck_timer.c` (wave1) | hand `crash_wreck_timer` | `game/crash/crash10_adapters.c` |
| 0x800D169C | `race/race_route_progress.c` (wave1) | hand `race_route_progress` | `game/race/race_adapters.c` |
| 0x800D1AB0 | `race/race_rank_update.c` (wave1) | hand `race_rank_update` | `game/race/race_adapters.c` |
| 0x800D2054 | `race/race_lap_time_record.c` (wave1) | hand `race_lap_time_record` | `game/runtime/hand_adapters.c (built-ins)` |
| 0x800D2458 | `race/race_split_time.c` (wave1) | hand `race_split_time` | `game/runtime/hand_adapters.c (built-ins)` |
| 0x800D24C8 | `race/race_passed_checkpoint.c` (wave1) | hand `race_passed_checkpoint` | `game/runtime/hand_adapters.c (built-ins)` |
| 0x800D2FA8 | `race/race_branch_map.c` (wave1) | hand `race_branch_map` | `game/race/race_adapters.c` |
| 0x800D3430 | `race/race_branch_remap.c` (wave1) | hand `race_branch_remap` | `game/race/race_adapters.c` |
| 0x800D3B28 | `race/race_respawn_place.c` (wave2/ui) | hand `race_respawn_place` | `game/race/race_adapters.c` |
| 0x800D4D84 | `race/race_car_snapshot.c` (wave1) | hand `race_car_snapshot` | `game/runtime/hand_adapters.c (built-ins)` |
| 0x800E0B20 | `physics/crash_detect_generated.c` (wave1) | hand `crash_detect` | `game/crash/crash10_adapters.c` |
| 0x800E114C | `physics/velocities.c` (wave1) | hand `velocities` | `game/physics/physai_adapters.c` |
| 0x800E1540 | `physics/accelerations.c` (wave1) | hand `accelerations` | `game/physics/physai_adapters.c` |
| 0x800E15A0 | `physics/torques.c` (wave1) | hand `torques` | `game/physics/physai_adapters.c` |
| 0x800E1AA0 | `physics/antispin.c` (wave1) | hand `antispin` | `game/physics/physai_adapters.c` |
| 0x800E1C30 | `physics/forces2.c` (wave1) | hand `forces2` | `game/physics/physai_adapters.c` |
| 0x800E23A4 | `physics/forces1.c` (wave1) | hand `forces1` | `game/physics/physai_adapters.c` |
| 0x800E2F00 | `physics/engine.c` (wave1) | hand `engine` | `game/physics/physai_adapters.c` |
| 0x800E31D4 | `physics/autoshift.c` (wave1) | hand `autoshift` | `game/physics/physai_adapters.c` |
| 0x800E398C | `ai/ai_steer_target_generated.c` (wave2/vehicle) | hand `ai_steer_target` | `game/physics/physai_adapters.c` |
| 0x800E4300 | `ai/ai_path_nearest_generated.c` (wave2/vehicle) | hand `ai_path_nearest` | `game/physics/physai_adapters.c` |
| 0x800E451C | `ai/ai_path_search_generated.c` (wave2/vehicle) | hand `ai_path_search` | `game/physics/physai_adapters.c` |
| 0x800E4B58 | `ai/ai_drive_generated.c` (wave2/vehicle) | hand `ai_drive` | `game/physics/physai_adapters.c` |
| 0x800E543C | `race/race_car_reset.c` (wave2/vehicle) | hand `race_car_reset` | `game/race/race_adapters.c` |
| 0x800E5D64 | `save/ghost_frame.c` (wave1) | hand `ghost_frame` | `game/race/race_adapters.c` |
| 0x800EB90C | `camera/CheckCameraView.c` (wave2/loop) | hand `CheckCameraView` | `game/race/race_adapters.c` |
| 0x800EC0DC | `race/race_frame_players.c` (wave1) | hand `race_frame_players` | `game/race/race_adapters.c` |
| 0x800EC270 | `race/race_record_init.c` (wave1) | hand `race_record_init` | `game/runtime/hand_adapters.c (built-ins)` |
| 0x800EC2F8 | `race/race_init_port.c` (wave1) | hand `race_init` | `game/race/race_adapters.c` |
| 0x800ECC18 | `race/race_distance_update.c` (wave1) | hand `race_distance_update` | `game/runtime/hand_adapters.c (built-ins)` |
| 0x800F7E30 | `battle/battle_score_add.c` (wave1) | hand `battle_score_add` | `game/battle/battle_adapters.c` |
| 0x800F7E70 | `audio/audio_update_c.c` (wave1) | hand `battle_score_reset` | `game/battle/battle_adapters.c` |
| 0x800F8EC8 | `race/race_check_checkpoints.c` (wave1) | hand `race_check_checkpoints` | `game/runtime/hand_adapters.c (built-ins)` |
| 0x800F93A0 | `race/race_drone_catchup.c` (wave1) | hand `race_drone_catchup` | `game/race/race_adapters.c` |
| 0x800FA9B4 | `race/race_frame_update.c` (wave2/vehicle) | hand `race_frame_update` | `game/race/race_adapters.c` |
| 0x800FBE60 | `race/race_go_reset.c` (wave1) | hand `race_go_reset` | `game/race/race_adapters.c` |
| 0x800FBED8 | `race/race_time_limit.c` (wave1) | hand `race_time_limit` | `game/race/race_adapters.c` |
| 0x800FBF2C | `race/race_countdown_generated.c` (wave1) | hand `race_countdown` | `game/race/race_adapters.c` |
| 0x800FBF88 | `race/race_state_update.c` (wave2/ui) | hand `race_state_update` | `game/race/race_adapters.c` |
| 0x8010C7F4 | `battle/battle_mine_trigger.c` (wave1) | hand `battle_mine_trigger` | `game/battle/battle_adapters.c` |

The six `_generated` files of docs/140 (`physics/crash_detect_generated.c`, `ai/ai_drive_generated.c`,
`ai/ai_path_nearest_generated.c`, `ai/ai_path_search_generated.c`, `ai/ai_steer_target_generated.c`,
`race/race_countdown_generated.c`) and `race/race_init_port.c` (docs/133) are in the list; no file name now carries
`_generated`.

Hand-vs-hand duplicates (the dispatcher logs `hand: ... replaced by ...`): four non-overlay addresses; the overlay
re-registrations are the wrappers of `boot_overlay_install`, not duplicates. **None removed**, because their credit sits on
the implementation that loses, and removing it would lower a live class (the owner asked that no class change):

| address | runs | loses | why it stays |
|---|---|---|---|
| 0x800D7D40 / 0x800D7DC4 | `slot_release` / `slots_release` (`boot/boot_players.c`, via `boot_install`) | `fe_mainui_clear` / `fe_mainui_close` (`frontend/fe10_mainui.c`, lane fe10) | V3 comes from docs/076 sec. (the loser's mutation table); the winner has only a docs/072 LANE claim (no mutation evidence) |
| 0x8000BE70 `osAiSetNextBuffer` | `boot/boot_os.c` `t_ai_next` | `audio/audio_adapters.c` `h_ai_next` | V3 (docs/096 sec. 3) is the loser's; the boot oracle compiles the loser in; the audio native harness uses it |
| 0x80010110 `osYieldThread` | `boot/boot_os.c` `t_yield` | `audio/audio_adapters.c` `h_yield` | class REPLACED already points at `boot_os.c`; the loser is the stub the audio native harness (`tools/audio/native`) registers; kept with the entry above |

To remove them the winner needs the evidence first (mutation-checked oracle cases for `slot_release`, `slots_release` and
`t_ai_next`), then the loser goes. Not done here.

## 3. Dead functions

### 3.1 What counts

The dead column of `tools/coverage/data/levels.tsv` (`dead.tsv`, docs/083 classes a, b, e): 468 functions, no reference in
any ROM image (class a: no jal/j, no lui-pair constant, no data word; class b: only dead cluster roots; class e: libraries
with no path from live code). A function's code is deleted when it is dead and nothing live calls it. "Live caller" is
checked in the C, in four ways: a `pp_call*/CV/fe_t3_call(0xADDR)` call site in a file that stays; a reference to the
file's entry or its `pp_info_` / `pp_thunk_` symbols from a file that stays (a file-local static copy of the same name is
not a reference); the dispatch list (the dead addresses are in it, as registry or hand rows: those rows go, sec. 1); a host
shim or test driver (sec. 3.3). The closure is iterated until nothing changes.

### 3.2 Deleted: 433 of the 468

| where | functions |
|---|---|
| audio | 57 (`audio/`) + 92 (`audio/musyx/`, of them 63 under `unshipped/`) |
| frontend | 37 files + 64 `fe_t3_gen.c` translations (the generated T3 register-level C; prototype, body and table row; `fe_t3.c` finds a function by its address) |
| physics 22, objects 22, render 22, race 19, memory 14, save 14, modes 11, ai 8, camera 8, input 8, track 7, inflate 5, math 5, hud 3, libc 3, boot 1, unlocks 1 | one file each |
| hand-written (not in the registry) | 12 (two of them, 0x800F7E70 and 0x8038FF90, are also counted above through the registry file / T3 table of the same address): `boot_adapters.c` hand entry `empty_800015DC` (0x800015DC); the nine empty overlay-B functions of `battle/` (0x8038CB10, 0x8038CB18, 0x8038F560, 0x8038FCD8, 0x80390B00, 0x80390B08, 0x80391640, 0x80391648, 0x803925C8: the C bodies, prototypes, hand entries and the EMPTY_functions byte check rows); `battle_score_reset` 0x800F7E70 (`m_800F7E70_score_reset`, its hand entry and cases `RULE_7E70_*`); `dm_cheat_seq_select` 0x8038FF90 (`debugmenu/debugmenu.c`: the ROM's cheat menu inlines it; the test now arms the sequence with the three stores the ROM function does, `select_seq`) |

The shadowed and the dead sets overlap on a few files (a shadowed port at a dead address): each file counts once (417).

### 3.3 Kept: 7 dead functions with a live caller

| address | function | caller in a file that stays |
|---|---|---|
| 0x8008B2B4 | `func_8008B2B4` (V3) | `pp_call_i(0x8008B2B4u, ...)` in `render/anim_state_update.c` (3 sites), and local copies in `camera/init_state_continue.c`, `hud/hud_render.c` |
| 0x80091F34 | `entity_hierarchy_update` (V3) | `audio/car_sound_update.c` |
| 0x800A133C | `sync_maxpath_to_checkpoint` | `render/display_enable.c` |
| 0x800A5560 | `func_800A5560` | `camera/view_setup.c` |
| 0x800B7128 | `object_bytes23_sum` (V3) | `frontend/text_draw.c` |
| 0x800D54E0 | `player_conditional_check` (V2) | `audio/car_engine_sound_update.c` |
| 0x800B3F28 | `object_type_byte3_get` (V3) | `objects/object_bytes23_sum.c` (the closure) |

All the callers are entered functions (millions of entries in the coverage sessions) that call these through `pp_call` in a
branch the sessions never reached, so the ROM reference graph of docs/083 and the C disagree about them: the C is
the port's own transcription of live code, and the reference table is missing a reference. Open question for the owner:
either the six callers' branches are dead too (then the callee and the call can go together), or docs/083 class a is not as
robust as its section 1 says. A decision that needs a ROM-side check, not done here.

The standalone files of other dead functions whose address still appears in a live file are inlined static copies inside
the caller (`voices_shutdown.c` holds `pp_func_80095CF4`, `profile_option_set.c` holds three, ...): the copy is part of the live
function and stays; the standalone port file went.

Not deleted, no code of their own in `game/` (28): 15 REPLACED (13 libgcc natives `__fixdfdi`, `__divdi3`, ...; two host
replacements inside the shared files `boot/boot_os.c` and `core/os_shim.c`), 8 PLATFORM libultra (`guLookAt`,
`osDpGetCounters`, ...), 5 UNPORTED (`get_viewport_pos`, `get_viewport_offset`, `strchr`, `wheel_torque_apply`, `func_801046FC`).

### 3.4 The class of the dead functions

The 367 dead rows with a deleted port change class in `levels.tsv` because their evidence is gone: EMPTY 147, UNTESTED 65, V3 52,
VACUOUS 35, NOMUT 28, V1 11, V2 10, KFAIL 10, LANE 9 -> UNPORTED. They are dead, so they are outside the denominators and
every count of docs/070 (1,664 live, done 1,664). The dead V1..V3 rows were effort on code the game never runs (docs/083 sec. 1:
109 class a/b/e functions carried V1-V3 or LANE). The list is `tools/coverage/data/levels.tsv` against the baseline.

## 4. 0x800C0AC0: the double hand port

Production runs `fe_attract_anim` in `frontend/fe10_attract.c`, registered by lane fe10 as `anim_object_update`
(`frontend/fe10_adapters.c`; credit V3 docs/082 sec. 95, with `att_pos` 0x800C04CC and `att_rot` 0x800C00E0). The second port
was in `objects/anim_path.c` (not `race/`): the objects lane's `anim_object_update`, with its `anim_path_position`,
`anim_path_orient` and the trigger state machine. It was compiled into the library (`lib.mk`) and never registered or called.

- Removed: `anim_object_update`, `anim_path_position`, `anim_path_orient`, `trigger_section`, the stubs they used, and
  `objects/test_objects.c` (the 660-frame replay of the updater); from `test_oracle.c` the update cases and fuzz branch; the 11
  mutants of `tools/objects/mutants.txt` that hit that code; the declarations in `objects.h`.
- `anim_path_reset` (0x800C085C) stays in `anim_path.c`: it is the objects lane's second port of the address the registry
  runs, a duplicate that is not dispatched either. It is tested by the objects oracle (152/153 ROM instructions, 6,000 fuzz
  cases, 2 mutants); I left it because the brief named only 0x800C0AC0, and the oracle suite needs a function to test. Candidate for the
  next cleanup together with `objects/objmath.c` (`rom_quat_slerp`, `rom_asin_acos` now have no caller).
- Naming: the survivor already carries the reviewed name `anim_object_update` (docs/132, `function_names.tsv`) as its registration name.
  Its C identifier is still `fe_attract_anim` (docs/140 sec. 4.4 kept it because `anim_object_update` was a global of the
  copy that is now gone). Renaming the identifier would change the symbol names of
  `frontend/fe10_attract.c` and the test wrappers; it belongs in the next rename pass with G-obj under a rename map,
  not in this deletion step. Left as is.

## 5. What else changed

- `tools/port/data/regcheck_allow.txt`: 20 allow lines for disagreements between inlined copies and the removed registry
  ports went (regcheck reports stale lines as errors); `tools/port/data/cases_direct.txt`: 2 lines.
- `fe_t3_gen.c` is written by `tools/frontend/mips2c_fe.py` (a porting-era generator, not run by any build); re-running it
  would bring the 64 translations back. Retire it with the other porting generators.
- Selection records (`selection.json`, `choice.txt`, `STATUS.md` rows of the porting batches, `tools/refactor/layout_map.tsv`,
  `function_names.tsv`, the carry logs) are history of how things were generated and still name the removed files.
- The shipped docs 133 sec. 3 ("Not removed here: 60 production ports ...") is answered by sec. 2.

## 6. The removal tool

`tools/refactor/remove_ports.py PLAN.json [--dry-run]` (the plan is a list of files; names, `pp_info_` symbols and addresses
come from the files and the manifest). For each file: `runtime/ports.mk`, `runtime/manifest.tsv`, `runtime/registry_prod.c`
(extern, table row, `pp_registry_count`), the validation lists `tests/oracle*/sources.mk`, `registry*.c` (count lowered),
`tests/oracle/manifest.json`, the mutation archives (`tools/port/data/mutation/*.json`, `tests/oracle*/(test/)mutation.json`,
by `src`), `known_failures.txt` (15 lines), the case lines whose function (second word) was removed (6,453 lines in the case
files of `tests/oracle*/`), and `git rm`. The shadowed ports are a plan of their own files; "live caller" is checked before the
plan is written (sec. 3.1). Case lines for removed functions would otherwise print "not in the registry (ignored)".

## 7. Evidence

Pipeline of docs/070 in one build directory: `run_all.sh`, `make -C game/runtime regcheck` (dispatch.tsv),
`hwonly.py scan`, `reachmap.py evidence`, `lane_evidence.py`, `replaced.py`, `tools/gate/shipped.sh`, `reachmap.py report`.

- `evidence.tsv`: 1,589 -> 1,172 rows. wave-1 oracle: 622 ported (930), 614 PASS with ROM-written bytes, 8 VACUOUS, 0 FAIL,
  0 KFAIL, 0 UNTESTED, 34,569 differentials pass; batch evidence now: musyx 362 validated, loop 58, vehicle 43, ui 35, world 46.
- Credits: every live function keeps its class and its `level_source` except one, `__osContRamWrite` 0x8000F680, whose
  `replaced.tsv` row now says `direct` instead of `boot` (its registry port is gone; class REPLACED, same gate).
- `hwonly.tsv`: 845 -> 824 rows. The 21 rows that went belong to removed copies only: 0x80010E80 (3, dead), 0x800B23E0
  (3, dead) and the generated copies of three live functions whose hand ports run: 0x800D2FA8 `race_branch_map` (6),
  0x800E5D64 `ghost_frame` (6), 0x800EB90C `CheckCameraView` (3). Their class is unchanged (the hand lanes' credit); the
  count "109 HWONLY excluded" is unchanged.
- `attribution.tsv`: the shadowed rows lose `shadowed_port` and `hand_xcheck`: the wave-1 oracle compared each hand port with
  the ROM on the cases of the generated port it hid (`-x`, "hand-port cross-check"); with the generated ports gone that
  agreement check ends (one function still compares: `vec3_length`). The hand ports keep their own lane suites, which are their credit.

## 8. Acceptance

Baseline: main at c1ddd20e. Build directories fresh.

| | result |
|---|---|
| A1 `game/run_all.sh -j 5` | **21 pass, 0 fail, 2 skip** (ai: no test.sh; track: legacy dumps absent), 475 s; skipped case lines: world 282, **vehicle 84** (baseline 108), every other suite 0. The 24 lines that went were case lines of removed vehicle ports (their lines went with them; the removal is the only change to those case files) |
| A2 | regcheck: 1,172 registry entries, 240 hand entries (1 shadows a registry entry: `vec3_length`), 0 errors (the 20 stale allow-list lines were deleted); `voidret.py`: 926 void ports, 0 unreviewed |
| A3 | `hwonly.py scan`: 824 rows in 128 functions (baseline 845 in 133). The 21 rows that went belong only to removed copies (sec. 7); the other 824 keys are the same; no live class changed |
| A4 | evidence pipeline run in one build directory; `shipped.sh` PASS, the same 14 reviewed findings (8 INSIDE, 6 WRAPPER), 0 non-reviewed; `reachmap.py report` **1,664 / 1,664** (V3 1,391 with 109 HWONLY, NOMUT 120, NOOUT 7, EMPTY 7, REPLACED 139); `levels.tsv` against the baseline by (image, address): 2,132 rows both, **0 live class changes**; the only live row that changed text is `__osContRamWrite`'s `how` (boot -> direct); 367 dead rows became UNPORTED (sec. 3.4) |
| A5 | playthrough gate PASS (6/6, 0 stubs), `run --modes` PASS (11 sessions), `no_rom.sh --strict` PASS (51,833 accesses, 0 ROM opens), `pak.sh` PASS; Mac `build.sh` builds and `app_selftest.sh` ALL PASS |
| A6 | `tools/refactor/gate.sh --phase 2`: **G-ram 22 of 22 sessions identical in every field** (140,876 fields); G-obj (not required in phase 2) differs exactly as follows |
| dispatch list | `run --list-ports` and the app's list: 1,925 -> 1,620 rows; for every live address the row is identical (cols addr, image, name, origin, tier, source); the 305 rows removed are dead addresses (sec. 1) |

### G-obj in detail

Production units: base 1,690, head 1,337 (ported 1,262, lib 130, runner 24). Differences (every one an edit of this step):

- 353 units that exist only in the base: the 353 deleted port files that were in the production registry (59 shadowed + 294 dead);
  their object code is gone from `libgamecore_ported.a`.
- 6 units that changed: `runtime/registry_prod.c` (353 `pp_info_` externs and table rows and the count),
  `frontend/fe_t3_gen.c` (64 translations: prototype, body, table row), `battle/battle_adapters.c` (nine `ovl2_empty_*`
  entries and bodies, `battle_score_reset` entry), `boot/boot_adapters.c` (the `empty_800015DC` entry), `debugmenu/debugmenu.c`
  (`dm_cheat_seq_select`), `objects/anim_path.c` (the update, position and orient functions and their stubs): in each, the `git diff` is deletions plus
  the rewrite of a list or a header comment (insertions 7 / 1 / 0 / 0 / 7 / 1 lines).
- 4 units compile identical (the includers of the touched headers).
- Not compiled alone (the six validation registries `tests/oracle*/registry*.c`): they differ by the removed `extern` and table lines and the count, nothing else.
- Compile errors: 0.

## 9. Not removed, and why

- `vec3_length` 0x8008B3C8 (shadowed by the hand port, but its registry port runs through direct calls): sec. 2.
- the four registry ports that the app's wrappers call on purpose (`path_section_next`, `positions`, `drivetrain`, `update_model`).
- hand-vs-hand losers (`fe_mainui_clear`/`close`, `h_ai_next`, `h_yield`): they carry the credit; sec. 2 says what to do first.
- `anim_path_reset` and `objects/objmath.c` in the objects lane: sec. 4.
- 7 dead functions with a live `pp_call` caller: sec. 3.3, with an open question about docs/083.
- 28 dead functions that have no code of their own in `game/`: sec. 3.3.
- selection records, STATUS rows of porting batches, layout and name maps, the phase-1 carry logs, the generators under `tools/port`,
  `tools/port2`, `tools/frontend`: history or porting-era tools (sec. 5).
- the dead functions' mutation archives are removed with their entries; the archived reports under `tests/oracle/coverage` are history.
- `frontend/fe10_attract.c`'s C identifier `fe_attract_anim` (sec. 4).

