# 085 — tooling12: dead code out of the denominators, per-implementation attribution, thin V3, new sessions

Lane "tooling", batch 12. Owned: `tools/coverage/**`, `tools/port/report.py`, `docs/085-*`, `dumps/tooling12/` (local).
Read with docs/079 (reach map), docs/083 (never-entered classes a–f), docs/080 sec. 7–8 (harvest pipeline), docs/070
(batch-11 close-out). No game code written. Nothing in `tools/harvest/*`, `tools/port/mutgate*.py`, `mutarchive.py`,
`gather_cases.py` or any gamecore port was touched; the one change those need is a patch in `dumps/tooling12/`.

Build dir: `/tmp/tool12-gc` (`GC_BUILD_DIR=/tmp/tool12-gc sh gamecore/run_all.sh` through `tools/harvest/slot.sh`,
`timeout 10800`): 22 pass, 0 fail, 1 skip (ai: no test.sh). Emulator: `/tmp/m64-cov12` (`M64COV_DIR=/tmp/m64-cov12
bash tools/coverage/emu/build.sh`; the core is the cov10 core, the frontend and the input plugin are rebuilt).

## 1. Counts before and after

"Before" = HEAD tooling on the committed data (batch-11 close-out, docs/070). "Tooling only" = the new tooling on the
same data (16 sessions, `/tmp/verify11/gc` evidence). "After" = new tooling, 24 sessions, evidence from `/tmp/tool12-gc`
(other lanes' batch-12 evidence has landed in it: report.py V3 522 -> 561).

| count | before | tooling only | after |
|---|---|---|---|
| inventory functions | 2,130 | 2,132 (+0x801046FC, +0x80104704) | 2,132 |
| dead (docs/083 a/b/e, own column, out of every denominator) | – | 468 | 468 |
| live inventory (denominator) | 2,130 | 1,664 | 1,664 |
| entered | 1,343 | 1,363 (1,343 counter + 20 blind spots) | **1,418** (1,398 counter + 20 blind spots) |
| never entered (live) | 787 | 301 | 246 |
| gaps (entered, below V3 / EMPTY) | 881 | 910 | **922** |
| V3 (live) | 578 | 514 | **553** |
| EMPTY live (referenced) / dead | 152 / – | 5 / 147 | **5 / 147** |
| done = V3 + EMPTY (live) | 730 | 519 | **558** |
| VACUOUS (live) | 111 | 74 | **64** |
| LANE (live) | 136 | 140 | 140 |

The drop in V3 / done from before to "tooling only" is the dead V3s (54) and EMPTYs (147) leaving the denominator, plus
the 16 attribution changes (sec. 3); none of them were player-relevant. The gap count rises because the 20 blind spots
and the newly mapped 0x80104704 are now entered, and the 16 addresses lose their borrowed level.

report.py (`/tmp/tool12-gc`, levels unchanged by this lane):
`1604 ported | V2+ 845 | V1 only 351, V2 284, V3 561 | 152 EMPTY | 104 VACUOUS | 0 FAIL | 13 KFAIL | 139 UNTESTED`,
done = 561 + 152 = 713; **EMPTY split: 147 dead + 5 referenced** (all 147 agree with empty.py's own call-site and
address scans); **production dispatch: 59 registry rows shadowed by a hand adapter (V3 26, V2 7, V1 23), 30 not in
production (V3 1)**.

## 2. Task 1: dead code (docs/083 classify.tsv)

- `reachmap.py report` reads `tools/coverage/deadcode/classify.tsv`: classes a / b / e (350 + 1 + 117) plus
  `data/dead_extra.tsv` (0x801046FC, below) are **DEAD**: own column in every class table, never in a denominator,
  never a gap. `data/dead.tsv` lists them (image, addr, name, docs/083 class, evidence class). If the counter ever
  enters a dead function it is counted as entered and a WARNING is printed (none so far; `run_all.sh` asserts it).
- **What "dead" means (batch 12 audit).** `dead.tsv` = *unreferenced in the ROM* (no jal/j target, no lui-pair
  constant, no data word equal to the address) and *not executed by any session*. It does **not** mean the port is
  never called: where the ROM compiler inlined a function body into its caller, the ported C caller calls the
  separate port instead, so the port runs in production although the ROM function itself is dead. Eight dead.tsv
  functions are called that way (level from `report.py`, `GC_BUILD_DIR=/tmp/int12-g`):

  | dead function | level | ported C caller (the ROM inlined the body) |
  |---|---|---|
  | 0x800B930C `func_800B930C` | V3 | `race_passed_checkpoint` |
  | 0x800B7128 `object_bytes23_sum` | V3 | `state_utility` |
  | 0x80091F34 `entity_hierarchy_update` | V3 | `func_800E05F0` |
  | 0x800D54E0 `player_conditional_check` | **V2** | `func_800E0050` |
  | 0x8008B2B4 `func_8008B2B4` | V3 | `anim_state_update` |
  | 0x800A5560 `func_800A5560` | **V2** | `arb_rate_set` |
  | 0x800A133C `sync_maxpath_to_checkpoint` | **VACUOUS** (V0: the ROM wrote 0 compared bytes in both differentials) | `display_enable` |
  | 0x800960CC `func_800960CC` | EMPTY | `func_80096130` |

  Being out of the denominators does not make these done: **batch 13** must bring `player_conditional_check` (V2),
  `func_800A5560` (V2) and `sync_maxpath_to_checkpoint` (VACUOUS) to V3, through their callers' contexts (the dead
  ROM functions have no ROM call of their own to capture).
