# 087 — batch 12, frontend lane: front end, battle and mode screens toward V3

Lane "frontend" of batch 12. Owned: `gamecore/frontend/**`, `gamecore/wave2/ui/**`, the battle and mode ports and their
tests, this doc. Read with docs/080 (harvest pipeline), docs/076 (fe10 ports), docs/079 (evidence levels, reach map),
docs/068 (battle), docs/070 (count).

## 1. Candidates

`tools/coverage/data/gaps.tsv` rows whose subsystem is frontend / battle / modes or whose feature is frontend_menus,
multiplayer_2p, restart_quit, title, options_menus, cheats, attract_demo, battle or results_hiscore, minus audio,
libultra, boot_sched, inflate: **465 rows** — V2 164, V1 163, LANE 73, UNPORTED 25, VACUOUS 21, SHIM 9, E2E 4,
UNTESTED 3, NATIVE 3. Most V2 / V1 rows come in through the feature filter (multiplayer_2p / restart_quit tag every
race-frame function); the frontend-owned ones are worked first.

Of the 164 V2 rows, 128 already had a mutation record below 80 % (mutation alone cannot move them: new cases have to
kill the survivors) and 36 are battle hand ports that docs/068 sec. 8 left at "V2 until mutation is run".

Build dirs: `/tmp/fe12-base` (start), `/tmp/fe12-g` (gate, and the wave-1 / wave-2 mutation runs),
`/tmp/fe12-m` (`--modes`), `/tmp/fe12-fmut` (fe10 per-function mutation). Local logs and scripts in `dumps/fe12/`
(gitignored): `bxmut/` and `femut/` (one mutation output per function), `summarize.py`, `rows.py`, `fill_docs.py`
(writes the tables of this doc, docs/068 and docs/076 sec. 11.1.2 from those outputs), `base.log`, `gate.log`,
`modes.log`, `w1mut.log`, `w2mut.log`, `fe10_oracle_full.txt`.

## 2. Tool changes (own files)

| file | change |
|---|---|
| `gamecore/battle/test/mutate.py` | a one-line body `T f(..) { ...; }` produced 0 mutants (the range started after the signature line and ended before it). It now mutates that line. |
| `gamecore/frontend/test/mutate_fe10.py` | `--funcs` / `--targets` (a per-function run: only that body and its own static helpers mutated, only its oracle target run), `--per N --seed S` (seeded sample), the unchanged link inputs compiled once per run (each mutant recompiled mipsi / core / the oracle from source before). `ranges()` counts braces: a one-line static helper used to extend to the next column-0 `}`, so `venue_ok` / `alloc` etc. covered the following functions' bodies. |
| `gamecore/frontend/test/gen_cases_fe10.py` | second base states (sec. 4.2). |

## 3. Battle: mutation of the docs/068 V2 set (V2 -> V3)

docs/068 sec. 8 measured mutation on 4 functions only; the other 35 validated battle ports were "V2 until mutation is
run". Same method (`gamecore/battle/test/mutate.py FN PREFIX --per 160 --seed 7`, the function's own `PREFIX_*`
cases, equivalent = byte-identical object), one run per function, through `tools/harvest/slot.sh`. The shared body of
the two pickup-respawn functions (`pickup_respawn`, called by the one-line wrappers 0x80390D38 / 0x80390B10) is
measured on each wrapper's cases and added to the wrapper's own constant mutants. Rows go into the docs/068 mutation
table (read by `tools/coverage/lane_evidence.py`: kill >= 80 % -> V3).

<!-- fe12:tables -->

**Battle (docs/068 mutation table rows):**

