# 068 — Battle completion: last HUD ports, battle rules, production wiring, emulator trace

**Area:** battle mode (docs/047), ovl2 image B + main-image battle handlers.
**Code:** `gamecore/battle/` (`test.sh`, `test/prod.sh`, `STATUS.md`),
registration `gamecore/ported/hand/battle_adapters.c`, archived captures
`dumps/battle/`.

**Bottom line.**

- Image B is now **49/49**: 10 empty functions plus 39 hand ports, all checked
  ROM-vs-C. The main-image battle handlers `0x8010C7F4`, `0x8010C974` and
  `0x8010D3C0` are done too. So are three main-image scoring rules:
  `0x800F7E30`, `0x800F7E70` and `0x800C55E4`.
- The last function, the 7.8 KB per-player weapon HUD callback
  `0x8038AA8C`, is ported. It has **71 cases, 100 % of its ROM branch
  outcomes and 8 dumps**. The two instructions never run are delay-slot
  copies that cannot be reached.
- `gamecore/battle/test.sh` runs **446 differential cases with 0 failures**.
  After them it runs an **emulator-vs-oracle trace over 14 real frames around
  a battle hit, with 0 problems**. The oracle reproduces the emulator's own
  fire frame and hit frame (health 800 -> 400) byte for byte on every battle
  field.
- The production build (`battle_adapters.c` + `battle/prod/bx_ext_pp.c`) has
  **no battle-local stub left**. Every battle external resolves to one of
  four things: a hand port, a generated or override port, a host shim, or an
  oracle-PASS wave-2 port that has not yet been merged into the shared
  registry.
- One stub remains, and it is not a battle callee. It is reached through the
  text engine: `0x800B6788` sits under `0x800B71D4` / `0x800B6BEC`. Its two
  wave-2 ports disagree on the argument order (sec. 4.3). The merge owner has
  to settle that.
- Evidence level (docs/059: V3 = V1 + at least 80 % ROM branch outcomes +
  at least 2 dumps + at least 80 % mutant kill rate):
  - All functions from docs/068 are at V2 or better.
  - `0x8038AA8C` is V3, with a measured kill rate of **82 %** (128/157,
    sec. 8). The three rules are V3 at 100 %.
  - This pass brought ten older docs/047 functions to ≥ 80 % ROM branch
    outcomes on ≥ 2 dumps, mostly to 94–100 %: `0x8038E088`, `0x803914B4`,
    `0x80390D38`, `0x80390B10`, `0x80390F60`, `0x8038F938`, `0x803925D0`,
    `0x8038D798`, `0x8038D498`, and `0x80391490` / `0x803914A8` (second
    dump).
  - Six are still below the bar: `0x8038CB20`, `0x8038DA78`, `0x8038DDDC`,
    `0x8038E114`, `0x8038F568` and `0x8038FCE0`. That is the V2 worklist,
    sec. 8.

## 1. What was ported (docs/068 functions)

| function | addr | size | file | cases | ROM branch outcomes | dumps |
|---|---|---|---|---|---|---|
| per-player weapon HUD callback | 0x8038AA8C | 7,812 | battle_hud3.c | 71 (AA8C_*) | 90/90 = 100 % | 8 |
| scorch placement / race-battle HUD | 0x8038A408 | 1,220 | battle_hud2.c | 29 | 46/48 = 96 % | 8 |
| status icons (carried stack word) | 0x80391650 | 532 | battle_hud2.c | 11 | 18/18 = 100 % | 5 |
| weapon icons (carried stack word) | 0x80391864 | 668 | battle_hud2.c | 13 | 18/18 = 100 % | 5 |
| battle / coin icons | 0x80391B00 | 2,380 | battle_hud2.c | 22 | 68/74 (reachable 68/71 = 96 %) | 8 |
| stunt / score text | 0x80392894 | 1,872 | battle_hud2.c | 11 | 51/58 (reachable 93 %) | 4 |
| health bar (HUD object callback) | 0x80392FE4 | 1,332 | battle_hud2.c | 22 (2 INVALID: ROM FPE) | 24/40 (reachable 24/28 = 86 %) | 4 |
| dropped bomb (main) | 0x8010C974 | 2,636 | battle_main2.c | 21 | 73/86 = 85 % | 3 |
| battle score add (main) | 0x800F7E30 | 64 | battle_rules.c | 4 (RULE_7E30_*) | no branches, 16/16 insns | 4 |
| battle score reset (main) | 0x800F7E70 | 64 | battle_rules.c | 2 | no branches, 16/16 insns | 2 |
| kill credit gate (main) | 0x800C55E4 | 96 | battle_rules.c | 5 | 4/4 = 100 % | 4 |