- Class f (20) count as **entered** (`entered_by = blind-spot`, 0 calls). Their gap row takes the docs/083 feature
  column and `hot_phase = blind-spot`.
- **0x801046FC.** The docs/083 "opaque run" 0x801046FC..0x80104A58 is two functions: 0x801046FC is `jr ra; nop`
  (8 bytes, no reference in `dumps/deadcode/graph.json`: dead, class a), and the real function starts at
  **0x80104704** (prologue `addiu sp,-0x88`; called by 0x80105480 @0x80105730). The counter had logged it as an unmapped
  target in 5 sessions (race1p, race2p, race3p, ghost, circuit). Both added to `data/extra_functions.csv`;
  0x80104704 is now entered (UNPORTED gap). `highscore_entry_anim` 0x80104A58 is its tail (class f).
- **gaps.tsv** gets a column `entered_by` (counter / blind-spot). `tools/harvest/worklist.py` already reads only
  gaps.tsv, which never holds a dead function. The patch `dumps/tooling12/worklist-dead.patch` (`git apply --check`
  passes) adds two defensive drops: rows listed in `data/dead.tsv`, and blind-spot rows (the capture hook sits in
  `DECLARE_JUMP` and cannot arm a thread entry). Not applied (worklist.py belongs to the harvest lanes).
- **report.py** splits EMPTY into dead (classify.tsv a/b/e) / referenced, cross-checked with `empty.call_sites()` /
  `empty.address_taken()`; done = V3 + EMPTY unchanged. New tsv columns: `empty_ref`, `dispatch`, `mutants`,
  `mut_equiv`, `sites_exec`, `sites_total`, `hand_pass`, `hand_total`.

## 3. Task 2: V3 attribution (who runs at the address)

Production dispatch = hand adapter > registry_prod.c > stub (`gamecore/ported/rt/pp_registry.c`). The source is the
regcheck table `$GCB/ported/dispatch.tsv` (tier hand / registry / shadowed; built by `make regcheck` inside the ported
suite), copied to `tools/coverage/data/dispatch.tsv` by `reachmap.py evidence`. App-level additions checked statically:
`gamecore/boot/boot_adapters.c` (49 entries) overlaps no registry or hand address; `boot_overlay.c` wraps the same
ports; `audio_thread.c` wraps osSendMesg / osJamMesg (platform).

Rule in `reachmap.ev_class`: where a hand adapter runs, the shadowed registry row is **not** evidence; the address gets
only the lane claims of the running hand port: its registration (LANE / E2E), lane level rows naming it, or rows from
the same lane's docs (`LANE_OF` table; `lane_evidence.py` now records every claim, not just the strongest). A hand port
with no parsed claim is LANE (`dispatch.tsv: hand NAME`). Without a hand adapter, every lane claim counts as before
(the 7 battle ovl2 IPA helpers). `data/attribution.tsv` lists all 59 shadowed addresses with running / counted-before
class, the shadowed port and its kill, the `-x` hand cross-check of the wave-1 oracle, and excluded claims.

**Running code weaker than the counted code: 16 addresses, all entered** (worklist input for the evidence lanes):

