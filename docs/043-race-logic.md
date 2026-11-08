# 043 — Race logic decompiled: checkpoints, laps, distance, placing, finish

M2 of doc 040. The race standings of San Francisco Rush 2049 now come from
decompiled ROM code in `gamecore/race/` (C11, RDRAM-mirror pattern), and
they reproduce the emulator **bit for bit, frame by frame**, on 7 races over
6 tracks. Code: `gamecore/race/race.{h,c}`; test: `gamecore/race/test.sh`;
tools: `tools/race/`; status table: `gamecore/race/STATUS.md`.

## 1. The doc-032 entry points were not race logic

Doc 032 guessed that race logic sat behind 0x800D4D84 and 0x800E05F0, called
from the per-car "driver tail". Disassembly (resident code read from
`/tmp/m64ctl/rdram_race2_true.bin`; the main segment is compressed in the
ROM) says otherwise:

| addr | what it really is |
|---|---|
| 0x800D4D84 (120 B) | per-car state snapshot: car+0x734 = car+0x214, car+0x740 = vel(+0x220) * car+0x7F4, car+0x74C = pos. 0x800D4DFC copies it on to car+0x794, and 0x800E847C copies that into the race record's position. It feeds race logic but is not race logic. Decompiled as `race_car_snapshot` and validated anyway (§4). |
| 0x800E05F0 (1328 B) | per-car **engine/tyre sound** update (the SFRush2049-decomp wave-12 "mode-select keystone" is mis-named: its `MODE(model)` is car+0x7CC, the human/AI kind byte). Audio subsystem, not decompiled here. |
| car+0x7E0 (s16) | written by the AI driver 0x800E4B58 (0x800E539C..0x800E53E8): 1 when the AI has been off its route too long (race clock − AI+0x20 > threshold and route index ≥ 0xB, or \|AI+0\|/\|AI+4\| > 100). Read by 0x800CF69C. An AI stuck/recover flag, not a race-mode field. |
| "driver tail" 0x800E4B58 | the AI think function; the per-car update is 0x800E56F8 (called twice from the sim step 0x800E6AF8). |

Also: the doc-016 "minimap path table @ 0x8034A13C" is the **road graph's
branch table** (16-byte records: type, next branch s8 @+4, rejoin node u16
@+6, node count u16 @+0xA, node array ptr @+0xC) for the Track 1 load in that
dump; the "nxt" pointers are the branch node arrays.

## 2. Where race logic really lives (found from data, then code)

Method (A.2 rule 6, observe first): scanned the 30-frame attract windows
(`/tmp/m64ctl/play/win_*.bin`) for fields that behave like counters and
permutations. Places turned up in a 0x3B8-stride per-player record array at
**0x80152818** (+0xEE), checkpoint indices at **car+0x7E2/+0x7E4**. Store
scans for those offsets (`tools/race/offs.py`) found the writers; call-site
scans (`tools/race/xref.py`) gave the graph:

```
sim thread 0x800E7808 -> 0x800E6AF8 sim_step (race clock fragment, per-car updates)
... 0x800FB2C8 -> 0x800FA9B4 race frame (records <- cars via 0x800EC0DC/0x800E847C)
      -> 0x800F8EC8 race_check_checkpoints        (per tick, all players)
           -> 0x800D24C8 race_passed_checkpoint
                -> 0x800D2458 race_split_time      (local player)
                -> 0x800D2054 race_lap_time_record (human slots)
                -> 0x800D1CE0 race_finish_place -> 0x800D1AB0
           -> 0x800ECC18 race_distance_update
                -> 0x800CF604, 0x800B9F60, 0x80098A54, 0x800BA00C, (0x800D3430)
           -> 0x800D1AB0 race_rank_update
```

### Data layout (all verified by the replays in §4)

- **Checkpoint track header @ 0x80151CE8** (s16): +0 track id (15 = T1),
  +2 loop checkpoint, +4 finish checkpoint, +6 arming checkpoint, +8 count.
- **Checkpoint entries @ 0x80151CF4**, 0x50 stride: +0 pos f32[3], +0xC plane
  normal f32[3], +0x18 radius² s32 (x/z), +0x22 road node s16, +0x4C segment
  length to the next checkpoint f32. (The ROM addresses node/length as
  header+c*0x50+0x2E / +0x58, which is why a naive read gets them wrong.)
  T1 has 6 checkpoints, finish = 0; the six segment lengths sum to the lap
  length 12,847.2 ft (0x801543AC).
