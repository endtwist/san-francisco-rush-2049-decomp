# gamecore/hud — STATUS

Doc: `docs/049-hud-minimap-input.md`. Test: `./test.sh`.

| function | addr | tier | validation | state |
|---|---|---|---|---|
| hud_minimap_raster (MAP_LG) | 0x80109468 | T1 | 2048-byte CI4 texture byte-identical to RDRAM on Track 1 (`hud_map_t1`) and Track 4 (`hud_map_t4`); element x/y; flag clear | validated (mirror=1 and 4-player paths not exercised) |
| hud_speedo_digits | 0x800EF8F4 | T1 | full text-system call sequence == exec-bp trace, 361/361 frames (`hud_text_expect.txt`) | validated at call level (MPH only, 1 player) |
| hud_elapsed_time | 0x8010761C | T1 | full text-system call sequence == exec-bp trace, 361/361 frames | validated at call level (1 player) |

Not decompiled (supplied by the host through `HudTextSink`): the text system
(set_font 0x800B4200, char_width 0x800BDDFC, 0x800B3D18, spacing 0x800B41C0,
set_color 0x800B74A0, draw_text 0x800B71D4 -> 0x800B6BEC, depth 0x800B65B4).
Font metric answers in the test (font4 '8'=11, font1 '8'=9, font1 ':'=2 at
spacing 0, font4 hdr bytes 17/5) are the values the ROM returned in the trace.
Stubs: 0x80094EC8 (element re-apply), 0x800EF5B0 (4-player map layout).

Pixel compare vs emulator: NOT achieved for the minimap (see doc 049 open
items: on-screen Rice capture does not match the RDRAM texture shape even with
the DL's t-flip); text HUD not pixel-compared (needs the text system).
Remaining HUD elements (tach 0x800EF62C, odometer 0x80106D94, lap/position
0x800B7E.., radar 0x80108DA8/0x80108F40, MAPDOT 0x80109A60, FLAG 0x80109F54,
crossbones 0x80105DA8, ...) are mapped in the doc but not decompiled.