| addr | running (hand) | now | counted before (shadowed port) | hand -x agree |
|---|---|---|---|---|
| 0x800B9F60 | race_road_next | LANE | V3 func_800B9F60 6/7 | 314/314 |
| 0x8009508C | race_load_cmp_name (snapfree) | E2E | V2 pointer_compare_thunk | 158/158 |
| 0x8008B3C8 | race_vec_mag | LANE | V3 func_8008B3C8 6/6 (+ docs/067 V3 row names `ground_speed`, another implementation: excluded) | 56/56 |
| 0x80098A54 | race_vec_normalize | LANE | V3 func_80098A54 5/5 | 197/197 |
| 0x800CF604 | race_car_tracked | LANE | V3 func_800CF604 7/8 | 177/177 |
| 0x800D138C | crash_wreck_timer | LANE | V1 car_select_handler | 25/25 |
| 0x800D4D84 | race_car_snapshot | LANE | V3 func_800D4D84 8/8 | 60/60 |
| 0x800E0B20 | crash_detect | LANE | V1 func_800E0B20 | 64/64 |
| 0x800BA00C | race_road_length | LANE | V3 audio_channel_alloc 5/6 | 184/184 |
| 0x800F8EC8 | race_check_checkpoints | LANE | V3 func_800F8EC8 6/6 | 48/48 |
| 0x80096130 | race_load_slot_release (snapfree) | E2E | V1 func_80096130 (wave2/musyx) | – |
| 0x800EC270 | race_record_init | LANE | V3 func_800EC270 6/7 | 197/197 |
| 0x800A5BB8 | race_load_slots_reset (snapfree) | E2E | V1 tire_compound_set (wave2/vehicle) | – |
| 0x800D2054 | race_lap_time_record | LANE | V3 func_800D2054 7/8 | 58/58 |
| 0x8008AD48 | race_load_cmp_name4 (snapfree) | E2E | VACUOUS pointer_offset_wrapper | 24/24 |
| 0x800D2458 | race_split_time | LANE | V3 func_800D2458 8/8 | 27/27 |

The other 43 shadowed addresses keep their class: the hand port carries its own lane level (docs/066 / docs/067 /
docs/068 / race STATUS.md V3s; 0x800B4360 / 0x800BE9E8 rdl_hud vararg ports go KFAIL -> LANE). Note on 0x800D2054
etc.: the -x column is agreement of the hand port with the ROM on the generated port's cases, i.e. V1-like evidence
of the running code, but with no branch coverage and no mutation of the hand code; giving the hand ports a level from
it is a policy decision for the owner. The 11 race `hand_adapters.c` builtins are "DONE (replay)" in
gamecore/race/STATUS.md with no V level.

## 4. Task 3: thin-evidence V3 (report only)

`data/thin_evidence.tsv`: V3 rows of report.py with **< 3 counted mutants** or **sampled mutants (counted +
equivalent) < 5 % of the executed mutable sites**. **109 of 561 V3 rows**: 68 on < 3 mutants (most 1/1), 42 below 5 %
sampling (1 both); wave1 66, wave2/musyx 35, loop 5, vehicle 2, world 1. 103 of them are V3 in the coverage count,
78 are entered by the sessions. Lane V3s (docs/066-068, 076, 082 tables) are not in it: their mutation numbers are in
prose tables, not records. Levels unchanged.

## 5. Task 4: new sessions and the m64cov steps

Driver (`tools/coverage/emu/`, lives here, so changed directly; backward compatible, old scripts unchanged):
- `pak P none|mem|rumble`: Controller Pak hot-plug. covinput keeps the core's CONTROL pointer and exports
  `covin_set_pak`; the core (`plugins_compat/input_plugin_compat.c`) removes the old pak at its next poll and connects
  the new one 20 polls later. Confirmed: the PLAYER 1 screen and the pak manager show NO CONTROLLER PAK after `pak 0 none`.
- `present P 0|1`: unplug / plug a controller (`covin_set_present`).
- `reset [hard]`: M64CMD_RESET soft (PRE-NMI) / hard. Confirmed: state returns to 1 and the game reboots to the title.
- `run_sessions.py`: `#cfg Key=Value` lines (as deadcode/validate.py), every emulator run through
  `tools/harvest/slot.sh timeout $COV_TIMEOUT` (default 3600).

Sessions (all in `tools/coverage/sessions/`, so in the docs/079 set; features.json reach lists updated, new feature
`reset_button`, 47 features):

