# 064 — racebattle: the sim step 0x800E6AF8 decompiled (V3), and what is left

Workstream "racebattle" (owned paths: `gamecore/race/`, `gamecore/battle/`,
`gamecore/physics/`, `gamecore/ai/`, `gamecore/ported/hand/`, this doc).
Ground rules: docs/040, docs/056 sec. 9 (V3 for everything, no stubs, no
ROM-derived data compiled in), docs/058/059 (port pipeline, evidence levels),
docs/061 (app bridge).

**Status in one line.** Item (a) of the task is done: the per-tick sim step
0x800E6AF8 is hand-decompiled, validated at **V3** against the ROM with the mipsi
oracle (real states + designed perturbations, 100 % ROM branch-outcome coverage,
mutation kill rate ≥ 80 %), and registered as a hand adapter. Items (b)–(f) are
**not done in this pass**; sec. 5 lists each one with where it stands.

## 1. The function

`gamecore/race/sim_step.c` — `void race_sim_step(void)`, 1,336 ROM bytes, on the
RDRAM mirror (`ported/rt/pp_rt.h` accessors), callees through `pp_call`
(validation: ROM in mipsi; production: the registered C port or a loud stub).
The tick length is read from the mirror (0x8002AFB8), not compiled in; the only
literals are immediates of the ROM code itself (strides, mode numbers, 10.0f).

What it does each tick (the ROM's sim thread 0x800E7808 calls it; ticks advance
by 2 per rendered frame in every capture, i.e. 60 Hz sim under 30 fps video):

1. **Gate**: game state 0x801174B4 & 0x00600008 (pre-GO 0x200000, in race
   0x400000, attract 0x8) and run flag u16 0x801525F0.
2. **Clock**: ticks 0x80143FF4 += 1; race clock 0x801543CC = ticks × tick_len.
3. **Speed**: for each of 6 records with rec+0x380 == 0 and car+0x7CA == 0:
   car+0x3F0 = |velocity +0x788..0x790|.
4. **Input**: 0x800E681C (car controls, gamecore/input).
5. **Local players** (count s16 0x80153FD2, player struct 0x8014A118 + p×0x4C):
   - timebase: mode 0x8014A110 == 2 (replay playback): n = 0x800E5D64(p, &dt);
     n < 0 skips the player; +0x710 += 1, +0x718 = dt, +0x714 = +0x710 × dt; the
     car is stepped twice when n > 0. Other modes: +0x718 = (ticks − +0x710) ×
     tick_len, +0x710 = ticks, +0x714 = race clock.
   - 0x800E5C9C(car) (auto clutch: writes car+0x724 from rpm/throttle).
   - **reset request**: car+0x732 (set by 0x800E681C from the pad, or by the replay
     reader) && (mode != 6 || car+0x640) && state 0x400000 && car+0x6C4 == −1 &&
     rec+0xEF == 0 && rec+0x359 == 0 && 0x8013FECB == 0 && (0x80142760 == 0 ||
     (speed < 10 && rec+0x358 == 0)) → mode 4: 0x800C3578(p); car+0x6CC = 1;
     0x800C54F0(car, 0) (starts the respawn).
   - rec+0x359 < 2 → 0x800E56F8 (car update, IPA: car index in s4) else 0x800CED3C(car).
6. **AI round-robin**: column s16 0x80153F24 += 1 in row s16 0x80153E84 of the
   s16[3] table 0x80120E74 (−1 wraps to column 0, row s16 0x80153F08). The entry is
   how many AI cars step this tick (row 5 = {2, 3}: 5 AI cars, each every other
   tick). Each takes the next index from s16 0x80152808[cursor s16 0x80153F40]
   (wraps at s16 0x8015274C), gets the non-mode-2 timebase (so its dt is the
   accumulated 2 ticks) and 0x800E56F8 with car+0x7C6 as slot.
7. **Tail**: cursor == 0 → 0x800D5050 (players_race_update); 0x800DEC8C.

## 2. Validation (V3)

