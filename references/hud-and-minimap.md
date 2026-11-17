# Race HUD and minimap

This file describes the in-race heads-up display of Rush 2049 on the N64: how HUD elements are created
and drawn (the "blit" system), what each element callback shows, how the speedometer and race clock
format their numbers, and how the track map texture is rasterised from the street network. Controller
input is in `input-and-controls.md`; stunt scoring and its on-screen messages are in
`stunt-mode-and-ghosts.md`.

The code is in `game/hud/`, with a few HUD callbacks elsewhere (noted below).

## The blit system

Every 2D HUD item is a *blit*: a small record that names a texture, a position, a size and an optional
per-frame callback. Blits are drawn through a table of draw slots that the UI frame driver walks.

| What | Address | Notes |
|---|---|---|
| HUD element definitions | 0x80114C54 | 0x24 bytes each: id, name pointer, ..., callback |
| Blit records (pool) | 0x80146210 + 0x40 * k | 200 records; pointer pool 0x80149450, active count 0x80149788 |
| Draw slots | 0x80140BF0 + 0x20 * i | at most 200; count 0x801613AC, high-water mark 0x8013C234; state 2 = free |
| Placeholder image | 0x80110664 | used by a blit with name 0 |

Blit record fields used by the HUD code (offsets in the record):

| Offset | Type | Meaning |
|---|---|---|
| +0x0E (14) | s16 | x |
| +0x10 (16) | s16 | y |
| +0x14 (20) | s16 | width (the minimap uses it as the texture size) |
| +0x19 (25) | u8 | secondary flag, copied to the draw slot |
| +0x1A (26) | s8 | hide byte |
| +0x2C (44) | u32 | AnimID / selector word: player slot, part, mode and flag bits, per callback |
| +0x34 (52) | s32 | index of the draw slot |
| +0x3C (60) | ptr | next blit of a chain |

Blit functions:

| Function | ROM | What it does |
|---|---|---|
| `InitBlit` | 0x800B362C | Fills a blit from its texture name. Name 0 gives the placeholder image, name -1 a blit with no image (drawn by its callback). Any other name is looked up and the blit takes the texture's width and height. Clears state, alpha 255, all crops -1. |
| `NewBlit` | 0x800B3704 | Takes a record from the pool (fails when 200 are in use), sets owner and x, y, runs `InitBlit`, gets a draw slot with `ZOID_AddBlit`, runs `UpdateBlit`. |
| `NewMultiBlit` | 0x800B37E8 | Builds a chain of blits from a table of 36-byte descriptors (texture name, offset, width, height, crop, alpha, depth, animation function and id). A non-procedural blit's function is called once at creation and the whole chain is removed if it returns 0. |
| `RemoveBlit` | 0x800B358C | Frees a blit and every blit chained after it: the draw slot goes back to state 2 and the record back to the pool. |
| `RenameBlit` | 0x800EF5B0 | Changes a blit's texture name, either keeping its settings or re-initialising it. |
| `UpdateBlit` | 0x80094EC8 | Copies a blit into its draw slot (image, position, size, crop, state, colour, mode, enabled bit). Called after every change. |
| `ZOID_AddBlit` | 0x800A79F4 | Finds the first free draw slot and fills it. |
| `MBOX_FindTexture_Err` | 0x800B24EC | Looks a texture name up in the loaded resource banks by binary search (name table 0x80151AE8, 8 bytes per slot, slot count byte 0x80140BDC). Returns the 36-byte entry and stores `index | slot << 10`. |
| `hud_obj_pool_init` | 0x800A5488 | Refills the pointer pool with the 200 records and zeroes the counts. |

A callback returns 1 to keep running. A hidden blit still has its callback called every frame, so most
callbacks start by computing "should I be hidden", write the hide byte and call `UpdateBlit` only when
it changed.

## Element callbacks

The table below lists the HUD callbacks and their visibility rules. "Player count" is the s16 at
0x80151AD0 (screens / players on screen). "Finished" means the player's race record byte +0xEF is set
(records at 0x80152818, 0x3B8 bytes each).