| session | frames | timeouts | what | never-entered functions newly entered |
|---|---|---|---|---|
| noexp | 5,549 | 2 (GAME OVER steps after QUIT) | `#cfg DisableExtraMem=True`, boot, 1P race T1, QUIT | 28 (the no-Expansion-Pak audio path: 0x800C8918, 0x800A4B6C, 0x800A4C54, MusyX re-init 0x80020274 / 0x800202C4 + 21 MusyX) |
| bootstart | 2,804 | 0 | hold START at power-on, CONTROLLER PAK manager, note list, rows 1-4 | 9 (shared with pakhotplug2; pak manager 0x803990D0 + 8) |
| pakhotplug | 18,859 | 7 | hot-plug on main menu / PLAYER 1 / pak row; the walk back fell to the title, so its race never ran | 1 (0x800A4770) |
| pakhotplug2 | 5,768 | 0 | race with hot-plug, pause, `reset hard` with START held -> pak manager, hot-plug there | (the 9 of bootstart) |
| resetbtn | 3,578 | 0 | RESET in a race, at the menu, power cycle | 3 (0x80001E58, 0x80014D1C, 0x800205E4) |
| totals | 11,027 | 0 | RECORDS -> TOTALS, 22 TRACK values x 8 STATS steps | 8 (page drawers 0x803AC330, 0x803ACA94, 0x803ACD5C, 0x803ACF5C, 0x803AD0D4, + 0x800C734C, 0x800F769C, 0x80392F28) |
| ghost2 | 16,343 | 0 | GHOST RACE T1 twice in one power-on (RACE AGAIN) | 5 (ghost playback: 0x800CBE08, 0x800CBF2C, 0x8000697C, 0x800CBE8C, 0x800CC804) |
| unlock | 9,949 | 0 | CHEATS -> ALL TRACKS ON, 1P race T1 to the finish, results | 0 |

**54 never-entered functions newly entered** (all docs/083 class c / c* / d, none dead): 15 UNPORTED, 12 UNTESTED,
9 V2, 8 VACUOUS, 5 V1, 3 V3, 1 LANE, 1 EMPTY. Plus 0x80104704 (now mapped).

Negative results (recorded, not explained):
- **Pak event callback** 0x800DE20C (docs/083 condition 4, 15 functions): not entered by any pull / insert / Rumble
  swap, on the main menu, PLAYER 1 screen, CONTROLLER PAK row, in a race, at pause, or in the state-0x04000000 pak
  manager (with and without the note list open), although the game visibly saw each removal. The guessed trigger
  (events 0xA-0xD on pak insert/remove) is not met this way; error / damaged-pak events are untested.
- **Unlock**: with ALL TRACKS ON (confirmed on the CHEATS screen) and a finished race (6th), the results went
  GAME OVER -> LAP TIMES; no CONGRATULATIONS screen, none of the 6 condition-9 functions entered. The session used JUST
  PLAY (no Controller Pak player); whether a player profile is needed is not established.
- TOTALS cases 5 / 7-12 drawers (0x803AC54C, 0x803AAF0C, 0x803AB5FC, 0x803AB848, 0x803ABEC8, 0x803AC7F4) still not
  entered over the full TRACK x STATS walk.

## 6. Files changed

- `tools/coverage/reachmap.py` (dead / blind spots, per-implementation attribution, attribution / thin / dead outputs,
  DEAD column), `tools/coverage/lane_evidence.py` (all claims kept), `tools/coverage/run_all.sh` (dead asserts, OK line),
  `tools/coverage/run_sessions.py` (`#cfg`, slot.sh), `tools/coverage/emu/m64cov.c`, `tools/coverage/emu/covinput.c`,
  `tools/coverage/features.json`, `tools/port/report.py`.
- New data: `tools/coverage/data/{dead.tsv, dead_extra.tsv, dispatch.tsv, attribution.tsv, thin_evidence.tsv}`,
  `reach/{noexp,bootstart,pakhotplug,pakhotplug2,resetbtn,totals,ghost2,unlock}.tsv`; regenerated `evidence.tsv`,
  `evidence.meta.json`, `extra_functions.csv`, `gaps.tsv`, `levels.tsv` (+ `dead`, `entered_by`), `reachmap.{json,md}`,
  `reach/{race1p,race2p,race3p,ghost,circuit}.tsv` (0x80104704 now mapped).
- New sessions: `tools/coverage/sessions/{noexp,bootstart,pakhotplug,pakhotplug2,resetbtn,totals,ghost2,unlock}.txt`.
- `dumps/tooling12/`: `worklist-dead.patch` (for tools/harvest/worklist.py), run scripts and logs.

## 7. Commands

```
GC_BUILD_DIR=/tmp/tool12-gc sh tools/harvest/slot.sh timeout 10800 sh gamecore/run_all.sh
M64COV_DIR=/tmp/m64-cov12 bash tools/coverage/emu/build.sh
M64COV_DIR=/tmp/m64-cov12 COV_TIMEOUT=2400 python3 tools/coverage/run_sessions.py noexp bootstart pakhotplug resetbtn totals ghost2 unlock --jobs 4
python3 tools/coverage/reachmap.py build
python3 tools/coverage/reachmap.py evidence --build-dir /tmp/tool12-gc     # also copies ported/dispatch.tsv
sh tools/coverage/run_all.sh
GC_BUILD_DIR=/tmp/tool12-gc python3 tools/port/report.py --short
```
