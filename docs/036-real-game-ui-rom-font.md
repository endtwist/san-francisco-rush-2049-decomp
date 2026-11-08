# 036 — The real game UI: ROM font + menu flow + UI art

User feedback: "this doesn't look like the native game ui... this should have the same
attract screen, menu interface, etc but be driven by decompiled code." The AppKit
system-font list had to go. Rebuilt from ground truth.

## Ground truth captured (emulator)

`m64ctl-vis` + buttons.txt navigation → Rice window screenshotted:
- `/tmp/ms_ground_truth.png` → `docs/img/gt_mainmenu.png` — the MAIN MENU:
  metallic pill banner "START GAME", items **PLAYERS / RECORDS / OPTIONS / AUDIO /
  VIDEO** (ROM strings [167-171] @ string table), gold highlight, silver
  unselected, N64 A/B button icons, circuit-board background with embossed sphere.
- Flow confirmed: TITLE (attract demo + PRESS START) → MAIN MENU → PLAYER 1
  (JUST PLAY...) → MODE SELECT (SINGLE RACE...) → TRACK → CAR → race.
  Our app had been skipping straight to mode select.

## ROM font extracted and live in the app

The game's fonts (per recomp analysis + our DL walk) are **4-bit intensity atlases,
96 texels wide**, drawn by RDP texture rects. Found in a fresh menu-session RDRAM
dump (`menu_dl_main_ds.bin`, dumped at the MAIN MENU):

- SETTIMG `0xFD500000` = **CI4**, and `0xFD900000` = **I4** (my earlier counter had
  a shift bug classifying I4 as I16 — the recomp's "4-bit" was right).
- Font texture records near the atlas: `{name "AERO-PLAN16KA", 0x00600053,
  0x0004FFFF, <atlas ptr>, ...}`; font table @ 0x80156D44 (24-byte entries).
- **Atlases**: big bank0 0x802852C8 (96×83), bank1 0x80286258 (96×89); small bank0
  0x80287328, bank1 0x80288350 (96×85). Anti-aliased, glyphs packed edge to edge.
- **Metric tables** (12-byte records `[u8 code][u8 bank][u8 x0][u8 y0][u8 x1][u8 y1]`
  + 6 pad, starting +0x14): big @ 0x80284E60, small @ 0x80286EC0. 68 glyphs each
  (uppercase+digits+punctuation, NO lowercase — matches the game).
- Verified: W = bank0 (0,0)-(17,15); '!' = 2×15; '"' = bank1 4×8.

App resources: `font_big0/1.png`, `font_small0/1.png`, `font_metrics.json`.
`ROMFont.swift` renders with exact RDP semantics (color = texel × PRIM, alpha =
texel) via cached CGImage glyph masks. Fixed: clip-state leakage (saveGState per
glyph), double vertical flip, `((T))x` invalid C cast, big-endian FE accessors.

## Menu UI art extracted (35 CI4 strips + TLUT)

The menu background (circuit board + sphere) draws as 35 CI4 strips with a shared
**TLUT @ 0x80239CE8 (RGBA5551, 256 entries)**:
- SETTIMG CI4 at 0x8022C0E8..0x8023D5E8 (0x800 spacing), each with
  SETTILE / LOADBLOCK (dxt=0x040 → 256 B/row) / TILESIZE / TEXRECT groups.
- Decoded all 35 with the TLUT → `assets/png/menu_ui/strips/` — the contact sheet
  clearly shows the circuit hub with radiating traces (gold/tan on navy) and the
  embossed sphere.
- TEXRECT semantics (from the recomp's hires_font.cpp, authoritative):
  `ulx=(w1&0xFFF)/4, uly=(w1>>12)/4, lrx=(w0&0xFFF)/4, lry=(w0>>12&0xFFF)/4`,
  s/t = (int16) words at +12/+20 in 1/32 texels, dsdx/dtdy in 1/1024 — strips are
  vertical screen columns 8px wide × 256 tall at x = 8k.
- **Composition still pending**: naive compositions produced banding — the draw-tile
  SETTILE masks (0x0008C280) + LOADBLOCK word counts (0x071FF040 → 511 words)
  need exact decode (mask_s/mask_t/line bitfields) to sample correctly. All raw
  assets saved; the correct composite is a focused follow-up.

## App changes

- `MenuOverlay.swift` rewritten: ROM font everywhere, game colors sampled from
  ground truth (gold 0.71,0.67,0.09 / silver 0.61,0.65,0.78 / cyan banner text),
  N64-480p coordinate layout (items x=250/640, first row y=111, rows 46px, scaled
  by window height/480).
- Flow now matches the game: title (attract 3D + blinking PRESS START in ROM
  font) → MAIN MENU (banner + PLAYERS/RECORDS/OPTIONS/AUDIO/VIDEO from ROM strings)
  → MODE SELECT (decompiled input handler drives selection; strings + item-active
  from ROM tables) → track select → car select → race.
- Window sized to the screen (was 1920×1080 fixed → menu drew offscreen).
- Countdown/HUD/results screens also use the ROM font now.

## Verified

`RUSH_SCREEN=mainMenu` → `docs/img/romfont_mainmenu.png`: full ROM-font strings,
correct orientation, gold PLAYERS highlight, banner, navy fill, no glitches
(confirmed by vision check). Mode select still decomp-driven (doc 035).

## Next

1. Compose the 35 strips + TLUT into the real background image (SETTILE mask decode,
   s/t/dsdx/dtdy sampling per recomp formulas) → replace flat navy.
2. Metallic banner + A/B button icons (other CI/IA textures in the menu DL).
3. Port the MAIN MENU input handler from ovl1 (same recipe as mode select).
4. Player-1 (JUST PLAY) screen between main menu and mode select, per flow.
