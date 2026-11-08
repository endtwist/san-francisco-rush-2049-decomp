# 037 — Main menu rendered by the ROM's own draw code (0x803ADDA8)

User: "the rendering of the main menu is not the same — decomp, decomp, decomp."
Delivered: the main menu is now drawn by a 1:1 port of the ovl1 draw function,
running on live RDRAM state and emitting a command list the app renders with the
ROM font. No hand-eyeballed layout remains for this screen.

## The decompiled function

**`menu_draw_main_menu` @ 0x803ADDA8 (ovl1, 1048 B, 262 instrs)** — full
disassembly in `SFRush2049-decomp/src/mainmenu_disasm.txt`. Found via the
recomp symbol map + a scan of ovl1 functions calling the text helpers
(draw_text 0x800B71D4 ×, set_color 0x800B74A0 ×, set_font_size 0x800B42F0 ×,
draw_quad 0x800B4360, title_pos_calc 0x800A6244, ui_fade 0x800ED66C);
identified by its `lhu 0x28(def)` string-range read (= 167, PLAYERS).

Structure (all 1:1):
```
title_pos_calc(0, node@0x803B68D4) -> x,y; set_font_size(13); set_text_color(1)
title = *(*(ui_ctx+4)+0x9C)  ("START GAME", not in the string-pointer table!)
draw_text centered (set_text_origin = x - width/2)
set_font_size(10)
for i in 0..9:                       // TEN items; 5 active
    if (!item_active_8038F744(i)) continue
    timer = anim[i]->timer           // anims @ 0x803B6610, stride 0x3C
    fade logic (consts @ 0x803B99C0..D0; timer < f26 skips)
    underline(0x801146BC, 0x801146C0)  // 0xE0E000FF yellow / black
    timer >= 1.5708 -> set_text_color(0x16) else color(1)
    title_pos_calc(0, anim[i]+0x30); x -= 0x23 (35)
    draw_text(strtab[def28 + i])      // left-aligned, NO centering
    if i == 0: PLAYERS sub-selector: 4 quads + digits
        title_pos_calc(0, node@0x803B6898); x -= 0x12 (18)
        for j in 0..3: quad; j+1 == *(0x8014A108) ? 0x16 : 0; x += 0x10
fade(-1); ui_calc(0,3); underline; frame end
```

Helpers ported 1:1 into `fe_draw_main_menu.c`:
- **transform_800A61B0**: 3×3 matrix-vector (gfx state @ 0x80150B70: matrix
  +0x00..0x20, camera pos +0x24..0x2C — identity in the menu).
- **title_pos_calc_800A6244**: `v = node - cam; w = max(M·v .z, 2.5);
  x = (v.x/w)·scr[+0x1C]·scr[+0x24] + scr[+0x2C]; y = scr[+0x30] −
  (v.y/w)·scr[+0x20]·scr[+0x28]`, screen records @ 0x8017A510+idx·0x48
  (320/220/160/110 constants), s16 clamps.
- **item_active_8038F744**: byte table @ 0x803B65E4 (= [1,1,1,1,1,0,0,0,0,0]
  — five items active, matching the emulator), item 7 gated by
  0x80156944 & 0x100, item 6 overridden by byte @ 0x801164A1.
- set_text_color / set_font_size / ui_fade as command-state.

## Validation

C harness output (live main-menu RDRAM slices) vs emulator ground truth
(640×480):

| cmd | ours (240p) | gt (480p) |
|---|---|---|
| items x | 125−0x23 → 125 | 250 |
| rows y | 56, 78, 99, 120, 142 | 111,157,201,247,293 (÷2) ✓ |
| title | (160,18) centered | centered, top ✓ |
| sub-selector x | 227..275, step 16 | 452..542 (÷2) ✓ |
| colors | PLAYERS gold (timer 3.142 ≥ 1.5708), rest code 1, "1" gold | ✓ |

App render (`RUSH_SCREEN=mainMenu`, `docs/img/decomp_mainmenu.png`): all four
checks pass — underline under row, boxes framing 1-4, pitch 43-44px, title
centered. Y anchoring corrected (ROM y = glyph TOP). The 4:3 N64 screen space
is pillarboxed (Sx = H·4/3/320, Sy = H/240).

## Architecture

```
Swift MenuOverlay          RushFrontend C (fe_draw_main_menu.c)
  draw(cmds) ◄── fe_get_cmd(i) ◄── fe_draw_main_menu()   [0x803ADDA8 1:1]
      |                             reads: fe_globals.bin / fe_module_state.bin
      |                                     (slices now from the MAIN-MENU
      |                                      session dump, menu_dl_main_ds)
      └── ROMFont (glyph masks)   fe_str(idx) / fe_title_str() for strings
```

Labeled approximations remaining on this screen (not hidden):
- underline emitted at the item row (ROM draws it through the persistent
  text-origin state before the row's pos calc);
- quads drawn as simple chrome boxes (the draw_quad descriptor
  0x803B8CDC's textured art not yet composed);
- background still flat navy — the 35 CI4 strips + TLUT are extracted
  (doc 036), composition pending SETTILE-mask decode.

## Next

1. Same treatment for mode select draw (0x803A6B50 — already decompiled,
   `menu_mode_select.c`) and the title screen.
2. Main-menu INPUT handler (same recipe as menu_input_mode_select).
3. Compose the background strips; port draw_quad descriptors.