| function | killed |
|---|---|
| 0x8010C7F4 | 64/97 = 66 % (`b_8010C7F4_mine_trigger`, cases C7F4_*, batch 12) |
| 0x8010C974 | 133/160 = 83 % → V3 (`b_8010C974_bomb`, cases C974_*, batch 12) |
| 0x8010D3C0 | 129/147 = 88 % → V3 (`b_8010D3C0_pickup`, cases D3C0_*, batch 12) |
| 0x8038A408 | 135/158 = 85 % → V3 (`b_8038A408_scorch_place`, cases 8A408_*, batch 12) |
| 0x8038A8CC | 17/17 = 100 % → V3 (`b_8038A8CC_scorch_reset`, cases A8CC_*, batch 12) |
| 0x8038A95C | 21/34 = 62 % (`b_8038A95C_hud_release`, cases A95C_*, batch 12) |
| 0x8038AA14 | 11/14 = 79 % (`b_8038AA14_lock_release`, cases AA14_*, batch 12) |
| 0x8038C910 | 60/72 = 83 % → V3 (`b_8038C910_hud_attach`, cases C910_*, batch 12) |
| 0x8038CA24 | 80/86 = 93 % → V3 (`b_8038CA24_player_battle_reset`, cases CA24_*, batch 12) |
| 0x8038D054 | 121/136 = 89 % → V3 (`b_8038D054_spawn_particle`, cases D054_*, batch 12) |
| 0x8038D1A8 | 20/20 = 100 % → V3 (`b_8038D1A8_init_fx_pools`, cases D1A8_*, batch 12) |
| 0x8038D200 | 109/117 = 93 % → V3 (`b_8038D200_place_object`, cases D200_*, batch 12) |
| 0x8038D328 | 16/16 = 100 % → V3 (`b_8038D328_fx_create`, cases D328_*, batch 12) |
| 0x8038D3A4 | 33/40 = 82 % → V3 (`b_8038D3A4_apply_damage`, cases D3A4_*, batch 12) |
| 0x8038D498 | 123/158 = 78 % (`b_8038D498_sonic_ring`, cases D498_*, batch 12) |
| 0x8038D798 | 60/106 = 57 % (`b_8038D798_radial_damage`, cases D798_*, batch 12) |
| 0x8038E088 | 13/13 = 100 % → V3 (`b_8038E088_wrec_release_fx`, cases E088_*, batch 12) |
| 0x8038F938 | 138/159 = 87 % → V3 (`b_8038F938_status_fx`, cases F938_*, batch 12) |
| 0x803908D0 | 104/137 = 76 % (`b_803908D0_battle_init`, cases 908D0_*, batch 12) |
| 0x80390F60 | 116/136 = 85 % → V3 (`b_80390F60_pickups_frame`, cases 90F60_*, batch 12) |
| 0x8039133C | 68/78 = 87 % → V3 (`b_8039133C_pickup_setup`, cases 9133C_*, batch 12) |
| 0x80391490 | 7/7 = 100 % → V3 (`b_80391490_counter_inc`, cases 91490_*, batch 12) |
| 0x803914A8 | 3/3 = 100 % → V3 (`b_803914A8_counter_clear`, cases 914A8_*, batch 12) |
| 0x803914B4 | 104/111 = 94 % → V3 (`b_803914B4_hit_event`, cases 914B4_*, batch 12) |
| 0x80391650 | 130/138 = 94 % → V3 (`b_80391650_status_icons`, cases 91650_*, batch 12) |
| 0x80391864 | 147/160 = 92 % → V3 (`b_80391864_weapon_icons`, cases 91864_*, batch 12) |
| 0x80391B00 | 129/159 = 81 % → V3 (`b_80391B00_battle_icons`, cases 91B00_*, batch 12) |
| 0x8039244C | 59/67 = 88 % → V3 (`b_8039244C_hud_teardown`, cases 9244C_*, batch 12) |
| 0x803925D0 | 143/160 = 89 % → V3 (`b_803925D0_hud_setup`, cases 925D0_*, batch 12) |
| 0x80392894 | 139/159 = 87 % → V3 (`b_80392894_stunt_hud`, cases 92894_*, batch 12) |
| 0x80392FE4 | 144/159 = 91 % → V3 (`b_80392FE4_healthbar`, cases 92FE4_*, batch 12) |
| 0x80393518 | 65/73 = 89 % → V3 (`b_80393518_ammo_hud`, cases 93518_*, batch 12) |
| 0x803936A8 | 136/159 = 86 % → V3 (`b_803936A8_scoreboard_hud`, cases 936A8_*, batch 12) |
| 0x80390B10 | 10/10 = 100 % → V3 (shared body `pickup_respawn` + wrapper: b_80390B10_shield_respawn 10/10, batch 12) |
| 0x80390D38 | 10/10 = 100 % → V3 (shared body `pickup_respawn` + wrapper: b_80390D38_health_respawn 10/10, batch 12) |

