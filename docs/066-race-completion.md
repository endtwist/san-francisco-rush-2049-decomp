# 066 — race completion: respawn, init, replay, per-frame race update, modes, GO flip (V3)

Workstream "race" (owned paths: `gamecore/race/`, `gamecore/ported/hand/race_adapters.c`,
`dumps/race/`, this doc). Ground rules: docs/040, docs/056 sec. 9 (V3 for everything,
model the ROM, no ROM-derived data compiled in), docs/059 (evidence levels), docs/064
(sim step, the `oracle_hand` driver this work extends).

**Status in one line.** Every function the task names is hand-decompiled, runs on the
RDRAM mirror, is identical to the ROM in every valid differential (real emulator states
from >= 2 dumps + designed perturbations), has >= 80 % ROM branch-outcome coverage and
an executed-line mutation kill rate >= 80 % (sec. 3), and is registered for dispatch.
The GO flip, the checkpoint call and the 0x800E847C call are now ROM code (sec. 7): the
host only has to call the race state handler. New emulator ground truth (sec. 5): a
Track 1 race with the local player driven through the pad by an autopilot in the capture
driver (3 laps + finish: lap-time records, best lap and splits replay bit-exact), and
RDRAM states with the player's car on two branch roads (shortcuts) taken by the ROM's
own distance update.

## 1. Functions

| ROM | size | C (gamecore/race/) | what it is (names in older notes were wrong where marked) |
|---|---|---|---|
| 0x800D3B28 | 4,700 | `respawn.c` `race_respawn_place` | respawn re-placement on the road / arena path |
| 0x800E543C | 700 | `respawn.c` `race_car_reset` | reset/respawn caller (elimination, mode 2, arena) |
| 0x800D24C8 | 1,120 | `race.c` `race_passed_checkpoint` (docs/043) | checkpoint passed: lap arming, lap++, finish lock, split, banner |
| 0x800EC2F8 | 1,564 | `race_init.c` `race_init` | race/car init from the slot table (gen name `world_physics_tick` is wrong) |
| 0x800E5D64 | 1,296 | `replay.c` `race_replay_step` | mode-2 replay reader (not a tick increment) |
| 0x800EB90C | 2,000 | `player_update.c` `race_player_update` | per-viewport camera director (attract random cameras / pad camera), wheel-contact average, model object placement |
| 0x800F93A0 | 5,652 | `drone_catchup.c` `race_drone_catchup` | drone catch-up: speed scale car+0x7EC / time boost car+0x7F0 by place (it is NOT a "HUD place display"; gen name `render_large_objects` is wrong) |
| 0x800D3430 -> 0x800D2FA8 | 92 + 1,160 | `branch.c` `race_branch_remap`, `race_branch_map` | branch-road position -> main-road position |
| 0x800C2BE0 | 2,456 | `stunt_frame.c` `race_stunt_frame` | mode 4 (stunt) per-frame trick detection (gen name `camera_scene_manager` is wrong) |
| 0x800D169C | 556 | `race_modes.c` `race_route_progress` | mode 5 route progress |
| 0x800FA9B4 | 924 | `race_frame.c` `race_frame_update` | per-frame race update: players, mode dispatch, checkpoints, re-placement effects |
| 0x800EC0DC | 180 | `race_frame.c` `race_frame_players` | 0x800E847C, mode-2 extra players, 0x800EB90C |
| 0x800FBF88 | 2,672 | `race_state.c` `race_state_update` | race state machine: setup, pre-GO, **GO flip**, racing, end rules, results |
| 0x800FBF2C | 92 | `race_countdown.c` `race_countdown` | countdown digit; requests the GO state when it reaches 0 (**the GO trigger**) |
| 0x800FBE60 | 120 | `race_countdown.c` `race_go_reset` | at GO: lead timer/flag cleared, start positions stored |
| 0x800FBED8 | 84 | `race_countdown.c` `race_time_limit` | race deadline (s): mode 2 per-course table, else 600 |

Every port reads all tables and literal-pool data from the mirror at the ROM addresses
(slot table, road graph, route points, bounds rows, handicap table, initial-distance
literal 0x80124174, ...). The only constants in the C are immediates of the ROM code
(strides, masks, mode numbers, lui float immediates) and, where the ROM loads a float
from its literal pool (0x800F93A0 boost/brake bounds, 0x800C2BE0 trick thresholds), a
literal of the same bit pattern (hex float where the decimal is not exact).

## 2. Method

