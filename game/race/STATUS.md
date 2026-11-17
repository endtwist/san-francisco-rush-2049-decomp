# game/race — STATUS

Docs: `docs/043-race-logic.md` (race.c, emulator replay), `docs/064-racebattle-sim-step.md`
(sim step), `docs/066-race-completion.md` (respawn, init, replay reader, per-frame race
update, modes 4/5, drone catch-up, race state machine / GO flip, branch remap; results
table and INVALID classes). Test: `game/race/test.sh` (GC_BUILD_DIR scratch;
`RACE_MUTATION=1` adds the mutation kill rates). Captures: `dumps/race/` (DUMPS_RACE).

Three validations run:
1. emulator replay (`test_race.c`, 34 checks with the dumps/race traces incl. the human race);
2. ROM-vs-C oracle of race.c (`test/oracle_race.c`, two base states:
   fixtures/oracle_base.fix Track 1, fixtures/oracle_track2.fix Track 2; ROM branch
   coverage printed; mutation `test/mutate_race.py`);
3. ROM-vs-C oracle of the hand ports (`test/oracle_hand.c`, one Target row per port in
   `test/race_hand_targets.inc`, cases from `test/gen_cases_race.py` / `gen_cases_sim.py`
   on real dumps + designed perturbations; mutation `test/mutate_hand.py`).

Hand ports (docs/066 sec. 3 has the numbers: differentials, invalid, dumps, ROM branch
outcomes, mutation kill rate):

| function | addr | file | level |
|---|---|---|---|
| race_sim_step | 0x800E6AF8 | sim_step.c | V3 |
| race_respawn_place | 0x800D3B28 | respawn.c | V3 |
| race_car_reset | 0x800E543C | respawn.c | V3 |
| race_init | 0x800EC2F8 | race_init.c | V3 |
| race_replay_step | 0x800E5D64 | replay.c | V3 |
| race_player_update | 0x800EB90C | player_update.c | V3 |
| race_drone_catchup | 0x800F93A0 | drone_catchup.c | V3 |
| race_branch_remap / race_branch_map | 0x800D3430 / 0x800D2FA8 | branch.c | V3 |
| race_stunt_frame | 0x800C2BE0 | stunt_frame.c | V3 (not dispatched: demoted until the ported IPA map has 0x800C1B60/0x800C2004, docs/066 sec. 12) |
| race_route_progress | 0x800D169C | race_modes.c | V3 |
| race_frame_update / race_frame_players | 0x800FA9B4 / 0x800EC0DC | race_frame.c | V3 |
| race_state_update | 0x800FBF88 | race_state.c | V3 |
| race_countdown / race_go_reset / race_time_limit | 0x800FBF2C / 0x800FBE60 / 0x800FBED8 | race_countdown.c | V3 |
| race_distance_update (branch path incl.) | 0x800ECC18 | race.c | V3 (oracle_hand 5,580/5,580, docs/066 sec. 13) |
| race_finish_place | 0x800D1CE0 | race.c | V3 (oracle_hand 720/720, docs/066 sec. 13) |
| race_rank_update | 0x800D1AB0 | race.c | V3 (ROM frame arrays; registered from race_adapters.c) |

Registered: `game/race/race_adapters.c` (`hand_race_register()`).

race.c functions (docs/043):