### 1.1 0x8038AA8C — per-player weapon HUD callback

This callback is installed by `0x8038C910` at player `+0x304`. Its argument
`a0` is the player's HUD record, at player `+0x2F0`. It is called by three
main-image dispatchers:

- `0x800B047C` and `0x800B08A4`, which pass `a1 = 1` every frame;
- `0x800B1FB0`, which passes `a1 = 0` at teardown.

All three ignore `v0`, so the C function returns `void`. The callers were
checked in the disassembly.

What it does:

- **Release.** With `a1 == 0`, or when the car is dead (car `+0x640`), it
  frees the markers: state 1 goes to `0x8038AA14`, state 0 to `0x8038A95C`.
  It then sets weapon 8 and ammo -1, and hides the HUD object.
- **Every frame.** It sets the HUD object colour to player `+0x34C`, with
  alpha raised to at least `0x30` while flag bit 0 is set. It takes the car
  matrix from `0x8008B3A0` and shows the object in the player's viewport
  mask (`1 << pl+0x35C`, when `pl+0x35D < 2`).
- **Weapon change** (the weapon differs from `0x80399118[p]`). The old
  markers are released and the state byte is updated. Then, by weapon:
  - Weapon 0 builds 5 + 1 lock-on markers in `0x80399550 + 0x148*p`, using
    resources `0x80399B40[0..4]` and `0x80399B58` and colour `0x80394884`.
  - Weapon 1 builds 5 markers in `0x80399120 + 0x10C*p` (the block
    `0x8038AA14` releases), coloured FF FF 2B.
  - Weapons 0..7 select HUD icon `0xD8 + kind` through `0x80090770` and the
    mount offset `0x803943A4 + 0x9C*w + 12*model`.
  - Weapon 8 returns.
- **Steady state.** The markers follow the car (mount plus per-kind offset).
  - State 1 has a 1/30 s flash timer. While `pl+0x3A0 >= 5` it rotates,
    scales and shows two random markers. The second is the next index, and
    it wraps to index **1**, not 0. That is ROM behaviour and is covered by
    case `AA8C_s1_wrap`.
  - State 0 runs a ring animation: a step counter, an animation frame from
    `0x80399B08[]`, and timers of 1/30 s and 1/15 s. While `pl+0x3A0 >= 5` it
    restarts with four rotated and scaled markers, then applies the ring
    scale.

**Stack model** (as in docs/068 `battle_hud2.c`). The C function takes `sp`,
the ROM frame address (0x88 bytes). Three words live there:

- `+0x6C` and `+0x70`, the colours passed by address to `0x8008E06C`;
- `+0x80`, the icon id. For a weapon kind >= 9 the ROM reads `+0x80` without
  writing it first, so the C reads the same word. Case
  `AA8C_chg_w9_carry` covers this.

In production the frame is a `PP_FRAME(0x88)` shadow frame
(`battle_adapters.c`).

**Cases** (`test/cases3.c`):

- natural direct calls on 5 dumps;
- captures from the game's own dispatchers: per-frame `0x800B0180`
  (calls 1) and teardown `0x800B1F44`;
- release with state 0, 1 and 2, dead car, and `a1 = 0x10000`, whose low
  half is 0;
- alpha below and above `0x30`;
- the four viewport branches;
- every weapon change 0..9, for players 1 and 2;
- steady state 1: flash, expiry, fire, fire without viewport, wrap through a
  designed LCG seed at `0x8011735C`;
- steady state 0: idle, step, wrap, end, wait, both flashes, fire, second
  frame;
- 14 cases for player 2, which exercise the per-player stride of every
  address.

Each steady case first builds its markers by running the ROM itself on the
dump (`build()`), so the state under test is one the game produces. Then it
dirties the marker positions, so that the follow-the-car stores are visible
to the diff.

### 1.2 Battle rules (main image)

- **Score matrix.** `0x800F7E30(a, b, c)` adds `c` to the s8 cell
  `0x80149428[a][b]` (byte wrap). Its callers are apply_damage on a kill
  (`0x8038D45C`), the hit event (`0x80391510`) and the scoreboard
  (`0x80393820`).
