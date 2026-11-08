# 049 — Race HUD, minimap and controller input (decompiled, RDRAM-validated)

Workstream: hudinput (plan doc 040, A.4 items 11 + 12). Code:
`gamecore/input/` and `gamecore/hud/`. Tools: `tools/hud/`. Both `test.sh` pass.

## TL;DR

- **Input path: 9 functions decompiled (T1), 8 validated** by RDRAM replay of a
  scripted emulator run: 547 consecutive frame pairs, 12,584 byte-level checks,
  all exact. It runs from the raw `OSContPad` to the car's gas/brake/steer/gear bytes.
- **Minimap (MAP_LG, 0x80109468): decompiled.** It rasterises the street-network
  point list into a 64×64 CI4 texture. The output is **byte-identical to RDRAM on
  Track 1 and Track 4** (2048/2048 bytes each).
- **Speedometer digits (0x800EF8F4) + race clock (0x8010761C): decompiled**
  down to the text-system call level. Every font/width/colour/draw_text(x,y,str)/depth
  call matches an exec-breakpoint trace on **361/361 frames**.
- Pixel compare vs emulator: **not achieved** (see Open items). The minimap
  texture is proven exact in memory, but the Rice screenshot does not show the
  same shape and I have not yet found out why.
- Plan correction: **0x801174B4 and 0x801174BC are not button words.**
  0x801174B4 is `gstate`, the game-state bitmask (bit 3 = controls off,
  0x400000 = race clock running). 0x801174BC is a second state mask, written
  with 0x40000 / 0x40 by 0x800F88E4 / 0x800F8A44. The button words are
  listed below.

## 1. Input: what was found

### Thread and game split (all addresses verified by xref + replay)

```
input thread 0x800E7808  (scheduler client, queue 0x8017A498)
  every scheduler tick:  pad_read 0x800E73D8 ─► pad_process 0x800E7134
                         if [0x801525F0]: 0x800E6AF8 ─► car_controls 0x800E681C
game frame:              process_inputs 0x800C997C ─► controller_poll 0x800C95DC
```

The observed schedule is the key timing fact. The tick `[0x8002EB64]` advances **2 per VI
frame**, and `pad_read` runs on every tick. Each VI frame is therefore
read(t−1) → car_controls → process_inputs(t−1) → read(t) → car_controls.
The replay only matched once this order was used: the requery counter steps by 2,
`EDGE` is zero after the second read, and gear shifts happen on the first read's edge.

### Data (RDRAM, byte-exact; see `gamecore/input/input.h`)

| addr | what |
|---|---|
| 0x80156CF0 +0x10·port | PadState {s8 connected; u32 buttons (game bits); s8 sx, sy; u8 pedalC/D} |
| 0x8011FAD4 | remap u32[19]: game bit i ← raw OSContPad mask. START=0, A=1, B=2, Z=7, L=8, R=9, DU..DR=10..13, CU..CR=14..17, **bit18 = hw 0x0080 (reset combo) → recalibrate sticks** |
| 0x8013FED0 | CUR u32[4] (this is the word doc 023 found; it includes the stick-as-dpad bits) |
| 0x801403C0 / 0x80149B30 / 0x80149B10 | EDGE / PREV / LATCH (presses since last game poll) |
| 0x80149AF8 | adaptive stick range s8[4][2]: starts at 70, +1 per read while exceeded, max 127; reset by bit 18 |
| 0x80140620 | normalised stick f32[4][2] = clamp(raw·1.0/range, ±1) (0x800C9590). **No deadzone in the input layer.** |
| 0x80156978 / 98 / 0x80143A00 / 0x80156958 | game-side CUR / EDGE / REPEAT / stick |
| 0x80149B90 +port·0x80+bit·4 | press tick per bit. Auto-repeat fires when (now − ts) > trunc(0.2·60.0) = 12 ticks (consts 0x80123F94, 0x8002AFB4); bit 0 (START) never repeats |
| 0x8014A118 +0x4C·r | player records: +1 port (5 = none), +4/+8/+C edge/cur/repeat, +10/+14 stick, +18 gas, +1C brake, +20 steer type, +24 gear up, +28 gear down, +2C reverse, +30 (edge→0x732) / +3C (held→0x731) masks |

Live player-1 binding (rec0 in RDRAM): gas = A (+0x18 = 0x2), brake = B
(+0x1C = 0x4), steer type 0x13 (cubic), gear up = R (+0x24 = 0x200), gear down =
C-down (+0x28 = 0x8000), reverse = C-left (+0x2C = 0x10000), +0x30 = C-up (edge
→ car+0x732), +0x3C = Z (held → car+0x731). +0x34 = L and +0x38 = DR are not
read by the functions decompiled here. The walker sets gear −1 and full gas while
the reverse mask is held. Doc 023's "Z = reverse" seen at the engine (+0x420) is
not explained by this record; Z only drives car+0x731 here.