| function | addr | size | tier | validation | state |
|---|---|---|---|---|---|
| race_check_checkpoints | 0x800F8EC8 | 1024 | T1 | per-frame replay: cp/lap/side/odometer/prev-pos/prev-dot bit-exact, 9,038 + 5,598 frame pairs, 154 crossings, 0 mismatches (armed byte also compared, but it never changes in-race in any capture: see race_passed_checkpoint) | DONE **V3** (docs/088 sec. 4: wave-1 oracle `-x` 48/48 on the real cases of the shadowed `race_check_checkpoints`, ROM branch outcomes 81 %, 20 dumps; race.c mutation of this body, ALL sites: 85/98 = 87 %) |
| race_passed_checkpoint | 0x800D24C8 | 1120 | T1 | **V3** (docs/066: 2 oracle bases, ROM branch outcomes 60/60, race.c mutation 91.4 % incl. gc_w* store deletions). replay: AI path (next cp, lap ++, finish call) bit-exact at 154 crossings. The in-race arming write (car+0x7DC = 1 at CPH_BEFORE) NEVER runs in any capture (all 7 captured tracks have CPH_BEFORE = 0, so race_record_init arms at race start; replay reports 0 arming events). Oracle: 6,432 states == ROM, incl. 528 in-race armings, 1,115 laps, 196 finish locks, local-player split/laps-left/sfx branch. Mutation: deleting the arming write fails the oracle (replay alone passes) | DONE (arming + human branch: oracle only) |
| race_rank_update | 0x800D1AB0 | 448 | T1 | **V3** (docs/066: 2 oracle bases, ROM branch outcomes 21/24 = 87.5 %, race.c mutation set 91.4 %; arrays in the ROM's 0x48-byte frame since docs/066 sec. 13, gamecore/ported -x 92/92). replay: places exact on every running frame (9,337 + 5,733); tie-break (`<`, mutation to `<=` fails both tests). Oracle: 4,000 states == ROM (3,941 with ties, permuted slots, locked/out/excluded cars, 1-6 cars). The ROM's triple-XOR swap is reproduced on the frame words but is NOT observable (zeroes list[i] only when best == i; list[i] is never re-read; stack local) — deleting one XOR store survives every test, by construction | **V3** (XOR quirk: unobservable) |
| race_finish_place | 0x800D1CE0 | 884 | T1 | replay: locked places + finish times exact at all 5 AI finishes. Oracle: via 0x800D24C8, 196 finish locks incl. 14 human music-fade calls == ROM (music get/set hooked); direct oracle_hand target 720/720 (ROM frame arrays, docs/066 sec. 13) | **V3** |
| race_distance_update | 0x800ECC18 | 2644 | T1 | REC_DIST + branch/node/mainnode bit-exact every replayed frame on 6 tracks; oracle_hand 5,580/5,580 incl. the branch path (0x800D3430 is now the ROM call, not a stub) and 4 real branch states, 95 % outcomes, mutation 85.5 % | **V3** |
| race_road_length | 0x800BA00C | 676 | T1 | through REC_DIST | DONE **V3** (docs/088 sec. 4: wave-1 oracle `-x` 184/184 on the real cases of the shadowed `audio_channel_alloc` + 12 designed wrap-around lines (`game/tests/oracle/test/cases_gate_core12.txt`), ROM branch outcomes 100 %, 34 dumps; race.c mutation of this body, ALL sites: 8/8 = 100 %; real cases alone 6/8) |
| race_road_next | 0x800B9F60 | 172 | T1 | through REC_DIST (main-road branch only) | DONE **V3** (docs/088 sec. 4: wave-1 oracle `-x` 314/314 on the real cases of the shadowed `race_road_next`, ROM branch outcomes 100 %, 39 dumps; race.c mutation of this body, ALL sites: 12/13 = 92 %) |
| race_car_tracked | 0x800CF604 | 152 | T1 | through REC_DIST | DONE **V3** (docs/088 sec. 4: wave-1 oracle `-x` 177/177 on the real cases of the shadowed `race_car_tracked`, ROM branch outcomes 100 %, 40 dumps; race.c mutation of this body, ALL sites: 10/10 = 100 %) |
| race_vec_normalize | 0x80098A54 | 136 | T1 | through REC_DIST | DONE **V3** (docs/088 sec. 4: wave-1 oracle `-x` 197/197 on the real cases of the shadowed `vec3_normalize_safe`, ROM branch outcomes 100 %, 38 dumps; race.c mutation of this body, ALL sites: 9/9 = 100 %) |
| race_vec_mag | 0x8008B3C8 | 44 | T1 | through odometer (REC_ODO) | DONE **V3** (docs/088 sec. 4: wave-1 oracle `-x` 56/56 on the real cases of the shadowed `vec3_length`, ROM branch outcomes 100 %, 40 dumps; race.c mutation of this body, ALL sites: 5/5 = 100 %) |
| race_car_snapshot | 0x800D4D84 | 120 | T1 | car+0x734..0x757 exact, 90k car-frames | DONE (not race logic: state snapshot) **V3** (docs/088 sec. 4: wave-1 oracle `-x` 60/60 on the real cases of the shadowed `race_car_snapshot`, ROM branch outcomes 100 %, 40 dumps; race.c mutation of this body, ALL sites: 22/22 = 100 %) |
| race_record_init | 0x800EC270 | 136 | T1 | init-owned fields exact at 7 race starts | DONE (fields overwritten later in-frame not checked) **V3** (docs/088 sec. 4: wave-1 oracle `-x` 197/197 on the real cases of the shadowed `race_record_init`, ROM branch outcomes 100 %, 40 dumps; race.c mutation of this body, ALL sites: 16/17 = 94 %) |
| race_clock_tick | 0x800E6AF8 fragment | — | T1 | race clock = ticks*1/60 bit-exact every frame (2 ticks/frame) | DONE (fragment) |
| race_lap_time_record | 0x800D2054 | 212 | T1 | oracle (inside 0x800D24C8 cases; race.c mutation set) + emulator: 3 local-player lap records, best lap, in trace_human_auto (docs/066 sec. 5), 0 mismatches | DONE **V3** (docs/088 sec. 4: wave-1 oracle `-x` 58/58 on the real cases of the shadowed `race_lap_time_record`, ROM branch outcomes 83 %, 4 dumps; race.c mutation of this body, ALL sites: 17/19 = 89 %) |
| race_sim_step | 0x800E6AF8 | 1336 | T1 | docs/064: hand decompilation of the whole sim step (`sim_step.c`). ROM-vs-C oracle `test/oracle_hand.c`: 398/398 identical (real dumps + designed perturbations incl. synthetic mode-2 replay streams), ROM branch outcomes 62/62 = 100 %, mutation 169/176 = 96.0 % (`test/mutate_hand.py`; the rec+0x380 and car+0x6C4 gaps are killed, docs/066 sec. 3.1) | **V3** |
| race_split_time | 0x800D2458 | 112 | T1 | oracle (1,421 split calls, formatter args compared) + emulator: split time / split base of the local player at every checkpoint of trace_human_auto, 0 mismatches (display timer and text excluded: HUD-owned) | DONE **V3** (docs/088 sec. 4: wave-1 oracle `-x` 27/27 on the real cases of the shadowed `race_split_time`, ROM branch outcomes 100 %, 4 dumps; race.c mutation of this body, ALL sites: 8/8 = 100 %) |

Hooks in race.c: sfx 0x80092360, HUD banner 0x800D197C, time formatter 0x800D2128 (loud
GC_STUB if unset; production wires them to pp_call); music volume 0x80001578/0x8000153C
and branch remap 0x800D3430 default to the ROM call through pp_call (docs/066 sec. 13).

Emulator ground truth added by docs/066 sec. 5: `dumps/race/trace_human_auto.bin` (local
player driven through the pad by the capture driver's autopilot: 3 laps + finish; lap-time
records, best lap and splits replay bit-exact in test_race phase 1b) and
`dumps/race/branch_state_b{8,6}.bin` (car 0 on Track 1 branch roads; branch remap/map,
frame update and respawn cases). Mode 6 (battle overlay) is the battle workstream's.