- **Score reset.** `0x800F7E70` clears the matrix and the word `0x8015256C`.
- **Kill credit.** `0x800C55E4` forwards `(s8 src, s8 dst, s8 c)` to the hit
  event `0x803914B4` only in gameplay mode 6 (battle) or 4.

All three have generated ports in `gamecore/ported` at V0 (UNTESTED). The
battle hand ports are V2+ (cases `RULE_*`). Because hand ports are primary,
they now win dispatch.

- **Damage score.** The per-player standings function `0x800E56F8` (an IPA
  function: `s4` = player) turns the last hit into score, adding
  `hit * 100000 / 800`. It then clears the last-hit word `+0x388` (store at
  `0x800E5A94`). It is ported and oracle-PASS in `gamecore/wave2/vehicle`.
  Its parent, the per-frame pass `0x800E6AF8` (1,336 B), has **no port
  anywhere**. That pass also steps physics `0x800E3724` per car and calls
  the AI driver.
- **Win / standings display.** The leaderboard and award readers of the
  matrix, `0x80101904` and `0x80102980` (the world batch), have **NO PORT**.
  The HUD timer reader `0x800FB2C8` is a world hand override.
- **Respawn.** The health and shield pickup respawners are `0x80390D38` and
  `0x80390B10` (docs/047). Car death is car `+0x640 = 1`, set by
  `0x8038D3A4`.

These main-image functions belong to the sim-step and world lanes. They are
listed here as the battle-rules dependency surface.

### 1.3 Battle AI usage: none

Battle mode is gameplay mode 6, and it needs at least 2 human players. The
front-end lock row for 1P has BATTLE locked (docs/047 sec. 1). On every
battle-mode dump the per-frame pass `0x800E6AF8` calls `0x800E56F8` for 2
players and never calls the AI driver `0x800E4B58`:

- `battle_start`, `battle_k2`, `battle_k7`, `fl_k0_007`;
- the hit trace `h_005`.

By contrast, `race_t1` calls `0x800E4B58` 3 times (3 AI cars). So does
`m64-content/battle3_race`, which is gameplay mode 0: a normal race on an
arena track.

The battle code fires weapons only from player input (player `+0x380`). No
battle function is called on behalf of an AI.

## 2. Validation infrastructure added

- **`test/cases3.c`** holds the `0x8038AA8C` and battle-rule cases, with
  table `g_cases3` in `harness.c`.
- **Coverage extents.** `test/fn_extents.inc` now includes `0x800C55E4`,
  `0x800F7E30` and `0x800F7E70`.
- **`harness --trace <prefix> <first> <last>`** checks a per-frame trace
  (sec. 5). It runs as part of `test.sh` and changes its exit code.
  - With `BX_TRACE_OUT=<prefix>` it also writes the REF state for each frame.
- **`test/mutate.py`** now links `cases3.c`. Without it every mutant failed
  to link and the run reported "0/0".

## 3. Removed

`src/bx_ext_stub.c`, `test/link_check.c` (the stub-based "LINK_production"
check) and `src/battle_pending.c` (empty) are gone. The real production build
is checked by `test/prod.sh` (sec. 4).

## 4. Production build: zero battle stubs

### 4.1 Wiring

`gamecore/ported/hand/battle_adapters.c` is a single translation unit:

- It compiles every battle source with `BX_ON_PP` (memory = `gc_rdram`
  through `rt/pp_rt.h`) together with `battle/prod/bx_ext_pp.c`.
- `bx_ext_invoke` → `pp_call`, which picks the first that exists: hand port,
  then generated or override port, then host shim, then loud stub.
- The callee's o32 signature comes from the registry entry.
- `hand_battle_register()` returns 48 PPPortInfo entries, discovered by the
  gatefix Makefile glob. That is all of image B plus the main battle
  handlers and rules, except seven IPA functions that are not registered:
  `0x8038A95C`, `0x8038D200`, `0x8038D328`, `0x8038D498`, `0x8038DA78`,
  `0x8038E088` and `0x8038F938`. Their inputs arrive in s-registers, and
  their only callers are in image B, which is all C.

### 4.2 Resolution (`test/prod.sh`)

`prod.sh` takes every address the battle sources pass to
`ext_call4` / `ext_callN` / `bx_ext_invoke` and prints how it resolves:

| resolution | count | addresses |
|---|---|---|
| hand (battle) | 3 | 0x8038D798; 0x800F7E30, 0x800C55E4 (battle rules, sec. 1.2) |
| generated / override (gamecore/ported) | 50 | 0x8008AE8C … 0x800FEA00 |
| host shim | 2 | 0x80004990 sprintf; 0x800B4360 via the same fcvt call |
| wave-2 oracle-PASS, **pending merge** | 6 | 0x800ADD58 input_deadzone_apply (ui), 0x800AF06C save_write_data (ui), 0x800B3F50 object_bytes_sum_global (ui), 0x800B42F0 object_create (ui), 0x800B71D4 state_utility (loop), 0x800BE078 camera_auto_follow (vehicle) |
| unresolved | **0** | |

The six pending ports are compiled unmodified from their batches' `gen/`
and offered after the hand ports. That models the composition after the
merge. `prod.sh --nowave2` shows the shared library alone, where those six
are the gap.

**The merge must bring these 6 into `gamecore/ported`'s registry** (owner:
gatefix/merge).

### 4.3 Smoke run on 5 real battle dumps

`prod.sh` smoke-runs the battle entry points through `pp_call`:

- frame `0x8038FCE0`, pickups `0x80390F60`;
- the HUD callback for both players;
- HUD functions `0x80391B00`, `0x80391650`, `0x80391864`, `0x803936A8`,
  `0x80393518`, `0x80392894`.

All of them run without faults on all 5 dumps. The only stub calls (6–8 per
dump, 36 in total, which is `prod.sh`'s exit status) are to **`0x800B6788`**, reached as `0x800B71D4` → `0x800B6BEC`
(text engine) → `0x800B6788` (glyph renderer). Two ports of it exist and they
conflict:

- `wave2/musyx/overrides/audio_doppler_calc.c` takes `(s0 = length u16,
  s2 = string pointer)` as its "ii" arguments.
- `wave2/ui/gen/menu_input_process.c` calls it as
  `pp_call_v(0x800B6788, "ii", arg0 = string, (u16)len)`.
- In the ROM, at `0x800B6C3C..0x800B6C44`, `s2 = a0` (the string) and
  `s0 = v0 & 0xFFFF`.

So the two batches swap the arguments. The battle build does not include
either port to hide the gap. The merge owner must make one contract (and the
ui and musyx owners must agree on it) before the battle production build
reaches zero stub calls.

## 5. Emulator trace around a battle hit (end-to-end oracle check)

### 5.1 Capture

`gamecore/battle/test/capture_hit.sh` ran on the private emulator copy
`/tmp/m64-battle`, one instance (tools/battle/emu):

- Start from `battle_start.st`, with P2 holding still (`P2H=0x00`).
- Give P1 weapon kind 0 with ammo 5.
- **One designed edit:** place P2's car (car 1 `+0x22C` position and
  `+0x238` previous position) 60 units ahead on P1's line of fire, during
  the countdown.
- P1 presses Z.
- Dump RDRAM on every VI frame.

`test/hit_scan.py` lists the battle fields frame by frame:

- `h_003 -> h_004`: shot fired. The projectile goes on the active list and
  ammo drops 5 -> 4.
- `h_004 -> h_005`: **hit**. P2's health drops 800 -> 400 and last hit
  becomes 400 (kind-0 damage, matching docs/047).
- `h_005 -> h_006`: the projectile is released and last hit is cleared.

Frames 0..14 are archived in `dumps/battle/hit_k0/` (18 MB, gz) with a
README.

### 5.2 Check (`harness --trace battle/hit_k0/h 0 14`)

For each frame n, the trace starts from state n. It then takes from frame
n+1 the inputs the game computes *before* the battle code in that frame:

- the clock words `0x8002EB90` / `0x8002EB94`;
- the controller records `0x8014A118` (4 × 0x4C);
- the two car records;
- the player position / matrix words (`+0x0..0x50`).

It runs the main standings pass `0x800E6AF8` as ROM on both sides, like any
external. Then the battle frame runs twice, as ROM in mipsi (REF) and as C
(CAND): `0x8038FCE0`, `0x80390F60`, `0x8038AA8C` p0 and `0x8038AA8C` p1.

Results:

1. REF vs CAND over all 8 MB: **identical on all 14 frames** (476–1,200
   bytes written per frame).