Driver: `gamecore/race/test/oracle_hand.c` — same method as the shared
`ported/rt/oracle.c` (docs/059), which cannot test this function because its
loop and its `-x` cross-check need a generated twin and there is none for
0x800E6AF8. One memory (gc_rdram == mipsi_mem); REF = ROM 0x800E6AF8 in mipsi;
CAND = the C with `pp_prefer_ports = 0` so every callee is the ROM callee in
mipsi (isolation); all 8 MB of RDRAM compared; VALIDATED needs ROM writes;
ROM branch-outcome coverage of 0x800E6AF8..0x800E702F accumulated over REF runs.
Run by `gamecore/race/test.sh` (always; `RACE_MUTATION=1` adds the mutation pass).

| evidence | result |
|---|---|
| real states (`test/cases_sim_real.txt`): every dump in dumps/ where the sim step runs — Tracks 1–6, battles 1–8, stunts 1–4, obstacle, pre-GO grids, attract | 80 identical, 1 invalid (REF hits `eret`) |
| designed perturbations (`test/cases_sim_pert.txt`, generator `gen_cases_sim.py`): 47 perturbations × 7 base states — gate/run flag, speed records, 0–3 local players, every reset blocker and the reset itself (pad and poked), modes 4/6, dispatch to 0x800CED3C, mode-2 replay with a synthetic stream (playback off, no stream, n = −1/0/1 → double step), AI schedule (0 AI, negative entry, wrap, cursor wrap), mutation discriminators | 301 identical, 28 invalid (REF budget in the AI look-ahead 0x800E4Exx, `eret`) |
| total | **381/381 identical, ROM wrote bytes in 360 (462,455 bytes)** |
| ROM branch-outcome coverage | **62/62 = 100 %**, instructions 334/334 |
| mutation (`test/mutate_hand.py`, every operator at every code site, equivalent mutants by identical object code) | first pass 162/177 = **91.5 %**; survivors were wide masks (0x600008→9, 0x400000→1, rec+0x380 word→byte), speed < 10 vs ≤ / 9.0, a reset with player car ≠ 0, auto-clutch deletion (0x724 overwritten later by the car update) and harmless argument-count changes; discriminating cases were added for each (sec. "discrim" in the generator). Second-pass number: see sec. 2.1 |

Mode 2 (replay playback) has no capture; its cases build a replay stream at
0x807F0000 (zero in every base dump) and, for n = 1, move the half-speed constant
0x80124494 to 1/30 — the ROM and the C read the same perturbed data.

### 2.1 Second mutation pass

With the discriminators: **168/177 = 94.9 % killed** (2 equivalent by object
code). The 9 survivors: 6 change only the PPArg count passed to `pp_call`
beyond the callee's signature (no behavioural effect), `PP_FRAME` size 0x10 →
0x11 (shadow-frame padding), `nai > 0` → `>= 0` (the loop body runs 0 times
either way: equivalent), and rec+0x380 read as a word at +0x381 (needs a state
with rec+0x380 nonzero only in its top byte AND car+0x7CA == 0; not added yet).

## 3. Registration

