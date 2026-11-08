# 023 — Player Input Path: SOLVED (A = Gas)

**Status**: The complete input chain from button press to car physics, validated
live in real player races. *(Corrected: an earlier revision said Z = gas —
that was a stuck-reset artifact; clean-race A/B tests prove A = gas, Z =
reverse.)*

## How we got a real player race

`race_state.st` turned out to be an attract/demo race (player slots zero,
input-independent over its own chaotic evolution). Created a REAL race state:

1. Patched m64ctl + m64ctl-vis with `M64CTL_REALTIME=1` (speed limiter on —
   wall time ≈ game time; unthrottled runs made wall-timed button presses land
   at unpredictable game frames).
2. m64ctl-vis (Rice video) + `shot` command + describe_image to SEE menus.
3. Menu chain navigated headlessly (all defaults!):
   PRESS START → START GAME/PLAYERS=1 → JUST PLAY → SINGLE RACE →
   TRACK 1 / 3 LAPS / FORWARD → ROCKET ZX / AUTOMATIC / NORMAL → countdown.
4. Held gas through GO → saved `/tmp/m64ctl/player_race.st` (car at 127 MPH).
   *(Caution: m64ctl-vis and m64ctl share /tmp/m64ctl — only run one at a
   time, or commands get consumed by the wrong process.)*

## The button word and its encoding

**`[0x8013FED0 + port*4]` = the game's parsed controller button word.**
Empirical map (m64p bit → game bit), PIF bit-reversal + relayout:

| m64p button | m64p val | game word |
|---|---|---|
| START | 0x10 | 0x0001 |
| A | 0x80 | 0x0002 |
| B | 0x40 | 0x0004 |
| Z | 0x20 | 0x0080 |
| L | 0x2000 | 0x0100 |
| R | 0x1000 | 0x0200 |
| DPAD_U | 0x08 | 0x0400 |
| DPAD_R | 0x01 | 0x2000 |
| C_down | 0x400 | 0x8000 |

**Z TRIGGER = REVERSE**; **A = GAS** (arcade scheme). Clean-race A/B test
(headless, real menu-driven races, RDRAM dumps 15 s after GO):

| run | car0 after 15 s | engine +0x420 | +0x404 | +0x408 |
|---|---|---|---|---|
| no button | (1666, 531, 1869) velZ 9 (creeps, stuck-reset shuffle) | 0.0 | −25.9 | 103.6 (idle) |
| **A held** | (1021, 502, 1237) velZ 57.9 — **driving** | **−1000.0** | **+536.5** | 292.8 |
| Z held (restored-state test) | creeps backward | +1000.0 | — | — |

Speedometer check (m64ctl-vis + screenshots): no button = 7 MPH after 40 s;
A held = 69 MPH. No auto-launch at GO.

## The binding records (gTrackDataA area)

- Player count: `[0x8014A10A]` (u16) = 1 in player race.
- Binding records at **0x8014A118**, stride **0x4C**:
  `+0x00 carIdx, +0x03 port, +0x30 brakeMask, +0x3C gasMask`,
  byte +0x02 = 0x00 active / 0x05 inactive.
- In the player race: **rec0 = {carIdx=0, port=0, brakeMask=0x4000,
  gasMask=0x80}** — car 0 bound to controller 0, gas = Z.

## The input loop (inside car-list walker 0x800E4B58)

```
0x800E6A44: port = rec->port; t8 = rec->gasMask
0x800E6A54: t7 = [0x8013FED0 + port*4]          ← live buttons (watch-verified)
0x800E6A58: t9 = gasMask & buttons
0x800E6A5C: beql t9, 0 → 0x800E6A60: car->byte_731 = 0     (delay slot)
0x800E6A68: car->byte_731 = 1                              (fallthrough)
            … same pattern at 0x800E6A70..6AAC for brake (+0x732)
```
(The read hit at 0x800E6A54 on watch of 0x8013FED0 confirmed this loop runs
live in the player race.)