2. REF vs the emulator's frame n+1 on the battle fields (player
   weapon/ammo/health/last-hit/flags, HUD state, projectile list heads,
   projectile pool): **matches on all 14 frames**. That includes the fire
   frame (the 74-byte projectile record) and the hit frame.

**What the first versions showed.** Without the inputs from n+1, the fire
was missed. Without car state from n+1, the projectile's contact point was
off by 0.23 units, because physics runs before the battle code. Without the
standings pass, last hit was never cleared, because `0x800E56F8` clears it at
the start of the next frame. Each of these is a fact about frame ordering,
recorded here.

## 6. Battle score / win / respawn rules, summarised

- **Damage.** `0x8038D3A4` (docs/047 sec. 4):
  - It skips a dead car, the same car and the same team.
  - It writes health and last hit.
  - On a kill it sets car `+0x640 = 1` and calls
    `0x800C55E4(src car, dst car, 1)`, which in modes 4/6 calls
    `0x803914B4`. That updates the score matrix (`0x800F7E30`) and the
    hit-marker ring `0x80395E70`.
- **Damage to score.** Each frame, `0x800E56F8` (inside `0x800E6AF8`, before
  the battle code) adds `last_hit * 100000 / 800` to the player's standings
  value, plus 100000 when `s5 == pl+0x358`. It then compares the total
  against the 36-entry table `0x801163F8` and clears last hit. Shown by the
  trace in sec. 5.
- **Display.** The scoreboard and hit markers come from `0x803936A8`, the
  ammo counters from `0x80393518`. Leaderboard and award are `0x80101904` /
  `0x80102980`, which have no port (world).
- **Respawn of pickups.** `0x80390D38` (health) and `0x80390B10` (shield),
  driven by `0x80390F60`.

## 7. No invented behaviour

- **`0x8038D054`** used to return 0.0 for spawn types > 3, where the ROM
  reads its uninitialised stack word `sp+0x18`. The game's only caller,
  `0x803907E0`, passes 0/1/2, so the path cannot be reached. The port now
  stops loudly there (`bx_fault`) instead of inventing a value.
- **`0x8038AA8C`.** For weapon >= 9 it reads `sp+0x80` exactly where the ROM
  does (sec. 1.1).

## 8. Evidence level and worklist

**V2+** means ROM branch outcomes ≥ 80 % (reachable) on ≥ 2 dumps. 39 of the 45 non-empty
validated functions meet it:

- every function in sec. 1;
- `0x8010C7F4`, `0x8010D3C0`, `0x8038A8CC`, `0x8038A95C`, `0x8038AA14`,
  `0x8038C910`, `0x8038CA24`, `0x8038D054`, `0x8038D1A8`, `0x8038D200`,
  `0x8038D328`, `0x8038D3A4`, `0x803908D0`, `0x8039133C`, `0x8039244C`,
  `0x80393518`, `0x803936A8`;
- these, brought up in this pass (cases in `test/cases3.c`):

| function | before | now |
|---|---|---|
| 0x8038E088 | 50 % | 100 % |
| 0x803914B4 | 50 % | 100 % |
| 0x80390D38 | 50 % | 100 % (designed LCG seeds for the slot probe) |
| 0x80390B10 | 50 % | 100 % |
| 0x80390F60 | 55 % | 98 % |
| 0x8038F938 | 79 % | 95 % |
| 0x803925D0 | 77 % | 91 % |
| 0x8038D798 | 69 % | 94 % |
| 0x8038D498 | 67 % on 1 dump | 100 % on 2 dumps |
| 0x80391490 / 0x803914A8 | 1 dump | 3 dumps |

**Mutation (V3)** uses `test/mutate.py`, a seeded sample with `--per 160 --seed 7`.