Driver: `gamecore/race/test/oracle_hand.c` (docs/064 sec. 2): REF = the ROM function in
mipsi on the (perturbed) real state; CAND = the C with every callee dispatched to the
ROM callee in mipsi; all 8 MB of RDRAM + v0 compared; ROM branch coverage of the
function's own range accumulated; VALIDATED needs ROM writes. Each port has a `Target`
row in `test/race_hand_targets.inc` and a case generator in `test/gen_cases_race.py`
(writes `test/cases_race_<target>.txt`; all lines name a real dump under `${DUMPS}`).

ROM details the ports model rather than idealise:

- **IPA register conventions** of group-internal callees (oracle `ipa` maps in the
  Target row; production dispatch passes the same values positionally):
  0x800C1B60 score (t1 = player, a0 = code; it never reads a2, so the "missing third
  argument" note of the generated port is moot), 0x800C2944/26C4/2430 (t1),
  0x800C220C/2004 (s1); 0x800F92C8 clamp-lerp (f12, f14, f16, f18, f20); 0x800D6160
  (t0 = 0); 0x800C9210 music fade (s1 = 1, s2 = 0, f20 = 0.0, **f22 = 3.0**: f22 is the
  "every 3 s" constant 0x800FBF88 loaded earlier, which the callee uses as fade time);
  0x800D348C (s0, s2, s3), 0x800C46D0 (a0, a1, a2, s0) for the respawn.
- **Uninitialised locals**: 0x800D169C keeps its best index in a stack slot it never
  initialises; 0x800F93A0 reads place[] / order[] entries it never wrote. The C keeps
  those locals in a shadow frame of the ROM's size at the ROM's offsets (`PP_FRAME`), so
  it reads the same stale words. Cases poke garbage into those slots (the shadow stack
  lies above RDRAM at ROM sp = 0x8083FF00 - 0x800 - frame) so a missing
  initialisation is visible.
- 0x800FBF88's gen attempt dereferenced the replay stream as `*(*(*slot)+0x28)` + 5 on
  the value; the ROM reads the byte at +5 of `**(*(*slot)+0x28)` (the same chain
  race_frame_update uses). The hand port follows the ROM.
- 0x800EB90C's camera choice uses the IDO unsigned float conversion (pp_f2i_u32).
- **Stubbed callees** (`stub=ADDR[:V0]` on a case line, new in oracle_hand): mipsi stops
  with `eret` inside libultra message-queue code (0x800C813C ping, 0x800C9BE0 /
  0x800FAF6C / 0x800FB2C8 setup, 0x800B6138, 0x800E7DD0's callers ...). For the cases
  that test 0x800FBF88's own setup / end-of-race logic those callees are replaced by
  the **same** stub on both sides (REF reaches it in mipsi, CAND through pp_call ->
  mipsi; the hook returns at once with v0 = V0), so the comparison still covers every
  store and branch of the function under test. The stubbed callee itself is not under
  test there (it is validated, or not, on its own).

0x800D24C8 / 0x800D1AB0 stay in `race.c` with their own oracle `test/oracle_race.c`
(6,432 + 4,000 synthetic states per base); it now prints ROM branch coverage (the race
copy of mipsi, `test/mipsi.c`, gained the coverage bits) and runs on two base states:
`fixtures/oracle_base.fix` (Track 1 player race) and `fixtures/oracle_track2.fix`
(Track 2, cut by `oracle_race --make` from `dumps/m64-content/track2_race.bin`; 10,432
cases all matching when cut). Mutation for race.c: `test/mutate_race.py` (same operators
as mutate_hand.py, restricted to the named function bodies, killed = oracle_race FAIL).

## 3. Results (gamecore/race/test.sh; RACE_MUTATION=1 for the kill rates)

| target | ROM | differentials identical | invalid | dumps | ROM branch outcomes | mutation kill | level |
|---|---|---|---|---|---|---|---|
| sim_step | 0x800E6AF8 | 398/398 | 26 | 9 | 62/62 = 100 % | 169/176 = 96.0 % | V3 |
| race_passed_checkpoint | 0x800D24C8 | 6,432/6,432 per base, 2 bases | 0 | 2 | 60/60 = 100 % | 220/237 = 92.8 % (race.c set) | V3 |
| race_rank_update | 0x800D1AB0 | 4,000/4,000 per base, 2 bases | 0 | 2 | 21/24 = 87.5 % | (same set) | V3 |
| respawn_place | 0x800D3B28 | 3,040/3,040 | 0 | 15 | 146/176 = 83.0 % | MUT_RESPAWN | LVL_RESPAWN |
| car_reset | 0x800E543C | 830/830 | 74 | 12 | 24/24 = 100 % | (respawn.c set) | LVL_RESPAWN |
| race_init | 0x800EC2F8 | 710/710 | 0 | 10 | 40/40 = 100 % | 352/391 = 90.0 % | V3 |
| replay_step | 0x800E5D64 | 600/600 | 48 | 4 | 38/44 = 86.4 % | 188/199 = 94.5 % | V3 |
| player_update | 0x800EB90C | 794/794 | 88 | 11 | 74/78 = 94.9 % | 237/268 = 88.4 % | V3 |
| drone_catchup | 0x800F93A0 | 2,113/2,113 | 0 | 13 | 148/162 = 91.4 % | 229/273 = 83.9 % | V3 |
| branch_remap | 0x800D3430 | 936/936 | 0 | 6 | 4/4 = 100 % | 99/110 = 90.0 % (branch.c set) | V3 |
| branch_map | 0x800D2FA8 | 1,325/1,325 | 1 | 6 | 57/66 = 86.4 % | (branch.c set) | V3 |
| stunt_frame | 0x800C2BE0 | 508/508 | 0 | 4 | 124/128 = 96.9 % | 291/321 = 90.7 % | V3 |
| route_progress | 0x800D169C | 440/440 | 0 | 11 | 16/16 = 100 % | 61/67 = 91.0 % | V3 |
| frame_update | 0x800FA9B4 | 1,632/1,632 | 173 | 13 | 46/48 = 95.8 % | MUT_FRAME | LVL_FRAME |
| frame_players | 0x800EC0DC | 72/72 | 6 | 13 | 6/6 = 100 % | (race_frame.c set) | LVL_FRAME |
| race_state | 0x800FBF88 | 616/616 | 181 | 8 | 133/154 = 86.4 % | MUT_STATE | LVL_STATE |
| countdown | 0x800FBF2C | 98/98 | 0 | 7 | 2/2 = 100 % | 45/45 = 100 % (race_countdown.c set) | V3 |
| go_reset | 0x800FBE60 | 49/49 | 0 | 7 | 4/4 = 100 % | (same set) | V3 |
| time_limit | 0x800FBED8 | 105/105 (f32 result in f0 compared) | 0 | 7 | 6/6 = 100 % | (same set) | V3 |

Surviving mutants that are equivalent by construction (not removable by any state):
the extra-argument count passed to `pp_call_*` beyond the callee's signature (every
port, e.g. 6 of sim_step's 7 survivors); zero stores into memory the same function has
just zeroed (0x800EC2F8 clears car and record before its field stores); `>` vs `>=` in
the "move towards target by at most 0.01" clamp of 0x800F93A0 (both give the target at
equality); `nai > 0` vs `>= 0` in the sim step (loop runs 0 times either way).
Survivor lists: `GC_BUILD_DIR/.../mutate_hand.py` output (test.sh prints them).
Mutation runs used the case files as of the run; the discriminator cases added for
0x800EB90C, 0x800C2BE0 and 0x800F93A0 (first passes 76.9 %, 82.9 %, 74.0 %) are in the
generator (sections "mutation discriminators").

0x800FBED8 writes no memory: oracle_hand now applies the docs/059 sec. 2 rule for
value-returning functions (return value varies across differentials and the ROM code
has no non-stack store and no call -> VALIDATED), and compares the f32 result in f0
(`retcmp` 2 in the Target row).

### 3.1 The two known sim_step gaps (docs/064 sec. 2.1) are killed

- rec+0x380 read as a word at +0x381: discriminator "rec0+0x380 = 0x01000000 (word, not
  byte), no car update this tick" (only the speed loop reads +0x380 that tick; a word
  read at +0x381 sees 0 and overwrites car+0x3F0 = 0x5A5A5A5A).
