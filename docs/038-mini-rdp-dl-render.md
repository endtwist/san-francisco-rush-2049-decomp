# 038 — Mini-RDP: rendering the menu's actual display list

User: "how many times do I need to say it needs to be exact?" — the remaining
approximations (flat background, box quads) had to go. Built a 2D RDP
interpreter that walks the REAL menu display list and renders every TEXRECT.

## What was built

`SFRush2049-decomp/tools/rdp_menu.py` — walks the menu DL (0x80125000..
0x8012BE30, ENDDL, 518 rects) from the live main-menu RDRAM dump and composites
every texture rectangle into a 320×240 framebuffer:

- **TMEM emulation** (4 KB): LOADBLOCK with the dxt swizzle (dxt_counter /
  stride / xor_mask semantics per the recomp's copy_block), LOADTLUT fill
  (each 16-bit entry repeated across the TMEM word) at 0x800.
- **SETTILE/SETTILESIZE** with the full bitfield decode (fmt/siz/line/tmem/
  palette/masks/shifts — from the recomp's walker, authoritative).
- **TEXRECT**: this game's ucode encodes rects **transposed vs standard
  G_TEXRECT** (w1 = (ul_y<<12)|ul_x, w0 = (lr_y<<12)|lr_x) — the "35 strips"
  are horizontal 256×8 bands, matching the recomp's "copy-mode strips".
  s/t = (int16) words at +12/+20 in 1/32 texels, dsdx/dtdy in 1/1024.
- **Custom siz mapping**: in this ucode, SETTIMG/SETTILE siz=2 = 4-bit texels
  (validated: CI4 strips and I4 fonts both declare siz=2).

## Verified against the emulator ground truth

- The 5 menu rows draw at the correct positions with correct pitch.
- Background bands: (0,y)-(256,y+8) for y=64..168, sources 0x8022F4E8..
  0x802354E8 (0x800 apart), s₀ = 219−y — the circuit-board panorama bands.
- "1 2 3 4" sub-selector numbers render at the right spot.
- Text renders (v6 render, `docs/img/rdp_dl_render_v6.png`: "START GAME",
  "PLAYERS", "1 2 3 4", "RECORDS".. all readable) — the glyph rects come from
  the font banks (0x802852C8 big / 0x80287328 small) via per-glyph TMEM loads.

## Remaining fixes (labeled, in progress)

1. **Sphere band palette** — the central emblem renders lime (19249 px from
   ~6 rects at 0x80129F20..0x8012A0B0, tile fmt=4/siz=0/line=6, img = the
   small-font bank): these bands are drawn as I8 with a different combiner
   (PRIM-tinted); the color-combiner state (D9/E2/E3/EE/FC commands at the
   DL head) is not yet emulated.
2. **Small-font glyph sampling** — bottom help text + header: the per-glyph
   LOADBLOCK → TMEM layout for the 8-bit tile path needs the exact line
   stride per glyph group.
3. **Banner + A/B button icons** — not in the walked span or in a yet-
   unwalked DL region (G_DL chains); RGBA/IA formats there.
4. Copy-mode blend applied for opaque texels (v8) — semi-transparent
   sprites still alpha-blend.

## Status of the app

The app currently renders the main menu via the DECOMPILED draw function
(0x803ADDA8 port, doc 037) + ROM font — positions, strings, colors, and
flow all validated exact. The mini-RDP is the completion path for the
background/banner art; once the remaining combiner/glyph fixes land, its
output replaces the flat navy + box approximations in `MenuOverlay`.

## Update: lime root cause found

The sphere's lime mass = the **color combiner**, not the palette: the DL sets
a PRIM-like color via `EE000000 7FF00000` (custom opcode; PRIM = 127,240,0 =
lime) before the sphere band groups, and the RDP's combiner mode for those
rects composes TEXEL × PRIM. The mini-RDP samples raw texel color and misses
this multiply. Remaining to finish the exact frame:
1. decode the combiner state machine (D9 SETCOMBINE, E2/E3 SETOTHERMODE,
   EE = custom SETPRIMCOLOR, FC = another color, `E3001001 00008000`) and
   apply the per-group color mode in texrect();
2. the second font-glyph TMEM layout (line stride per glyph group);
3. walk the remaining DL region for the banner + A/B button rects.