| function | killed |
|---|---|
| 0x8038AA8C | **128/157 = 82 % → V3** |
| 0x800F7E30 | 7/7 |
| 0x800F7E70 | 10/10 |
| 0x800C55E4 | 9/9 |
| 0x8010C7F4 | 93/97 = 96 % → V3 (`b_8010C7F4_mine_trigger`, cases C7F4_*, batch 12; designed states batch 15 lane G, test/cases4.c: was 64/97; 4 survivors = scratch sizes 12 -> 11 / 13, equivalent) |
| 0x8010C974 | 133/160 = 83 % → V3 (`b_8010C974_bomb`, cases C974_*, batch 12) |
| 0x8010D3C0 | 129/147 = 88 % → V3 (`b_8010D3C0_pickup`, cases D3C0_*, batch 12) |
| 0x8038A408 | 135/158 = 85 % → V3 (`b_8038A408_scorch_place`, cases 8A408_*, batch 12) |
| 0x8038A8CC | 17/17 = 100 % → V3 (`b_8038A8CC_scorch_reset`, cases A8CC_*, batch 12) |
| 0x8038A95C | 34/34 = 100 % → V3 (`b_8038A95C_hud_release`, cases A95C_*, batch 12; +0x104 arm cases batch 15 lane G, test/cases4.c: was 21/34) |
| 0x8038AA14 | 14/14 = 100 % → V3 (`b_8038AA14_lock_release`, cases AA14_*, batch 12; first / last slot cases batch 15 lane G: was 11/14) |
| 0x8038C910 | 60/72 = 83 % → V3 (`b_8038C910_hud_attach`, cases C910_*, batch 12) |
| 0x8038CA24 | 80/86 = 93 % → V3 (`b_8038CA24_player_battle_reset`, cases CA24_*, batch 12) |
| 0x8038D054 | 121/136 = 89 % → V3 (`b_8038D054_spawn_particle`, cases D054_*, batch 12) |
| 0x8038D1A8 | 20/20 = 100 % → V3 (`b_8038D1A8_init_fx_pools`, cases D1A8_*, batch 12) |
| 0x8038D200 | 109/117 = 93 % → V3 (`b_8038D200_place_object`, cases D200_*, batch 12) |
| 0x8038D328 | 16/16 = 100 % → V3 (`b_8038D328_fx_create`, cases D328_*, batch 12) |
| 0x8038D3A4 | 33/40 = 82 % → V3 (`b_8038D3A4_apply_damage`, cases D3A4_*, batch 12) |
| 0x8038D498 | 154/158 = 97 % → V3 (`b_8038D498_sonic_ring`, cases D498_*, batch 12; exact-geometry cases batch 15 lane G: was 123/158; survivors = 3 scratch sizes (equivalent) + the `o - 4` operand read of the C-only scratch buffer) |
| 0x8038D798 | 95/106 = 90 % → V3 (`b_8038D798_radial_damage`, cases D798_*, batch 13 lane C, docs/097) |
| 0x8038E088 | 13/13 = 100 % → V3 (`b_8038E088_wrec_release_fx`, cases E088_*, batch 12) |
| 0x8038F938 | 138/159 = 87 % → V3 (`b_8038F938_status_fx`, cases F938_*, batch 12) |
| 0x803908D0 | 119/137 = 87 % → V3 (`b_803908D0_battle_init`, cases 908D0_*, batch 13 lane C; bank-count / bank-0 cases batch 15 lane G: was 107/137; 18 survivors equivalent, see below) |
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
| 0x8038CB20 | 149/158 = 94 % → V3 (`b_8038CB20`, cases CB20_*, batch 13 lane C, docs/097) |
| 0x8038DA78 | 143/156 = 92 % → V3 (`b_8038DA78_sweep_hit`, cases DA78_*, batch 13 lane C, docs/097) |
| 0x8038DDDC | 111/117 = 95 % → V3 (`b_8038DDDC_homing_steer`, cases DDDC_*, batch 13 lane C, docs/097) |
| 0x8038E114 | 135/155 = 87 % → V3 (`b_8038E114_weapons_update`, cases E114_*, batch 13 lane C, docs/097) |
| 0x8038F568 | 144/158 = 91 % → V3 (`b_8038F568_auto_aim`, cases F568_*, batch 13 lane C, docs/097) |
| 0x8038FCE0 | 150/158 = 95 % → V3 (`b_8038FCE0_battle_frame`, cases FCE0_*, batch 13 lane C, docs/097) |

**Batch 15 lane G** (test/cases4.c, 22 cases; mutate.py `--per 160 --seed 7`) moved the last five
V2 rows above to V3. Each case starts from a real capture with written edits applied to both sides:

- `0x8038A95C`: `fl_k0_007` is the one capture whose HUD has a live +0x104 handle, so the
  release / -1 / +0x139 := 0xFF arm runs (P0, and the same handles moved to P1). The bytes that
  off-by-one and negated-offset stores would hit are not 0xFF there.