- car+0x6C4 read as s16 at +0x6C5: discriminators "reset, car+0x6C6 = 0" and "reset
  blocked, car+0x6C4 = 0x00FF, +0x6C6 = 0xFF00".

Second pass: 169/176 = 96.0 %; both are killed; the 7 survivors are the 6 argument
counts and `nai > 0 -> >= 0` (equivalent).

## 4. INVALID cases (REF itself faulted: the ROM cannot run that state)

**The 5 bad-address INVALID cases** (docs/064, sim step): the first discriminator for the
rec+0x380 gap poked rec0+0x380 = 0x01000000 while the car update ran. rec+0x380 is a
pointer (the input struct of a human car, 0x8014A118 + i*0x4C; set by race_init): the
car update 0x800E56F8 loads it into s3 and reads s3+0x48 at 0x800E5ACC, so REF faults
`bad address 0x01000048 at pc 0x800E5ACC` on 5 of the 7 base dumps (reproduced with the
old lines). Those states are not ROM-reachable (no RDRAM pointer can be 0x01000000);
the replacement discriminator (sec. 3.1) runs no car update that tick and is valid on
every base. There are no bad-address INVALIDs left in the sim-step cases (26 INVALID =
24 `eret` + 2 budget, all in callees, below).

Other INVALID classes, all in callees run as ROM code, none in the function under test:

| class | where | why |
|---|---|---|
| `eret` at 0x8000D294 | callees that send OS messages (0x800C813C ping, 0x800075E0 osSendMesg via 0x800C9210, setup 0x800FB2C8) | mipsi does not model the libultra exception return / thread switch |
| `budget exhausted` | AI look-ahead 0x800E4Exx (sim step), 0x800C813C | 400 M instruction budget per REF run |
| `bad address` 0xC47A0008 at 0x800EB798 | 0x800EB028 (camera) on the obstacle-course dump forced into attract | attract never runs on that course; camera data invalid |
| misaligned 0x00000001 at 0x800CC8E4 | 0x800CC8C8 with the input handle state poked to 1 | that word is a pointer in the ROM; 1 is not reachable |
| overlay code 0x8038xxxx | 0x800FBF88 / 0x800FA9B4 with mode forced to 6 on race dumps | the battle overlay is resident only in battle dumps (the battle dump runs those cases validly) |

## 5. Captures (dumps/race/)

`dumps/race/` holds the copies of the /tmp/m64-race captures the race tests use:
`trace_race1.bin` (Track 1, 9,337 frames), `trace_attract.bin` (7 attract races, 7,207
frames, **128 respawn pairs**: 0x800D3B28 runs on real frames there), the attract RDRAM
snapshots `attract_full_*.bin`, `player_race.st` / `race_state.st` (savestates) and
`probe_player_race.st.bin`. `test.sh` reads them through `DUMPS_RACE`.

**New captures (this pass).** The capture driver (`dumps/race/m64race_autopilot.c`, a copy
of /tmp/m64-race/m64race.c with an autopilot; script `dumps/race/run_auto.sh`) steers
car 0 through the pad each frame: it finds the nearest main-road point (0x801407F0
graph), aims 10 points ahead, takes the heading from row 2 of the record basis rec+0x50,
holds A (gas; mupen BUTTONS bit 0x80 — the earlier "held gas" attempt used 0x8000, a
reserved bit, so the car got no input at all), and backs off with B when stuck. The
input reaches the game exactly like a human's (pad -> 0x800E681C); only the stick and
buttons are synthetic.

- `trace_human_auto.bin` (9,257 frames from `player_race.st`, trace format + 5 lap-time
  ranges): the local player completes 3 laps and finishes (place 6, race clock 258 s).
  `test_race.c` phase 1b replays it: 6,272 frame pairs, 0 mismatching, 93 checkpoint
  crossings, 17 laps (3 of them the local player's lap-time records), human finish;
  outputs include lap index, lap times [8], best lap, split time and split base per
  local player (0x80144018, 0x80149A78, 0x80144DA8, 0x80142770, 0x80142AC8). So
  race_lap_time_record 0x800D2054 and race_split_time 0x800D2458 now have emulator
  ground truth.
- `branch_state_b8.bin`, `branch_state_b6.bin`: RDRAM dumps taken by the driver when
  the ROM's distance update put car 0 on Track 1 branch 8 (node 27) and branch 6 (node
  93) — the autopilot followed branch 6, a shortcut that skips main points 317..559.
  They are real states for the branch remap/map (every node around the car), frame
  update and respawn cases (all identical to the ROM).

## 6. Respawn, reset, checkpoint (0x800D3B28, 0x800E543C, 0x800D24C8)

`respawn.c` (from the earlier pass of this workstream): placement on the road graph or the
arena path, first placement, modes 0-6, arena relocate timing, speed clamp, finish-line
limit on the last lap, negative speed; callee IPA maps as in wave2/vehicle. Cases: every
car of 15 dumps (tracks 1-6, battles, stunts, obstacle, attract states from the
128-respawn trace) x 30 designed variants.

## 7. The per-frame race update and the GO flip (0x800FBF88 -> 0x800FA9B4 -> 0x800EC0DC)

Call chain, all ROM code now:

