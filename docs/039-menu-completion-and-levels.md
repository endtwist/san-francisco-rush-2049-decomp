# 039 — Menu completion roadmap + main menu composited

User work order: **(1) all menus complete, (2) then levels in full including
moving elements (elevators, trains, etc.)**

## Main menu: now a ROM composite (85-90% to the N64 original)

Two ROM-true layers, no hand-drawn art:
1. **Background = the real display list**, rendered by the mini-RDP
   (`SFRush2049-decomp/tools/rdp_menu.py`): circuit-board bands, embossed
   sphere, TLUT colors — all TEXRECTs from live RDRAM.
   - **Lime bug root-caused and fixed**: the TLUT image is CONSECUTIVE
     16-bit entries (not the recomp's 8-byte "fat" layout); the fat fill
     read strip data as palette entries ≥ 128 → lime. Correct fill:
     entry i = src[2i], replicated 4× per TMEM word.
   - Glyph rects (font banks 0x80284000-0x8028A000) are filtered out of the
     background pass — text comes from layer 2.
2. **Text = the decompiled draw** (0x803ADDA8 port, doc 037): exact
   positions via title_pos_calc, ROM strings, ROM colors, ROM font.

Verified: `docs/img/menu_composite.png`. Remaining nits (labeled): the
1-4 digit centering inside their boxes, sphere edge alpha, gold traces
(combiner PRIM tint), banner arrows (unwalked DL region).

## Menu screen map (from the def table @ 0x8019D8BC + ovl1 def-offset scan)

String-range pairs per screen, with the draw functions found so far
(`lw def; lhu <off>(def)` pattern + text-helper calls):

| def+ | strings | screen | draw fn |
|---|---|---|---|
| 0x28 | 167-177 | MAIN MENU + PLAYER (JUST PLAY…) | 0x803ADDA8 ✓ ported |
| 0x2C | 184-191 | MODE SELECT | 0x803A6B50 (decompiled, port pending) |
| 0x30 | 196-198 | YES/NO dialog | 0x803A5948 / 0x803A6F2C / 0x803A9088 / 0x803AA3D8 |
| 0x34 | 200-202 | REPAIR/RETRY | — |
| 0x38 | 205-220 | race stats | 0x803AD0D4 |
| 0x3C | 224-232 | records (best…) | 0x803ACA94 |
| 0x40 | 239-248 | circuits records | 0x803AC54C |
| 0x44 | 256-260 | car stats | 0x803AAF0C |
| 0x48 | 262-264 | stunt list | 0x803AECE4 |
| 0x58 | 304-308 | options (BEGINNER…) | 0x803A5948 / 0x803AB848 / 0x803AD57C |
| 0x64 | 330-333 | totals | 0x803AA3D8 |
| 0x68 | 335-348 | RACE STATS | 0x803AD57C |
| 0x6C | 350-356 | results (1ST…) | 0x8039B988 / 0x803A5948 |
| 0x70 | 362-371 | PAUSED | (not in scan — next) |
| 0x04-0x18 | 34-155 | car part sub-screens (RIM/COLOR…) | 0x803A44FC |

Track select + car select list screens draw from the car-name table
(0x8011FA70) rather than this string table — handlers to locate next
(same watchpoint recipe as menu_input_mode_select).

## Menu completion plan (in order)

1. Port mode-select draw (menu_mode_select.c → fe command list) — pattern
   established with the main menu.
2. Locate + port track-select and car-select (draw + input) — the two
   screens gating Single Race.
3. PAUSED (def+0x70) + results (def+0x6C).
4. Options/audio/video (def+0x58) + records screens.
5. Combiner decode (D9/E2/E3/EE/FC) for gold traces + banner arrows +
   sphere edge alpha.
6. Each screen's background via the mini-RDP (per-screen DL dumps like
   menu_dl_main_ds.bin).

## Levels with moving elements (workstream 2 — after menus)

Known so far:
- Track geometry = OBJS instance tables (155×0x68 @ 0x80345B60 on T1) +
  master grid; extracted statically for T1/T4.
- **DE01 = UV-scroll** command (skipped in extraction) — animated textures.
- Elevators/trains = animated instances. The per-frame instance transform
  lives in the same instance records (orient matrix / position fields) — the
  animation driver is the object-update path near track_geometry_process
  (0x8009C8F0) / the frame loop. Plan: watchpoint an elevator's instance
  position field while it moves in the emulator → find the updater →
  decompile → port into the app's instance update.
- The recomp's draw-distance docs give the culling/render side (func_8009EBC0
  etc.) for exact instance streaming.