### Analog processing (the "deadzone" question)

- Steering (0x800E627C): s = stick X normalised. Type 0x19 uses a linear curve
  with a ±0.05 deadzone (consts 0x80124498..A0). Every other type, including the
  live 0x13, uses `s = |s|·|s|·s` (cubic, no deadzone). The result is quantised
  to 1/127 (trunc(s·127 ± 0.5)/127). Hysteresis: the new value is only taken
  when |Δ| > 0.01 (0x801244A4/A8). Mirror flags 0x80151AD8 / 0x80140A04 /
  0x8013F1D9 negate it.
- Pedals (0x800E6460): a button mask gives 0/1. Types 0x13/0x19 read stick Y
  (brake: −Y, zeroed below 0.2 @0x801244AC). Types 0x15/0x16 read pedal bytes
  /255. Both are quantised to 1/15.
- Gear: an edge on gear-down gives max(g−1, 1). Gear-up gives min(g+1, 4). When
  reverse is released, gear is picked by game_car speed>>2 against 111/81/51.

## 2. Input: how it was validated

1. **Private emulator harness** `tools/hud/emu/` (copy of m64ctl, built into
   `/tmp/m64-hudinput/`, never touching `/tmp/m64ctl`). `m64hi` sets controller
   values per VI frame from a script (deterministic, no wall-clock files) and
   dumps 20 RDRAM windows every frame. With `HI_CORE=<dbg core>` + `HI_BP=`
   it also logs exec breakpoints (registers, string at a2) through the
   mupen debugger API.
2. `tools/hud/gen_script2.py` covers every button bit, X/Y stick ramps,
   port-1 activity, gear-up/down edges, the reverse hold/release, A+B,
   the reserved 0x8000 bit (calibration reset) and fast toggles.
3. `gamecore/input/test.sh` loads frame f−1's windows into the core RDRAM mirror,
   feeds the script's pad values, runs the decompiled schedule above and compares
   frame f byte-for-byte.
   Result: **thread 547/547, game 547/547, car 547/547 exact**.
   Two frames (101, 433) change the gear outside the input path. Those writes
   come from the other writers of car+0x730 (0x800D0F44.., 0x800E56CC..,
   0x800E5EB0: respawn / automatic transmission). The test reports them and
   caps them at 2.
4. The ROM constants compiled into `in_seed_rdram()` are byte-compared against
   a full dump.

## 3. HUD: what was found

The HUD is element-driven. ROM defs live at 0x80114C54 (0x24 B: id, name ptr, …,
callback). Runtime objects live at 0x80146210 + k·0x40 (obj = record+0x10:
+8 sprite, +0xE/+0x10 x/y, +0x14 size, +0x1A hidden, +0x2C flags). Callback map
(name → fn):

| element | callback | state |
|---|---|---|
| SPEEDBG/SPEEDBG2 | 0x800EFEA8 | mapped |
| (speed digits) | **0x800EF8F4** | **decompiled** |
| TACHOMETER_LG | 0x800EF62C | mapped |
| ODOMETER | 0x80106D94 | mapped |
| ELAPSEBG/2 | 0x801073D8 | mapped |
| (race clock) | **0x8010761C** | **decompiled** |
| RADAR_LG / RADARBLIP | 0x80108DA8 / 0x80108F40 | mapped |
| MAP_LG | **0x80109468** | **decompiled** |
| MAPDOT / FLAG / CROSSBONES | 0x80109A60 / 0x80109F54 / 0x80105DA8 | mapped |
| lap "x/3", position | caller of draw_text near 0x800B7F1C | mapped |

- **Speedo**: v = (game_car[i].F8>>2) · 1.2 (@0x801245AC), ·1.61 if metric
  (@0x801245B0). Digits are trunc(v/100)%10, trunc(v/10)%10, trunc(v)%10. Each
  digit draws an unlit "8" (colour 0) and then the digit (colour 0xE) at x step
  width('8')+1. The label (`[[0x8017A4E4]+0x328]` "MPH" / +0x32C "KPH") is drawn
  with a +1,+1 shadow at y + font hdr[2]+hdr[3] − 4. Positions come from
  0x80115A48[n][i] (1P: 30,4). Quirk kept: the 0xEF check indexes game_car by
  car+0x7C6, but the speed indexes game_car by player i.
- **Clock**: ms = trunc(t·1000) from 0x801543CC, giving "MM:SS.hh". The 9th
  digit is computed but never drawn. It only draws when gstate has 0x400000,
  does not have bit 3, and [0x8015723C] is set. 1P position comes from
  0x80115C88 (272,142); x is centred by (5·w8 + 2·w:)/2.