**fe10 groups per function (docs/076 sec. 11.1.2):**

| addr | function (target) | oracle | branch outcomes | dumps | mutation (function) | level |
|---|---|---|---|---|---|---|
| 0x8038A634 | fe_track_light (`tf_light`) | 63/63 | 14/14 = 100.0 % (of 30; 16 HWONLY) | 3 | 60/60 = 100.0 % | V3 (16 HWONLY excluded) |
| 0x8038A820 | fe_track_venue_draw (`tf_venue_draw`) | 70/70 | 71/72 = 98.6 % | 3 | 59/60 = 98.3 % | V3 |
| 0x8038ACB0 | fe_track_row_ok (`tracksetup_row_ok`) | 237/237 | 38/38 = 100.0 % | 3 | 60/60 = 100.0 % | V3 |
| 0x8038AE50 | fe_track_snd_stop (`tf_snd_stop`) | 12/12 | 4/4 = 100.0 % | 3 | 12/12 = 100.0 % | V3 |
| 0x8038AEB0 | fe_track_venue_load (`tf_venue_load`) | 89/89 | 48/48 = 100.0 % | 3 | 60/60 = 100.0 % | V3 |
| 0x8038B388 | fe_track_snd_release (`tf_snd_release`) | 17/17 | 6/6 = 100.0 % | 3 | 10/11 = 90.9 % | V3 |
| 0x8038B3EC | fe_track_venue_anim (`tf_venue_anim`) | 81/81 | 25/28 = 89.3 % | 3 | 57/59 = 96.6 % | V3 |
| 0x8038B834 | fe_track_venue_ok (`tracksetup_venue_ok`) | 192/192 | 18/18 = 100.0 % | 3 | 20/21 = 95.2 % | V3 |
| 0x8038B940 | fe_track_leave (`track_leave`) | 30/30 | 26/32 = 81.2 % | 3 | 58/60 = 96.7 % | V3 |
| 0x8038BBB4 | fe_track_rows (`tf_rows`) | 102/102 | 80/88 = 90.9 % | 3 | 57/60 = 95.0 % | V3 |
| 0x8038C5EC | fe_track_frame (`tf_frame`) | 136/136 | 35/36 = 97.2 % | 3 | 60/60 = 100.0 % | V3 |
| 0x8038C93C | fe_track_screen_objects (`tracksetup_objects`) | 29/29 | 10/10 = 100.0 % | 3 | 60/60 = 100.0 % | V3 |
| 0x8038CD14 | fe_track_venue_models (`tracksetup_models`) | 46/46 | 74/95 = 77.9 % (of 96; 1 HWONLY) | 2 | 56/60 = 93.3 % | V1 (1 HWONLY excluded) |
| 0x8038DFEC | fe_track_setup (`tracksetup`) | 151/151 | 58/60 = 96.7 % | 3 | 58/60 = 96.7 % | V3 |
| 0x8038E5DC | fe_track_screen (`track`) | 672/672 | 228/228 = 100.0 % | 3 | 56/59 = 94.9 % | V3 |
| 0x80390A28 | fe_car_wheels (`carwheels`) | 30/30 | 8/8 = 100.0 % | 3 | 46/46 = 100.0 % | V3 |
| 0x80390BC0 | fe_car_snd_alloc (`carsnd`) | 22/22 | 18/18 = 100.0 % | 3 | 59/60 = 98.3 % | V3 |
| 0x80390D2C | fe_car_snd_release (`carsndrel`) | 17/17 | 5/8 = 62.5 % | 3 | 20/22 = 90.9 % | V1 |
| 0x80390DCC | fe_car_model (`carmodel`) | 72/72 | 60/60 = 100.0 % | 3 | 58/60 = 96.7 % | V3 |
| 0x80391470 | fe_car_80391470 (`car_1470`) | 6/6 | 2/2 = 100.0 % | 3 | 59/59 = 100.0 % | V3 |
| 0x8039156C | fe_car_8039156C (`car_156c`) | 6/6 | 4/4 = 100.0 % | 3 | 25/25 = 100.0 % | V3 |
| 0x8039C910 | fe_cheats_screen (`cheats`) | 408/408 | 58/58 = 100.0 % | 3 | 54/55 = 98.2 % | V3 |
| 0x8039D05C | fe_car_leave (`car_leave`) | 28/28 | 34/34 = 100.0 % | 3 | 55/60 = 91.7 % | V3 |
| 0x8039D300 | fe_car_8039D300 (`car_d300`) | 21/21 | 2/2 = 100.0 % | 3 | 60/60 = 100.0 % | V3 |
| 0x8039D494 | fe_car_8039D494 (`car_d494`) | 351/351 | 70/70 = 100.0 % | 3 | 59/60 = 98.3 % | V3 |
| 0x8039D6A4 | fe_car_8039D6A4 (`car_d6a4`) | 128/128 | 74/82 = 90.2 % | 3 | 52/60 = 86.7 % | V3 |
| 0x8039E200 | fe_car_8039E200 (`car_e200`) | 736/736 | 52/52 = 100.0 % | 3 | 55/58 = 94.8 % | V3 |
| 0x8039E3BC | fe_car_8039E3BC (`car_e3bc`) | 28/28 | 4/4 = 100.0 % | 3 | 18/18 = 100.0 % | V3 |
| 0x8039E444 | fe_car_stats (`carstats`) | 40/40 | 54/58 = 93.1 % | 3 | 42/56 = 75.0 % | V2 |
| 0x8039ED20 | fe_car_tint (`cartint`) | 18/18 | 6/6 = 100.0 % | 3 | 20/26 = 76.9 % | V2 |
| 0x8039EF08 | fe_car_frame (`carfrm`) | 191/191 | 115/128 = 89.8 % | 4 | 51/60 = 85.0 % | V3 |
| 0x8039FF04 | fe_car_8039FF04 (`car_ff04`) | 32/32 | 24/24 = 100.0 % | 3 | 57/60 = 95.0 % | V3 |
| 0x803A0498 | fe_car_803A0498 (`car_ghosts`) | 161/161 | 239/264 = 90.5 % | 3 | 52/59 = 88.1 % | V3 |
| 0x803A0FD8 | fe_car_setup (`carsetup`) | 155/155 | 91/96 = 94.8 % | 5 | 60/60 = 100.0 % | V3 |
| 0x803A1EAC | fe_car_screen (`car`) | 988/988 | 287/292 = 98.3 % | 3 | 55/58 = 94.8 % | V3 |