## Where gas lands in the car struct (clean-race diff, A vs no-button)

**Engine block** (computed by 0x800E2AC4, the pre-phase callee):

| offset | idle (no button) | A held | meaning |
|---|---|---|---|
| +0x404 (f32) | −25.9 | **+536.5** | engine torque/force |
| +0x408 (f32) | 103.6 | **292.8** | engine speed (idle ≈ 100) |
| +0x410 (f32) | 0.0 | **−11253.0** | big force value |
| +0x420 (f32) | 0.0 | **−1000.0** | throttle state (−1000 fwd / +1000 rev / 0 idle) |
| +0x72C (f32) | 0.0 | **1.0** | **GAS FLAG** (set by 0x800E6600 when gasMask & buttons) |
| +0x724 (f32) | 1.0 | **0.0** | idle/no-throttle flag (inverted) |
| +0x734 (f32) | 0.673 | −1.346 | control state (gear/steer-related) |
| +0x7e0 (u8) | 0 | **1** | engine-on flag |
| +0x7e8..7e9 (u8) | 01 01 | 00 00 | engine mode bytes |
| +0x60C..+0x633 (u8) | 0 | **8** | per-wheel "touching" flags (phase A writes 8) |
| +0x5DD/+0x5E1 (u8) | 13 | 0 | timers reset under throttle |

Note: +0x731/+0x732 and +0x804 (from earlier stuck-polluted analysis) are
NOT the live gas bytes — ignore them. phaseE's +0x3F8 throttle stayed 0
in all runs — the engine block above is the live path.

## The gas-flag writer (found by read-watch on the button word)

`0x800E65C0` region (walker, per-record stick/button processing):

```
t8 = [0x8013FED0 + rec->port * 4]     ; live button word
if (caller_mask & t8)  car->f72C = 1.0     ; 0x800E6600 — GAS ON
else                  car->f72C = 0.0     ; 0x800E6620
if (rec[+0x2C] & t8)   car->f72C = 1.0     ; second mask (e.g. alt gas)
... then reads stick data at 0x80156CF0 table
```

The caller-provided mask selects which button is gas. The record-mask
field offsets parsed earlier (+0x30/+0x3C) need re-alignment — the live
gas mask is A's game bit (0x2). Resolve when decompiling the engine chain.

## Other findings this session

- **Determinism**: unthrottled runs are deterministic from boot until the
  state load; post-load evolution over thousands of frames is CHAOTIC (two
  identical A-held runs diverge by frame 6000: 6657 word diffs). The
  attract race also has a stuck-reset (user tip): idle cars get respawned —
  explains "teleport to negative coordinates" seen in long runs.
- **Stuck detection**: game auto-respawns a car that doesn't accelerate
  (observed in playA: frozen positions then teleport).
- The queue route ([0x80152698] player slots → +0x28 → input struct with
  +0x4C queue) exists in code but is dormant (slots all zero); the RECORD
  route above is the live path.
- m64p BUTTONS layout (m64p_plugin.h): A=0x80, B=0x40, Z=0x20,
  START=0x10, stick in bits 16-31.

## For the Mac port

- Keyboard → game word mapping: translate directly using the table above.
- Inject: **gas = A (m64p 0x80)**, reverse = Z, brake = B (0x40), steering =
  stick X (bits 16-23). The m64play Left-Shift-maps-to-A convention was
  correct all along.
- Engine inputs (car struct): +0x404 torque, +0x408 engine speed,
  +0x410 force, +0x420 throttle state (−1000 fwd / +1000 rev),
  +0x7e0 engine-on flag.

## Next steps

1. Decompile 0x800E2AC4 (engine fn, writes +0x404/+0x408/+0x420) fully +
   find what feeds it from the button word (its caller pre-phase
   0x800E32CC / walker).
2. Steering: stick X → game word bits → pre-phase reads car+0x3F4/+0x3F6.
3. Port integrator + engine model into Physics.swift; drive with A-gas.