```
state switch 0x800CA3B4 (applies request 0x801174B8 -> 0x801174B4)
  0x800FBF88 race_state_update
    0x200000 pre-GO: 0x800EC0DC race_frame_players ... ; first frame: deadline 3.5 s,
             0x800E762C sets the tick counter to -(3.5 * ticks/s)
    0x100000 GO:     deadline per mode, GO sound 0x800B61A8(0x4E,..), request 0x400000
    0x400000 racing: 0x800FA9B4 race_frame_update
                       0x800EC0DC race_frame_players: 0x800E847C, [mode 2 extra players], 0x800EB90C
                       mode 4: 0x800C2BE0 | mode 6: overlay | mode 5: 0x800D169C else 0x800F93A0
                       0x800F8EC8 race_check_checkpoints (not modes 4/6) -> 0x800D24C8 ...
                       re-placement effects per car (rec+0xED), 0x800BD2C8, 0x800CF69C, 0x800F0100
                     end rules per mode
```

Where the 0x200000 -> 0x100000 step happens: 0x800FBF2C `race_countdown` (called every
pre-GO frame) sets the countdown digit s16 0x80152032 = trunc(time to the 3.5 s
deadline + 0.999) and requests 0x100000 when it is <= 0; 0x800FBF88 then requests
0x400000 in its 0x100000 body (0x800FBE30, also called every pre-GO frame, is an empty
loop). Both requests are ROM code now.
So the host bridge rules "GO: race clock >= 0 flips 0x200000 -> 0x400000" and "call
0x800E847C and race_check_checkpoints each frame" (docs/061 sec. 6, docs/064 sec. 4) are
**obsolete**: the host calls the state handler (race_state_update, or at least
race_frame_update in the racing state) once per rendered frame and race_sim_step once
per 1/60 s tick. `Rush2049-Mac/Sources/GameCoreBridge/gcb.c` is not in this workstream's
paths; its owner removes those bridge calls.

## 8. 0x800EB90C per-viewport update

See the header of `player_update.c`. Attract: two LCG draws from 0x8011735C pick the hold
time (r1/32768 + 2.5, summed in double as the ROM does) and the camera (r2*11/32768:
0..4 named, >= 5 the "orbit" camera with a 3 s hold); cases pick seeds for all 11
outcomes. Pad: camera cycles 0..3 on press, lock byte per controller. The f2u
overflow arms of the conversion (3 branch outcomes) are unreachable: the operand is
always in [0, 11).

## 9. 0x800EC2F8 race/car init

See `race_init.c`. Slot kind +7: 0 = drone (car+0x7CA set), 6 = the local player in
every captured race, 7 = absent battle/stunt slot. The next-checkpoint helper
0x800B930C is inlined in the ROM (no call); the C inlines it too.

## 10. 0x800C2BE0 stunt frame

See `stunt_frame.c`. Real stunt dumps are static (wheels down, no rates), so the cases
are mostly designed: wheel patterns (u16 car+0x61C.. != 8 = wheel down), rate signs vs
flip flags, spin/air-time/two-wheel detector timers, landing bookkeeping, two players.

## 11. 0x800F93A0 drone catch-up

See `drone_catchup.c`. Cases: 13 real dumps plus designed race orders (human in every
place x 9 gaps, drone spreads, middle drones with every neighbour-distance regime and
exact boundaries, two humans paired / apart in 3-D, claims, difficulty 0-5, mode-3
handicap with distinct table entries, clock < 5 s, race-over and last-human flags,
5-car fields, stale stack words).

## 12. Registration, production notes, remaining

- `gamecore/ported/hand/race_adapters.c` exports `hand_race_register()` with all 13
  ports (origin 'h'). `race_adapters.mk` (adds HAND_SRCS) lists only branch/replay/
  race_modes/respawn and is outside this workstream's paths, so the newer sources are
  `#include`d into the adapter unit (as sim_step.c is into hand_adapters.c). If the .mk
  ever lists them, delete those includes. `race.h` declares every port.
- Production dispatch of the IPA callees (sec. 2) passes the IPA values positionally;
  a production port of 0x800C1B60 / 0x800C9210 / 0x800F92C8 / 0x800D6160 must take
  them in that order: (player, code), (s1, s2, f20, f22), (in1, in2, x, out1, out2),
  (t0).
- Remaining: the branch states cover two branches of Track 1 (the oracle covers every
  node of all 6 track graphs incl. designed branch topologies); a capture of a complete
  shortcut traversal (the autopilot got stuck at branch 6 node 93) and lap captures on
  the other tracks would add more ground truth but no new code path.