- **Car fields**: +0x7C6 slot, +0x7CC kind (2 human, 1 AI), +0x7DC lap
  counting armed, +0x7E2 last cp, +0x7E4 next cp, +0x7E8 laps (s8), +0x7E9
  side of the next plane (±1), +0x7EA/+0x7EB done flags, +0x6C4 respawn
  state (−1 = driving), +0x640 crash flag.
- **Race record** (0x80152818 + slot*0x3B8): +4 race time, +8 position,
  +0xEE place (0 = first), +0xEF locked (1 = finished), +0xF0 finish time,
  +0xFA/+0xFC/+0xFE road branch / nearest node / last accepted main node,
  +0x100 race distance (the ranking key), +0x108 odometer, +0x359 "out".
- **Road graph @ 0x801407F0**: u16 node count, ptr to s16 xyz nodes (6 B),
  u8 branch count, ptr to branch table (track data; T1 651 nodes, 10 branches).
- Globals: 0x80152744 cars, 0x801543CA players, 0x80152734 laps to win,
  0x8014A110 game mode (1 = no race logic), 0x801174B4 debug word (**bit 3 =
  lap counting off; 0x8 in attract demos**, 0x400000 in a real race),
  0x801543CC race clock, 0x8002EB94 tick length 1/30.

### What the code does

- **Checkpoint test** (0x800F8EC8): per player, odometer += |Δpos|; signed
  distance to the next checkpoint plane; when the sign flips and the car is
  inside the x/z radius, the crossing time is interpolated inside the tick
  (`t = time − dt·dot/(dot − prev_dot)`) and 0x800D24C8 runs. Players in
  respawn (car+0x6C4 ≠ −1, record+0x358 ≠ 0) are skipped.
- **Passed checkpoint** (0x800D24C8): last = next; next = last+1 (wrap to the
  loop checkpoint); crossing the finish checkpoint with lap counting armed
  (and debug bit 3 clear, mode ≠ 1) adds a lap; passing the arming checkpoint
  arms it. Completing the last lap calls the finish placer. The local player
  additionally gets split time, final-lap flag, "N laps to go" banner and
  place-dependent finish announcer (sfx 0x40/0x44/0x43/0x41, 0x4A final lap).
- **Distance** (0x800ECC18): nearest road node (5 nodes ahead of the last
  one; wider searches only while the best squared distance > 10,000 /
  40,000), accepted only inside the current checkpoint segment; distance =
  completed laps (first lap 0x80152800 + (laps−1)·lap length) + checkpoint
  segment lengths passed + horizontal road length from the last checkpoint's
  node + projection of the car on the node direction.
- **Placing** (0x800D1AB0): selection sort of unlocked cars by `(int)distance`
  behind the locked (finished) ones. Ties keep the earlier list entry: the
  comparison is a strict `slt` (0x800D1C40), and that is what decides ties
  (the attract data has equal truncated distances; changing `<` to `<=`
  fails the replay). The ROM swaps with a triple XOR (0x800D1CA0..0x800D1CD4)
  which zeroes list[i] when best == i; list[i] is never read again and the
  list is a stack local, so this has **no observable effect**. The C keeps
  the XOR form to mirror the disassembly, but no test can or does validate
  it (a plain-swap mutation survives everything, see §4a). An earlier
  version of this doc claimed the XOR quirk was validated; that was wrong.
- **Finish** (0x800D1CE0): lock, record finish time, bubble-sort all locked
  slots by finish time, assign places, re-rank the rest.
- **Race clock**: `ticks++; clock = ticks · (1/60)` while 0x801525F0 ≠ 0; the
  captures show 2 ticks per frame callback while the race logic runs once per
  frame (1/30 s tick for the crossing interpolation).

## 3. Ground truth captured for this work

The existing windows are 30 frames apart — not enough to replay a tick. A
copy of the headless harness, re-pathed to `/tmp/m64-race` (sources in
`tools/race/emu/`), appends the race-relevant RDRAM every frame:

- `trace_race1.bin`: `player_race.st` loaded, run unthrottled for 9,337
  frames — a full Track 1 race, 6 cars, 3 laps; 5 AI cars finish
  (places 0-4 locked), the idle human player is respawned periodically.
- `trace_attract.bin`: 7,207 frames from boot = 7 attract demo races on
  tracks 15, 24, 25, 26, 27, 33 (and 15 again). A second boot run with full
  8 MB dumps at one frame per race gives each track's road graph; the two
  runs are identical by emulator frame number (143 sampled frames).

`tools/race/make_fixture.py` cuts the frame pairs where any race output
changes (+ every 40th pair as a control) and the per-track road graphs into
`gamecore/race/fixtures/{race1,attract}_events.fix` (1.4 MB each), so the
test runs without /tmp.

## 4. Validation (gamecore/race/test.sh)

Replay of each consecutive frame pair (k−1, k): load frame k, put back k−1's
value of every field the decompiled code writes, run
`race_check_checkpoints()` once (which runs the decompiled distance and rank
code), require every written field to equal frame k **bit for bit**.

| dataset | pairs replayed | crossings | laps | finishes | mismatches |
|---|---|---|---|---|---|
| T1 race, full trace | 9,038 | 76 | 15 | 5 | **0** |
| 7 attract races (6 tracks), full trace | 5,598 | 78 | 0 (demo: bit 3) | 0 | **0** |

Plus, every running frame: `race_rank_update` places (15,070 frames, 0
mismatches); race clock = ticks/60 (15,062 pairs, 0); `race_car_snapshot`
car+0x734..0x757 (90,372 car-frames, 0); `race_record_init` init-owned fields
at all 7 race starts (0). Fixture-only runs reproduce the same results on the
kept pairs (test prints `SKIP` for the full traces when /tmp is gone).

Excluded and reported, not hidden: **respawn/crash pairs** (298 + 128),
where record+0x358, car+0x6C4 or car+0x640 change after this tick's race
pass, and the undecompiled respawn re-placement (0x800E543C → 0x800D3B28)
calls 0x800D24C8 itself (24 + 1 of those pairs differ from a plain replay);
race-start/idle pairs (track load, countdown).

What the replay does **not** cover (an independent review, doc 051,
refuted two earlier claims here): (1) the in-race arming write of
0x800D24C8 (car+0x7DC = 1 when an unarmed car passes checkpoint CPH_BEFORE)
never runs: all 7 captured tracks (ids 15, 24, 25, 26, 27, 33) have
CPH_BEFORE = 0, so `race_record_init` arms every car at race start and the
armed byte only "matched" because of that (deleting the in-race write still
passed all 27 replay checks). The replay now prints the number of in-race
arming events in its ground truth (0) instead of claiming the path. (2) the
XOR-swap "tie quirk" (above) is unobservable. Both gaps are handled by §4a.

### 4a. ROM-vs-C oracle (gamecore/race/test/oracle_race.c)

No emulator capture drives the arming path or the human-only branches, so
the original ROM code is run instead: `mipsi` (an R4300 interpreter, copied
from gamecore/battle/test with a page-touch map added) executes 0x800D24C8 /
0x800D1AB0 from a real RDRAM image, the C runs on an identical copy, and
every byte of the touched RDRAM pages plus the sequence and arguments of
every external call (sfx 0x80092360, HUD banner 0x800D197C, formatter
0x800D2128, music get/set 0x80001578/0x8000153C, all hooked on both sides)
must match. Internal callees (0x800D2054, 0x800D2458, 0x800D1CE0, 0x800D1AB0)
run as ROM code inside the 0x800D24C8 cases.

- Base state: `/tmp/m64-race/probe_player_race.st.bin` (player race, Track 1,
  human local player in slot 0). `oracle_race --make <dump> <out>` runs the
  case set with a page-touch map and writes only the touched 4 KB pages:
  `gamecore/race/fixtures/oracle_base.fix` (18 pages, 74 KB). Test mode fails
  on any ROM access outside those pages and on any C write outside them.