| Element | Callback | ROM | Shown when / what it does |
|---|---|---|---|
| SPEEDBG / SPEEDBG2 | `hud_speed_bg_anim` | 0x800EFEA8 | +0x2C low nibble = player slot, high nibble = mode. Mode 1 only with two or more players, mode 2 only with fewer. |
| Speed digits | `AnimateSpeed` | 0x800EF8F4 | Three-digit speed and MPH / KPH label, per player not finished (see below). |
| TACHOMETER_LG | `AnimateTach` | 0x800EF62C | AnimID bits 4..7 = player slot, bits 0..3 = part. Hidden with the tach option (0x8015B25C) off or the car finished. Texture 0x80120D9C for two players, 0x80120DAC for three or more. Anchor table 0x80115B68. Part 1 crops its right edge to `min(1, abs(engine value) * 1.35e-4)` of its width, so the bar follows the revs. |
| Gear letter and name | `AnimateShifter` | 0x800EF288 | For each player: the name twice (shadow and face, centred), then a one-letter gear tag: R for gear -1, N for 0, else the gear digit. |
| ODOMETER | `hud_odometer_anim` | 0x80106D94 | AnimID bits 4..7 = player slot, bits 0..3 = digit. Distance from race record +0x108, divided by 0.6 when the units flag 0x80146111 is set. Hidden in game mode 5. Positions from 0x80115AE8. |
| ELAPSEBG / ELAPSEBG2 | `hud_elapsed_bg_anim` | 0x801073D8 | Background of the race clock. Mode (+0x2C) 1 below two players, 2 from two. Hidden when state bit 8 is set, the race is not running (state bit 0x400000) or the clock is off (0x8015723C). |
| Race clock | `hud_race_clock` (in `game/render/rdl_hud.c`) | 0x8010761C | MM:SS.hh per player (see below). |
| RADAR_LG | `AnimateRadar` | 0x80108DA8 | Hidden in the debug state, with fewer than two players on screen (0x801543CA), with the radar option (0x80156CE8) off, or when the car is finished. Anchor 0x80116028. With two or more players it switches to the texture at 0x80120E34 with alpha 96. Stores its width and height in 0x8011617C / 0x80116180. |
| RADARBLIP | `AnimateTraffic` | 0x80108F40 | AnimID bits 8..11 = viewing player, bits 0..3 = tracked slot. Same hide rules as the radar, plus: slot has no car, or a non-viewer car that is not tracked. Scales the marker from the blit width. |
| MAP_LG | `AnimateTrackMap` | 0x80109468 | The minimap texture (see below). |
| MAPDOT | `AnimateDot` | 0x80109A60 | A player's dot on the map. AnimID selects the slot through 0x80142DB4. Hidden with five or more players, an unused slot, or the map option off. Uses the same scaling as the map and flashes. |
| FLAG | `AnimateFlag` | 0x80109F54 | A map marker for a position record: x and z floats at +0xC / +0x14 of the 80-byte record at 0x80151CE8 + 80 * index (index at 0x80151CEC). |
| CROSSBONES | `hud_crossbones_anim` | 0x80105DA8 | Shown when 0x80142760 is set and the player is not finished; centred on the anchor table 0x801160C8. |
| Lap counter | `hud_lap_counter_anim` | 0x80107EDC | Skipped in the debug state, outside a running race, in race kinds 1 and 5, or when 0x8016137C is 0. Draws text +0x338 of the string block 0x8017A4E0 twice (shadow colour 0, then colour 1) at anchors 0x80115DA8, font 11 with one player, 12 otherwise. Skips the team player (0x80152734) and finished players. |
| Lap-time box | `hud_laptime_box_anim` | 0x80108154 | Player index at +0x2C. Hidden when the lap counter (0x80142740 + 4 * player) is 0, the clock is off, the car is finished or state bit 8 is set. |
| Lap-time popup | `hud_laptime_popup_anim` | 0x801084D4 | A nine-glyph time for a player who just finished a lap, faded out over the last 3 seconds with `screen_fade_set(t * 255 / 3)`. |
| Player name | `hud_player_name_anim` | 0x80106B3C | One name per player whose pak slot (0x80144030 + 772 * port) is not flagged, at the split-screen anchors 0x80115FA8. |
| Coin icons | `hud_coin_icons_draw` | 0x800B7A40 | Two spinning 3D coin icons and their counts per player, when the coin display is on (0x80146113). Font 10 with one player, 12 otherwise. Spin angle 0x80116178. |
| Icons task | `hud_icons_task` | 0x800B7FF8 | Per-frame task for race states 0x200000 / 0x400000: advances the coin spin angle and calls `hud_coin_icons_draw` for race kinds 0 to 4. |
| Wrong way | `AnimateWrongWay` | 0x80108AB0 | Not in game mode 5. A player counts as going the wrong way when the value at +0x364 of the race record is outside 0x801248C4..0x801248C8 while the race runs and the car is not finished. The warning is drawn after 2 seconds (flag 0x8013F2F8[i], start time 0x801543B8[i]). |
| Finish panels | `hud_finish_panel_anim` | 0x80105EA8 | Counts finished players. With two or more and all finished it draws the centre banner box (0x80154360). For each finished player a result panel at anchor 0x80115F28, by game mode (0x8014A110): 4 a score line, 5 a time (m:ss.mmm) or fixed string, 6 a count, otherwise the position with best lap and time or team line. |
| Insert Rumble Pak | `hud_rumble_insert_prompt` | 0x80106874 | INSERT RUMBLE PAK box (string table +904) for each player without a pak while the race runs. Font 11, or 12 when the text is wider than the screen. |
| Pause confirm | `pause_confirm_draw` | 0x8010B9C8 | Visible while the pause kind (0x801170FC) is 7 or more: heading (string +0x360) and two choices a quarter width left and right of centre, selected one (0x80117354) in colour 1, the other in 0x16. |
| Battle round text | `battle_round_text_draw` (`game/battle/`) | 0x8010B5D0 | Round text in battle mode. |
| Text box helper | `audio_options_boxes_create_once` | 0x800FECA4 | Builds a text box once outside the front-end states (font 13). |