- **Minimap**: the street network (count u16 @0x801407F0, 6-byte s16 points
  @[+4]) is scaled into W−8 pixels on the long axis (bounds 0x801407D4 min /
  0x801407B4 max) and centred. Each point is plotted as a 5×5 block into CI4
  nibbles: inner 3×3 = 0xE, ring = 0xD unless the texel is already 0xE. Columns
  are flipped when the mirror flag 0x80140A04 is 0. The texture is redrawn only
  when obj+0x2C has bit 0x10 set (once per race). It is drawn by the DL at
  0x80125D40 (SETTIMG CI 0x80381E18, TEXRECT 248,78–312,142, t0 = 63, dtdy = −1:
  vertically flipped). A section-skip branch (0x80109780) is unreachable dead
  code in the ROM.

## 4. HUD: how it was validated

- Minimap: `test_hud.c` loads the network, bounds, element and sprite from
  `hud_map_t1.hifx` / `hud_map_t4.hifx`. It fills the texture with 0x5A, sets the
  redraw flag, runs the decomp and compares against the RDRAM texture.
  **diff 0/2048 on both tracks.** The same check passes on 5 dumps via
  `tools/hud/minimap_model.py`.
- Speedo/clock: an exec-breakpoint trace (`m64hi`, debugger core) of the text
  system and the two callbacks over frames 100–460 of a race with A held,
  released and held again (speed raw 0..590). The per-call inputs come from
  breakpoints at 0x800EFA70 (speed) and 0x80107698 (clock float).
  `tools/hud/mk_hud_fixtures.py` turns the trace into `hud_text_expect.txt`.
  The test replays every frame and requires an identical call sequence:
  **361/361 speedo, 361/361 clock.**

## 5. Constraints for integrators

- `in_*` and `hud_*` operate on the core RDRAM mirror at ROM addresses
  (gamecore/core). Call `in_seed_rdram()` in host runs. Feed `in_pad_read()`
  with libultra-format pads (`in_pad_from_m64p()` converts the mupen BUTTONS
  layout: button = bswap16). Call it **twice per 60 Hz frame**, each time
  followed by `in_car_controls()`, with `in_process_inputs()` between the two.
- HUD text needs a `HudTextSink`. The Mac app should render draw_text calls
  with ROMFont (doc 036), honouring justification [0x80118E20] = 1 (centre). The
  font metrics the sink must return come from the ROM fonts, not invented values.
- Display the minimap texture vertically flipped (DL t-flip). It is CI4: the
  TLUT for nibbles 0xD/0xE was not extracted here.

## 6. Open items

1. **Minimap pixel compare does not match.** In `docs/049-race-hud-emulator.png`
   the emulator shows a shape that does not match the decoded RDRAM texture,
   with or without the DL t-flip (`docs/049-minimap-emu-vs-decomp.png`;
   `tools/hud/pixel_minimap.py`). The texture bytes are proven exact and are
   the ones the DL references, so the difference is in the display: Rice
   CI4/TLUT/tile handling, the sprite draw, or my screen mapping. Next step:
   render the DL at 0x80125D40 with `rdp_menu.py` semantics and compare that
   against Rice and a second plugin (glide64mk2).
2. The text system (0x800B4200 / 0x800BDDFC / 0x800B71D4 → 0x800B6BEC) is not
   decompiled, so there is no glyph-level pixel compare of the digits yet.
3. Branches not exercised: stick-as-dpad (0x80149B74 = 0 in race; menus likely
   set it), input suppression 0x80111960, pedal/steer types 0x15/0x16/0x19, mirror
   mode, multi-player HUD layouts, KPH.
4. Not decompiled (loud stubs): 0x800A43FC, 0x800C9158, 0x800C84C0,
   0x80094EC8, 0x800EF5B0. Plus the remaining HUD callbacks in §3.
5. `input_init` 0x800E7038 compiles but is unvalidated: the init flag is already
   set in every fixture.

## Artifacts

- `gamecore/input/{input.h,input.c,test_input.c,test.sh,STATUS.md,fixtures/}`
- `gamecore/hud/{hud.h,hud.c,test_hud.c,test.sh,STATUS.md,fixtures/}`
- `tools/hud/`: `xref.py`, `jalx.py` (address/call xrefs over gamecode/ovl),
  `emu/` (m64hi + scripted input plugin + build.sh), `gen_script2.py`,
  `hi_windows.py`, `mk_input_fixture.py`, `mk_hud_fixtures.py`, `minimap_model.py`,
  `pixel_minimap.py`
- `docs/049-race-hud-emulator.png`, `docs/049-minimap-emu-vs-decomp.png`