<!-- /fe12:tables -->

## 4. fe10 groups: per-function evidence for the LANE rows

### 4.1 Per-function mutation

The SELECT TRACK / car-select / CHEATS ports (docs/076 sec. 6) were LANE in the reach map: validated per function
by the fe10 oracle, but mutation was measured per file and no level was stated per function. Each function is now
measured alone (`mutate_fe10.py --targets T --funcs BODY,HELPERS --per 60 --seed 7`); the result is a per-function
row in docs/076 sec. 11.1.2 with a level, which lane_evidence.py reads.

### 4.2 A second real state per function

Every SELECT TRACK / car-select target ran on ONE dump (`fixtures/track.bin.gz` / `car.bin.gz`, perturbed). The
generator now repeats the first four lines of each target on two more emulator captures of the same screen, reached
from power-on with pad input only (`dumps/load10/emu/c05_*` SINGLE RACE, `v06_*` BATTLE): 260 lines, every one
identical ROM vs C (`tracksetup_models` on v06_track: the ROM itself faults at 0x8038D594 on the perturbed venues of an
arena state, INVALID, those 4 lines are left out by name). The full fe10 oracle passes with them (gate, sec. 7).

## 5. Wave 1 and wave 2: designed cases on survivors and on never-taken outcomes

`gamecore/ported/test/cases_gate_fe12.txt` (new, gating: `gather_cases.py` globs `cases_gate*`) and 2 lines in
`gamecore/wave2/ui/test/cases_designed.txt`. Same rules as `cases_gate_designed.txt`: a real dump, a designed
argument / patch, ROM and port run from the identical state, kept only if they agree. Each comment names the survivor
it aims at. All lines agree with the ROM.