`car_effect_entities_update` (0x800CADA4) is a different kind of HUD work: it walks the puff list from 0x8013F1F0 and,
for puffs with flag 0x10, hides or shows their scene node per player view (view byte +0x35D) and scales
them by the car's speed.

`snd_listener_voice_pools_init` (0x800C84FC) sets up the two record pools behind the HUD lists: four list heads
(0x80146170, 0x80146188, 0x801461B0, 0x801461E8), numA records of 60 bytes and numB of 44 bytes.

`time_to_digits` (0x800D2128) splits a number into digits. Format 99 gives three digits of the integer
part, capped at 999. Format 102 gives minutes, seconds and hundredths (two digits each). Negative
values count as 0.

## Speedometer digits (AnimateSpeed, 0x800EF8F4)

- Speed: `v = abs((game_car[p].s16 at +0xF8 >> 2) * 1.2)`. The 1.2 is the f32 at 0x801245AC. When the
  units flag (s8 0x801613AA) is set it is also multiplied by 1.61 (0x801245B0) for KPH.
- Digits: `trunc(v / 100) % 10`, `trunc(v / 10) % 10`, `trunc(v) % 10`.
- Each digit is drawn as an unlit "8" in colour 0, then the digit in colour 0xE, stepping x by
  `width('8') + 1`.
- The label is `[[0x8017A4E4] + 0x328]` ("MPH") or `+0x32C` ("KPH"), drawn with a +1, +1 shadow at
  `y + font_header[2] + font_header[3] - 4`.
- Positions come from 0x80115A48 as s32 {x, y}, row of 0x20 bytes per player count (one player: 30, 4).
- Quirk: the finished test reads `game_car` indexed by the car's +0x7C6 byte, but the speed is read with
  the player index.

## Race clock (hud_race_clock, 0x8010761C)

- Time: `ms = trunc(t * 1000)` from the f32 seconds at 0x801543CC, shown as `MM:SS.hh`. A ninth digit
  is computed but never drawn.
- Drawn only when the game state has 0x400000, does not have bit 3 (0x8), and the clock byte
  0x8015723C is set.
- One-player position from 0x80115C88 (272, 142). The x is centred by `(5 * width('8') + 2 * width(':')) / 2`.
- Text justification word 0x80118E20 = 1 means centred.

## Track map (AnimateTrackMap, 0x80109468)

The minimap is a 64 x 64 CI4 texture (2048 bytes) that the game rasterises itself from the street
network of the loaded track. It is redrawn once per race.

| Data | Address |
|---|---|
| Street network | 0x801407F0: u16 point count; u32 pointer to 6-byte points (s16 x, y, z); u8 section count; u32 sections |
| Bounds maximum | 0x801407B4 (s16 x, then z at +4) |
| Bounds minimum | 0x801407D4 (s16 x, then z at +4) |
| Map size | 0x801161C4 (s32, copied from the blit width) |
| Map centre per player count | 0x801160A0 / 0x801160A8 (s32 {x, y}) |
| Map option | s8 0x80156BDC |
| Mirror flag | s8 0x80140A04 |

Rules:

- Hidden with five or more players or with the map option off. With exactly four players the blit is
  renamed to the medium map texture `MAP_MD` (0x80120E40).
- The texture is rebuilt only while bit 0x10 of the AnimID word (+0x2C) is set. The callback clears the
  bit (keeps the low nibble) after placing the blit at the centre minus half the size, so it runs once
  per race.
- The network is scaled into `size - 8` pixels on the longer axis (x or z), keeping the aspect ratio,
  and centred.
- Each point is plotted as a 5 x 5 block of CI4 nibbles: the inner 3 x 3 is colour 0xE, the outer ring
  0xD unless that texel is already 0xE.
- Columns are flipped when the mirror flag is 0.
- The display list at 0x80125D40 draws the texture: SETTIMG CI at 0x80381E18, TEXRECT from (248, 78) to
  (312, 142), t0 = 63 and dtdy = -1, so the image is shown flipped vertically.
- A section-skip branch inside the routine (0x80109780) can never run in the shipped ROM.

## Text calls the HUD uses

The HUD draws text through the shared text system in `game/frontend/` (see `front-end-screens.md`):

| Call | ROM |
|---|---|
| `text_font_set` (font id in s2) | 0x800B4200 |
| `font_char_width` | 0x800BDDFC |
| font header bytes 2 / 3 | call 0x800B3D18, then read [0x801497F0] + 2 / + 3 |
| `text_spacing_set` | 0x800B41C0 |
| `text_color_set` | 0x800B74A0 |
| `text_draw` (x, y, string) | 0x800B71D4, which calls `text_draw_string` 0x800B6BEC |
| `text_depth_set` | 0x800B65B4 |
| `screen_fade_set` | 0x800ED66C |

Text is drawn under the font lock, the message queue 0x801461D0.

## Not known

- The CI4 palette entries for nibbles 0xD and 0xE of the map texture were not read out.
- What the tachometer's engine value scale (1.35e-4) and the wrong-way range at 0x801248C4..C8 are in
  physical units.