- `0x8038AA14`: live handles in player 1's lock-on slots 0 and 4 only (loop ends; p*268 vs p/268).
- `0x8010C7F4`: P1's frame row 2 set to a unit axis, P1 position and blast point exact binary
  values, so out.z is exactly 0 (front, tests `0 <=`) or a small negative for which every wrong
  operand gives z >= 0. Owner poison: bytes +0x64, +0x66, obj-0x65 := 1 (= the victim), so a wrong
  owner offset makes source == victim. Flag byte +4 gets bit 0 (catches mask 0xFFFC).
- `0x8038D498`: ring centre and the target placed so d2 == R*R == 9 exactly, with the direction
  exactly on an axis (then the one-ulp changes of 330000 / 66000 are exact), tier 1 (r = 0.75,
  the 800-damage tier no capture reached), health 2000, an identity frame, nonzero car impulse
  words, car +0x140 = -0.0 (catches the dropped store), hit mask bit 2 << car, owner-byte poison
  (+3, +5, rec-4 := the target), and counts 0 / 1 with the owner moved to P1. The `o - 4` operand
  survivor reads the word before the C's 12-byte impulse buffer, which lives in C-only scratch above
  RDRAM (the ROM keeps the buffer in its frame); it is left alive rather than poisoning memory only
  one side has.
- `0x803908D0`: D_80140BDC is the **resource bank count** (46 in the battle captures), not a
  language. Both lookups scan banks first..last with last clamped to BDC-1 when last >= BDC, and
  every name lives in bank 34. BDC = 35 makes bank 34 the last bank (catches last = BDC-2, and,
  with the neighbour byte 0x80140BDD := 10, a count read from BDD). Bank 34's entries copied into
  bank 0 catch a first / lo of 1.

Remaining survivors, all equivalent:

- scratch sizes 12 -> 11 / 13 (7, in C7F4 and D498): `bx_scratch_alloc` rounds to 16.
- 0x803908D0 (18): `(s8)(BDC-1) + 1` and `- 0` (8) give last >= BDC, which the callees clamp to
  BDC-1 (for BDC >= 128 or 0 the true value is negative and also clamps). The 0x80092E2C
  `complain` flag (2) only guards a DEBUG_PRINT compiled out of the byte-matched callee, and the
  0x800B24EC err argument 1 -> 0 / 2 (4) selects empty branches. Loop bounds (4): the extra
  0x80399B40 slot of the first loop is rewritten with the same lookup by the second loop, and
  limits +-1 on the 4-byte strides visit the same slots.

For `0x8038AA8C`, an earlier run without the player-2 cases killed 80 %.
Most of its surviving mutants are equivalent:

- The creation-time marker positions are dead stores, rewritten by the
  follow-the-car pass in the same call.
- Recomputed record addresses do not change anything.
- `-1` versus `-2` as the parent argument of `0x8008E398` makes no
  difference.
- `1` versus `2` as the boolean argument of `0x8008AE8C` makes no
  difference.

Mutation has **not** been run on the other docs/068 HUD functions or on the
docs/047 set in this pass. They are V2 until it is.

**Still below 80 % branch outcomes (V1, the worklist).** Empty since batch 13 (lane C, docs/097): the six former rows (0x8038CB20 98 %, 0x8038DA78 100 %, 0x8038DDDC 100 %, 0x8038E114 91 %, 0x8038F568 100 %, 0x8038FCE0 96 % branch outcomes on designed states) are in the mutation table above.

| function | branch outcomes | missing outcomes |
|---|---|---|

`BX_COV_DETAIL=1 ./test.sh <prefix>` lists the missing outcomes.

The ROM-vs-C check of these six on real frames is still complete: every
case is byte-identical, and the 14-frame trace runs `0x8038FCE0` /
`0x8038E114` on every frame. What is missing is designed states for
branches no capture reaches yet.

## 9. How to run

```
gamecore/battle/test.sh                       # 446 cases + coverage + 14-frame emulator trace
gamecore/battle/test.sh AA8C                  # one prefix
BX_COV_DETAIL=1 gamecore/battle/test.sh AA8C  # uncovered branch outcomes
GC_BUILD_DIR=/tmp/battle-build gamecore/battle/test/prod.sh   # production resolution + smoke
python3 gamecore/battle/test/mutate.py b_8038AA8C_player_hud AA8C --per 160 --seed 7
gamecore/battle/test/capture_hit.sh 0 90 0.5 0x00 <P2 pos 12-byte hex>   # with P2H=0x00
```