| function | before | aimed at | result |
|---|---|---|---|
| func_800C2004 0x800C2004 (stunt air timer, modes) | V2, mutation 4/6 | `r > 0` -> `>=` at the loop exit: t50 - t4C = 0.4f exactly, so r lands on 0 | **V3**, 5/6 (the other survivor, `r > 0.25` -> `>=`, is equivalent: at r == 0.25 the loop runs 0 times either way) |
| func_800C220C 0x800C220C (same, flag 2 / code 8) | V2, 5/7 | same boundary | **V3**, 6/7 (same equivalent survivor) |
| func_8008C680 0x8008C680 (atan) | V2, 6/8 | x equal to the range-reduction bounds tan(pi/8), tan(3pi/8) | **V3**, 8/8 |
| func_8008C720 0x8008C720 (odd atan wrapper) | V2, 0/1 | x == 0 with the 0x8008C680 range / offset constants (RDRAM) set so atan(+-0) != 0; with the game's constants the mutant is equivalent | **V3**, 1/1 (single mutant: docs/070 follow-up) |
| Input_SetPadSecondaryFlag 0x80094D68 | V2, 6/8 | pads 1 / 2 (index arithmetic), neighbour record set opposite | **V3**, 8/8 |
| func_800947F0 0x800947F0 (triangle wave) | V2, 6/8 | dt 0, clock 0.250012: u between 0.5 and 0.5 * 1.0001 | **V3**, 7/8 (`u > 0.5` -> `>=` is equivalent at 0.5: both give 1.0) |
| func_80094FC4 0x80094FC4 (pak state byte) | V2, 2/3 | pads 1 / 2, neighbour records set apart | **V3**, 3/3 |
| func_800A464C 0x800A464C (strstr) | V2, 2/3 | needle bytes >= 0x80 that match | **V3**, 3/3 |
| func_800E9234 0x800E9234 | V2, 6/8 | player index 2 / 3, tables poisoned, both values of 0x801174B4 bit 3 | **V3**, 8/8 |
| func_8010C02C 0x8010C02C (car vs object box; title / attract / race) | **VACUOUS**, 15/24 outcomes | the hit arm: a real circuit capture with car 3 moved onto the object 0x80384BC0 | **V2**: the collision response 0x800FD9F8 writes (13 bytes), 20/24 outcomes = 83 %; mutation 2/5 (survivors: index / sign arithmetic of the object record that the one hit object does not separate) |
| game_mode_handler 0x800C9AE0 (top of the title / menu / race frame) | V1, 3/4 outcomes | the retrace-queue drain loop (0x800C9B80 never taken): precondition validCount 3 / 4 at entry | **V2**, 4/4; mutation 0/6 (every sampled mutant is a stack-slot offset of the jammed request / the receive buffer: the jammed address is ignored, see sec. 6) |
| mode_byte2_set 0x800ED7B4 | V2, 2/3 | a == 0 | stays V2, 2/3: the a == 0 case did not kill the `<` -> `<=` mutant (its sound_update_channel(0) + Bank.f4 store leave the same bytes as the ROM's store of 0 on rs2_armed; not analysed further) |
| controller_poll 0x800E7230 (wave2/ui) | V2, 6/8 | pads 1..3 analog / held / connected set apart, the bytes below the connected array set | **V3**, 8/8 (`mutgate_w2.py ui --names controller_poll`) |

Not done, with the reason (from the mutation logs):
- `func_8008C768` (atan2): 2 of its 4 survivors are equivalent (`y > 0` -> `>=` where y != 0 is already known;
  `x < 0` -> `<=` where x == 0 has returned earlier), so 8 sampled mutants cannot reach 7/8.
- `results_screen_update`, `leaderboard_update` (1/3): the survivors mutate the argument of 0x800BF01C, whose body
  writes nothing (VACUOUS, void): equivalent.
- `string_copy_format` (VACUOUS): the return varies, but its own stores are the stack name buffer, which the
  oracle's store scan does not recognise as stack (`report.tsv`: "ROM code has non-stack stores"). Needs the
  scanner, not new cases.
- `func_800A35F8 / 361C / 3508` (pak accessors, VACUOUS): docs/080 sec. 6.x — constant returns in every reachable
  pak state.

## 6. Port bugs

None found: every new line (designed wave-1 / wave-2, 260 fe10 second-state lines) agrees with the ROM. One FAIL
was a harness artefact, not the port: `game_mode_handler` jams the ADDRESS of its stack record into the queue
0x8002ECF8; the REF and CAND stack addresses differ by construction, so its message array is `ignore=` (docs/059).

## 7. Counts and gates

**Gate** (`GC_BUILD_DIR=/tmp/fe12-g sh gamecore/run_all.sh`, all of this lane's changes in): **22 pass, 0 fail, 1 skip**
(`ai`: no test.sh). frontend PASS fe10 (every target VALIDATED, the 260 second-state lines included), ported PASS,
wave2/ui PASS, battle PASS. `GC_BUILD_DIR=/tmp/fe12-m tools/playable/run --modes`: **verdict PASS**, every script 0 stubs
(attract, battle, menu_audio / options / video, obstacle, race, stunt, title, title_menu).

**report.py** (wave 1 + wave 2 registry ports), same command on the start and the gate build:

```
start (/tmp/fe12-base, no musyx run):  wave1 V2+ 571 | V3 385 | VACUOUS 52
gate  (/tmp/fe12-g):                   wave1 V2+ 575 | V3 397 | VACUOUS 51
PROJECT (gate): 1604 ported | 846 VALIDATED (V2+) | V1 only 350, V2 267, V3 579 | 152 EMPTY | 104 VACUOUS | 0 FAIL | 13 KFAIL | 139 UNTESTED
```

The wave-1 delta mixes lanes (other batch-12 lanes archive mutation records into the same files). This lane's
registry moves, each with its record in `tools/port/data/mutation/wave1.json` / `wave2-ui.json`: **V2 -> V3: 10**
(func_800C2004, func_800C220C, func_8008C680, func_8008C720, Input_SetPadSecondaryFlag, func_800947F0,
func_80094FC4, func_800A464C, func_800E9234; wave2/ui controller_poll), **VACUOUS -> V2: 1** (func_8010C02C),
**V1 -> V2: 1** (game_mode_handler).

Lane rows (tools/coverage/lane_evidence.py, from the docs/068 and docs/076 sec. 11.1.2 tables; `lane_evidence.tsv`
regenerated with the script): battle V2 -> V3 and fe10 LANE -> V3 / V2 as listed in sec. 3 (re-run
`python3 dumps/fe12/fill_docs.py; python3 tools/coverage/lane_evidence.py` when the remaining runs land, sec. 8).
The reach map (`gaps.tsv`, `levels.tsv`) is not regenerated by this lane (`tools/coverage/run_all.sh`, coverage owner).

## 8. Left, and why

- **Still running at hand-back** (background, through slot.sh; outputs land in `dumps/fe12/bxmut/`, `dumps/fe12/femut/`;
  `ALLDONE` is written in each directory at the end): the rest of the battle set (`dumps/fe12/bxmut.sh`) and the fe10
  per-function runs (`dumps/fe12/femut.sh`). Then: `python3 dumps/fe12/fill_docs.py && python3 tools/coverage/lane_evidence.py`.
  The fe10 rows also need `tf_light` (14/30 outcomes) / `tf_snd_release` (3/6) / `tracksetup_models` (74/96): V1 by
  outcomes whatever the mutation says (their open outcomes are dead arms per docs/076 sec. 6: IDO float->u32 / divide
  traps, gfx waits).
  **Resolved in the batch 12 integration pass (docs/070):** all runs landed (`bxmut/ALLDONE`, `femut/ALLDONE`;
  the shared-body runs `pickup_respawn.90B10/90D38` timed out at 3600 s and wrote nothing, so 0x80390B10 / 0x80390D38
  rest on their wrappers' 10/10). `tf_snd_release` is V3 by forcing the status (oracle_fe10 `spin=N`: the gfx-task
  count drops at its N-th read, both outcomes of the wait run, 6/6, no exclusion); `tf_light` is V3 under the HWONLY
  rule (docs/056 sec. 9: its 16 open outcomes are IDO divide-trap checks PROVEN never to run — divisor the constant 10,
  numerator in [-255, 255] — `tools/port/data/hwonly.tsv`), mutation 60/60. `tracksetup_models` is **V1**: the batch 12
  audit kept only 1 of its 16 trap outcomes (the others are data-dependent divide checks), 74/95 = 77.9 % < 80 %.
- **cartint / carstats** (car-select tint, stats bars): 76.9 % / 75.0 % per function: V2, not V3. The second-state
  lines of both wrote nothing (only the fixture dump writes), so their ">= 2 dumps" rests on non-writing states.
- **Boot-lane overlay rows** (docs/072 `boot_*.c`: 0x8038F744 CHEATS input, 0x80399394 mode enable, 0x80395E24 /
  0x80396FA0 players, 0x803ADDA8 / 0x803AE1C0, the pak screens 0x80394564 / 0x80394834 / 0x8039842C ...): LANE with
  no per-function level; their oracle is `gamecore/boot/test/`, which this lane may not edit.
- **wave-1 V2 below 80 % mutation** in the candidate set (about 100): most survivors are `<` / `<=` boundaries or
  index arithmetic at index 0 that a designed case can kill (sec. 5 shows the pattern); not reached in this batch. Some
  are equivalent (results_screen_update, leaderboard_update, func_8008C768: sec. 5).
- **VACUOUS**: string_copy_format (scanner, sec. 5), the pak accessors func_800A35F8 / 361C / 3508, func_800D52CC
  (`jr ra; nop` with a non-empty C body), func_8008ABE4, struct_init_and_call, func_800FBE30 (empty loop),
  resource_slot_clear(s): constant / no-write in every reachable state (docs/080 sec. 6.x).
- **UNPORTED** rows (func_80100E58, ovl1 0x8039A448 / 0x8039A4D4 / 0x8039C140 / 0x803A5948, the records screen
  0x803915E8..0x80394058, 0x80101904): not ported; outside an evidence lane.
- 3P / 4P sessions: not used by this lane (no new poked evidence).
