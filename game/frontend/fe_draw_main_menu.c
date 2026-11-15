/* ============================================================================
 * MAIN MENU (game state 0x10) — ovl1 draw + item activity. T1 hand ports.
 *
 * Supersedes Rush2049-Mac/Sources/RushFrontend/fe_draw_main_menu.c (doc 037),
 * which emitted an approximate command list. Corrections found by this
 * differential port:
 *   - 0x800B4360 is sprintf(buf, fmt, ...) (it calls the libc vsprintf at
 *     0x80002CD0), not a textured quad: the "1 2 3 4" player-count boxes are
 *     the digits sprintf'd with "%d" (0x803B8CDC) and drawn centered;
 *   - the white item colour is set with set_text_rgba(0xE0,0xE0,0xE0,0xFF)
 *     (0x800B7360), not set_text_color(1);
 *   - player digits: colour 3 for j >= 0x803B6A6C, else 0x16 for the current
 *     player count (0x8014A108) unless the 0x803B6A68 lock flag is set (then 0);
 *   - title_pos_calc clamps with the ROM limits at 0x80123BD4/D8.
 * ==========================================================================*/
#include "fe_native.h"

#define UI_CTX 0x8017A4E0u

/* main_menu_item_active — 0x8038F744 (ovl1, 88 B).
 * Byte table 0x803B65E4[item]; item 7 also needs bit 0x100 of 0x80156944;
 * item 6 is overridden by the byte at 0x801164A1.
 * Validation: test/fe_diff.c "main_item_active_*". */
s32 fe_main_item_active_8038F744(s32 item)
{
    s32 v = fe_rs8(0x803B65E4u + (u32)item);
    if (item == 7 && !(fe_r32(0x80156944u) & 0x100)) v = 0;
    if (0x803B65E4u + (u32)item == 0x803B65EAu) v = fe_rs8(0x801164A1u);
    return (s8)v;
}

static void title_pos(u32 sp, u32 node, u32 xy_out)
{
    fe_stackarg(sp, 0, xy_out);
    fe_inv4(0x800A6244u, 0, node, 0x80150B70u, 0);
}
static void underline(void) { fe_inv2(0x800BEA3Cu, fe_r32(0x801146BCu), fe_r32(0x801146C0u)); }

/* main_menu_draw — 0x803ADDA8 (ovl1, 1048 B). Called by 0x803AE1C0.
 * Validation: differential vs ROM code on the MAIN MENU dump with timer /
 * player-count / lock perturbations (test/fe_diff.c "main_draw_*"). */
void fe_draw_main_menu_803ADDA8(void)
{
    u32 sp = fe_frame_push(0x70);
    fe_invf(0x800B65B4u, 0.0f, 0.0f, 0, 0, 0);        /* ui_text_frame_begin(0) */
    fe_inv2(0x800B669Cu, 0, 1);                        /* ui_calc(0,1) */
    title_pos(sp, 0x803B68D4u, sp + 0x38);
    f32 fy = (f32)fe_rs16(sp + 0x3A);
    s16 x = fe_rs16(sp + 0x38);
    fe_inv1(0x800B42F0u, 13);                          /* set_font_size(13) */
    fe_inv1(0x800B74A0u, 1);                           /* set_text_color(1) */
    u32 title = fe_r32(fe_r32(UI_CTX + 4) + 0x9C);     /* "START GAME" */
    s16 tx = (s16)fe_inv2(0x800B71A0u, title, (u32)(s32)x);
    fe_inv3(0x800B71D4u, (u32)(s32)tx, (u32)(s32)(s16)fe_trunc_w_s(fy), fe_r32(fe_r32(UI_CTX + 4) + 0x9C));
    fe_inv1(0x800B42F0u, 10);                          /* set_font_size(10) */

    f32 c_hi = fe_rf32(0x803B99C0u), c_lo = fe_rf32(0x803B99C4u);   /* fade window */
    f32 h_hi = fe_rf32(0x803B99C8u), h_lo = fe_rf32(0x803B99CCu);   /* hidden window */

    for (s32 i = 0; i < 10; i++) {
        if (!fe_inv1(0x8038F744u, (u32)i)) continue;
        u32 rec = 0x803B6610u + (u32)i * 0x3Cu;
        f32 t = fe_rf32(rec + 8);
        if (h_lo < t && t < h_hi) continue;                         /* hidden */
        if (c_lo < t && t < c_hi) fe_invf(0x800ED66Cu, 128.0f, 0.0f, 0, 0, 0);
        else                      fe_invf(0x800ED66Cu, -1.0f, 0.0f, 0, 0, 0);
        if (fe_rf32(rec + 8) < fe_rf32(0x803B99D0u)) {
            underline();
            fe_inv4(0x800B7360u, 0xE0, 0xE0, 0xE0, 0xFF);           /* set_text_rgba */
        } else {
            underline();
            fe_inv1(0x800B74A0u, 0x16);                             /* gold */
        }
        title_pos(sp, rec + 0x30, sp + 0x38);
        fy = (f32)fe_rs16(sp + 0x3A);
        x = (s16)(fe_rs16(sp + 0x38) - 0x23);
        u32 def = fe_r32(UI_CTX + 0x0C), tab = fe_r32(UI_CTX + 0x10);
        u32 str = fe_r32(tab + fe_r16(def + 0x28) * 4u + (u32)i * 4u);
        fe_inv3(0x800B71D4u, (u32)(s32)x, (u32)(s32)(s16)fe_trunc_w_s(fy), str);

        if (i == 0) {                                  /* PLAYERS 1-4 selector */
            title_pos(sp, 0x803B6898u, sp + 0x38);
            fy = (f32)fe_rs16(sp + 0x3A);
            s32 dx = fe_rs16(sp + 0x38) - 0x12;
            s16 dy = (s16)fe_trunc_w_s(fy);
            for (s32 j = 0; j < 4; j++, dx += 0x10) {
                fe_inv3(0x800B4360u, sp + 0x3C, 0x803B8CDCu, (u32)(j + 1));   /* sprintf "%d" */
                u32 col;
                if (fe_r32(0x803B6A68u) != 0)
                    col = j < fe_rs32(0x803B6A6Cu) ? 0 : 3;
                else if (!(j < fe_rs32(0x803B6A6Cu)))
                    col = 3;
                else
                    col = (j + 1 == fe_rs16(0x8014A108u)) ? 0x16 : 0;
                fe_inv1(0x800B74A0u, col);
                s16 cx = (s16)fe_inv2(0x800B71A0u, sp + 0x3C, (u32)(s32)(s16)dx);
                fe_inv3(0x800B71D4u, (u32)(s32)cx, (u32)(s32)dy, sp + 0x3C);
            }
        }
    }
    fe_invf(0x800ED66Cu, -1.0f, 0.0f, 0, 0, 0);
    fe_inv2(0x800B669Cu, 0, 3);
    underline();
    fe_invf(0x800B65B4u, -1.0f, 0.0f, 0, 0, 0);
    fe_frame_pop(0x70);
}