- `gamecore/ported/hand/hand_adapters.c`: `race_sim_step` at 0x800E6AF8 (origin
  'h'); `sim_step.c` is compiled into that unit because `ported/Makefile`'s
  `HAND_SRCS` lists only race.c (ported/ outside hand/ is not this workstream's).
- `libgamecore.a` builds `race/sim_step.o` (gamecore/Makefile picks up every
  `gamecore/<subsystem>/*.c`), so the app can call `race_sim_step()` directly or
  through `pp_call(0x800E6AF8)` once its table (gcb.c) includes an entry.

## 4. docs/061 bridge rules: which are obsolete

The app bridge (`Rush2049-Mac/Sources/GameCoreBridge/gcb.c`, not owned here)
invented its sec. 6 rules because 0x800E6AF8 was missing. With the real code:

| bridge rule (docs/061 sec. 6) | real ROM behaviour (sim_step.c) | status |
|---|---|---|
| 1. order: input → every car `0x800E56F8` every frame → players_race_update → 0x800E847C → race_clock_tick → race_check_checkpoints | input → local players (timebase, clutch, reset request, update) → **only 2 or 3 AI cars per tick** (round-robin table) → players_race_update **only when the AI cursor wraps to 0** → 0x800DEC8C. 0x800E847C and race_check_checkpoints are **not** in the sim step (callers in the generated code: 0x800F8EC8 from race_init_helper 0x800EB90C, 0x800E847C from wave-2 `render_viewport_init`) | **obsolete** — call `race_sim_step()` once per 1/60 s tick; the two race calls stay host-side until their real caller (per-player update 0x800EB90C, item (c)) is wired |
| 2. `in_modeltime` +0x718 seeded to 1/60 | +0x718 = (ticks − +0x710) × tick_len (AI: 2/60, they step every other tick); mode 2: replay dt | **obsolete** |
| 3. frame counter +0x710: −1 before GO, +1/frame | +0x710 = the global tick counter 0x80143FF4 (negative before GO, as in the pre-GO dumps: −1..−7) | **obsolete** |
| 4. `lasttime` +0x714 = race clock after each car step | +0x714 = race clock (set before the car update) | **obsolete** (now ROM code; value confirmed) |
| 5. auto clutch 0x800E5C9C for human cars before their update | same, every local player every tick | **obsolete** (now ROM code) |
| (implicit) race_clock_tick once per tick | inside the sim step | **obsolete** |
| GO: race clock ≥ 0 flips state 0x200000 → 0x400000 | not in the sim step (countdown/state code, not ported) | **still a bridge rule** |
| 6. fault guard (longjmp + restore car) | host safety net, not game logic | stays as a dev tool; must never fire on ROM-reachable states |

## 5. Remaining items of the task (not done in this pass)

Status of each function from the shared gate (`gamecore/ported/STATUS.md`,
wave-2 STATUS; levels per docs/059). "Hand port" = what the task asks
(hand-decompiled, own oracle, registered via hand/).

| item | function(s) | current state | to do |
|---|---|---|---|
| (b) respawn | 0x800D3B28 (4,700 B) | override `ported/overrides/stunt_combo_display.c` (misnamed), PASS 34/34 | hand port + designed respawn states (attract trace has 128 respawn pairs: `/tmp/m64-race/trace_attract.bin`, see race/test.sh output) |
| | 0x800E543C (700 B) | wave-2 attempt, PASS 19/19 | hand port |
| | 0x800D24C8 | gamecore/race hand port (docs/043), gate V1 | V3 cases |
| (c) | 0x800EC2F8 race/car init | gen `world_physics_tick` (misnamed) V1 | hand port, V3 |
| | 0x800E5D64 | gen V1 — it is the **mode-2 replay reader**, not a second tick increment (race.h corrected) | V3: the synthetic streams of sec. 2 are a start |
| | 0x800EB90C per-player update | wave-2 attempt PASS 20/20; calls race_check_checkpoints | hand port; then bridge rule 1 remainder goes |
| | 0x800F93A0 | gen `render_large_objects` V2 (5,652 B) | hand port |
| | 0x800D3430 → 0x800D2FA8 branch remap | gen V3 / V1 | shortcut capture (emulator lap taking a branch) still to record |
| | 0x800C2BE0, 0x800D169C | gen V1, V2 | hand ports |
| (d) AI | 0x800E4B58 (2,268 B) + untested AI fns | wave-2 attempt PASS 44/44 | hand port beyond the throttle block |
| (e) physics | phases A–G, wheel_pre_pass, wheel_force, contact_impulse, input_smooth, pre_sub, flag_reset, ground_speed | gen/wave-2 ports V1–V3 (A: 0x800CF06C wave-2; 0x800E1AA0/1540/31D4/CF290/8B3C8/BCEE4 V3) | hand ports + marshalled physics_host adapters |
| (f) battle HUD | 0x8038AA8C (7,812 B), 0x8038A408 (1,220), 0x80391650/864/B00, 0x80392894/2FE4, main 0x8010C974 (2,636) | not decompiled (gamecore/battle/STATUS.md "open") | hand ports; bx_ext externals (docs/047 sec. 5) |
| laps | human-driven lap capture in `/tmp/m64-racebattle/` | not recorded | needs a human at the emulator |

Next step for whoever continues: the `oracle_hand` driver and `mutate_hand.py`
are generic — add a `Target` row, a case generator and the hand `.c`, and the
same gate applies (`gamecore/race/test.sh`).