- Cases (fixed-seed, identical in make and test mode): an exhaustive arming
  grid (6 cars × CPH_BEFORE 0-5 × next cp 0-5 × armed 0/1 = 432), 6,000
  random full states (finish/loop/arming checkpoints, laps vs laps-to-win
  1-3, game mode 0/1/2, debug bit 3, locked 0/1/−1, out, human/AI slot kind,
  laps-left, sfx enable, music-done, lap tables, distances with ties) and
  4,000 `race_rank_update` states (distances with ties, permuted car→slot
  mapping, locked/out/excluded cars, 1-6 cars).
- Result: 6,432 + 4,000 cases, **0 differ** from the ROM. Coverage counted
  from the matched output: 528 in-race armings, 1,115 lap increments, 196
  finish locks, 1,421 split calls, 188 laps-to-go banners, 79 sfx calls, 14
  music fades, 3,941 rank cases with ties.
- Limit: this validates the C against the ROM code on synthetic states; it
  is not an emulator observation of a track whose arming checkpoint is non-zero
  or of a human completing laps.

`tools/race/mutate_check.sh` builds both tests against mutated copies of
race.c (the source is never edited) and shows each test discriminates:

| mutation | replay | oracle |
|---|---|---|
| in-race arming write deleted | pass | **FAIL** |
| arming compares next cp instead of last cp | pass | **FAIL** |
| rank tie-break `<` → `<=` | **FAIL** | **FAIL** |
| rank triple-XOR → plain swap | pass | pass (unobservable, expected) |
| split display 6.0 s → 5.0 s | pass | **FAIL** |
| best lap not kept | pass | **FAIL** |
| laps-to-go banner id off by one | pass | **FAIL** |

Constraints learned the hard way (each was a failing replay first):
- Inputs written later in the same frame (record+0x358, car+0x640) must not
  be fed to the replay as if the race pass had seen them.
- Debug word bit 3 differs between attract and real races; using the wrong
  dump's value adds phantom laps.
- Checkpoint road node = entry+0x22 (header-relative 0x2E), not entry+0x2E.
- FPU: plain `f32` C with `-ffp-contract=off` matched every float bit
  (odometer sqrt, dot products, road lengths, distance sums); no FMA.

## 5. Constraints for integration (Mac app / other subsystems)

- The functions operate on the gamecore RDRAM mirror at ROM addresses. A host
  integration must keep these fields current each tick: car pos/vel/kind/slot/
  respawn/crash bytes, record position (+8) and time (+4), the checkpoint
  table, road graph, and the globals listed in §2; then call
  `race_check_checkpoints()` once per 1/30 s tick (and `race_clock_tick()`
  twice).
- Callees owned elsewhere are hooks in `race_hooks` (sfx, HUD banner, time
  formatter, music volume, branch remap); unset hooks print a STUB line once.
- Race start: `race_record_init()` covers only 0x800EC270; the surrounding
  race/car init 0x800EC2F8 (sets cp 0/next, car colours, AI kinds, record
  distance/flags…) is not decompiled — an integration must still set last
  cp = 0, next cp = first checkpoint, laps = 0 and the record fields itself
  (labelled stand-in).

## 6. Open items (where this stopped and why)

1. **Respawn re-placement** 0x800E543C → 0x800D3B28 (4,700 B) — it repositions
   a car on the route and calls 0x800D24C8; needed for exact behaviour after
   crashes. Largest remaining race-adjacent function.
2. **Human-only paths have no emulator ground truth**: `race_lap_time_record`
   (0x800D2054), `race_split_time` (0x800D2458), the local-player HUD/sfx
   branch of 0x800D24C8 and the music fade in 0x800D1CE0 now match the ROM
   code on synthetic states (§4a) but were never observed in a capture.
   Likewise the in-race arming path (no captured track has a non-zero
   arming checkpoint). Needs a capture where a human car completes laps and
   one on a track with CPH_BEFORE ≠ 0, if such a track exists.
3. **Branch remap 0x800D3430 → 0x800D2FA8** never ran (no car took a
   shortcut branch in 7 races); stubbed loudly.
4. Race/car init 0x800EC2F8, the second race-tick increment (0x800E5D64),
   HUD place display 0x800F93A0, per-player update 0x800EB90C, other race
   modes (0x800C2BE0 mode 4, 0x800D169C mode 5, ovl2 mode 6).
5. M2's acceptance screenshot (3-lap race in the app vs emulator) is for the
   integration step: Rush2049-Mac was not touched (parallel-safety rule).
