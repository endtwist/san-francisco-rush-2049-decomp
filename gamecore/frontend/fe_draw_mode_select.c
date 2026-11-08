/* ============================================================================
 * SELECT MODE screen draw — 0x803A6B50 (ovl1, 964 B). T1 hand port.
 *
 * Called by the UI frame driver (0x800A04C4) through the screen object
 * whose draw pointer lives at 0x803B4670. Draws the title (centered, big
 * font), the help quad, and the 7 mode items (SINGLE RACE .. BATTLE, string
 * table index from menu def +0x2C) with the selection highlight.
 *
 * UI context 0x8017A4E0: +0x04 screen strings (+0x74 quad label, +0xA0
 * title string), +0x0C menu def (+0x28 / +0x2C first string index),
 * +0x10 string-pointer table.
 * Item 3D records 0x803B42F4 + i*0x40: +0x08 f32 highlight timer, +0x30 vec3
 * node projected by title_pos_calc; screen-active flag 0x803B4634.
 * Fade thresholds: f32 @ 0x803B9820/24/28/2C/30. Underline colours: words
 * @ 0x801146BC / 0x801146C0.
 *
 * Validation: differential vs ROM code on the SELECT MODE dump, several
 * selection/activity/timer states (test/fe_diff.c "mode_draw_*"); every
 * draw-helper call (text, colour, font, quad, underline, fade) matches with
 * identical arguments, including the projected item positions.
 * ==========================================================================*/
#include "fe_native.h"

#define UI_CTX 0x8017A4E0u

void fe_title_pos_calc_800A6244(u32 idx, u32 node, u32 gfx, u32 cam_out, u32 xy_out);

/* title_pos_calc called through the ABI (5th arg on the virtual stack) */
static void title_pos(u32 sp, u32 node, u32 xy_out)
{
    fe_stackarg(sp, 0, xy_out);
    fe_inv4(0x800A6244u, 0, node, 0x80150B70u, 0);
}

static void underline(void)
{
    fe_inv2(0x800BEA3Cu, fe_r32(0x801146BCu), fe_r32(0x801146C0u));
}

u32 fe_draw_mode_select_803A6B50(u32 arg)
{
    u32 sp = fe_frame_push(0x90);
    (void)arg;
    s16 x = 0xA0, y = 0x0A;
    u32 ctx_strings = fe_r32(UI_CTX + 0x04);

    fe_invf(0x800B65B4u, 0.0f, 0.0f, 0, 0, 0);        /* ui_text_frame_begin(0) */
    fe_inv1(0x800B42F0u, 13);                          /* set_font_size(13) */
    fe_inv1(0x800B74A0u, 1);                           /* set_text_color(1) */

    if (fe_rs32(0x803B4634u) == 1) {                   /* animated layout */
        fe_inv2(0x800B669Cu, 0, 1);                    /* ui_calc(0,1) */
        title_pos(sp, 0x803B4624u, sp + 0x58);
        x = fe_rs16(sp + 0x58);
        y = fe_rs16(sp + 0x5A);
    }

    /* title, centered on x */
    ctx_strings = fe_r32(UI_CTX + 0x04);
    u32 title = fe_r32(ctx_strings + 0xA0);
    s16 tx = (s16)fe_inv2(0x800B71A0u, title, (u32)(s32)x);   /* text_center_x */
    fe_inv3(0x800B71D4u, (u32)(s32)tx, (u32)(s32)y, title);   /* draw_text */
    y = (s16)(y + 2 * (s32)fe_inv0(0x800B3F50u));             /* line_height */

    if (fe_rs16(0x8014A108u) == 1) {
        fe_inv4(0x800B4360u, sp + 0x5C, 0x803B8854u, (u32)(s32)fe_rs16(0x8014A108u),
                fe_r32(fe_r32(UI_CTX + 0x04) + 0x74));
    } else {
        u32 def = fe_r32(UI_CTX + 0x0C), tab = fe_r32(UI_CTX + 0x10);
        fe_inv4(0x800B4360u, sp + 0x5C, 0x803B885Cu, (u32)(s32)fe_rs16(0x8014A108u),
                fe_r32(tab + fe_r16(def + 0x28) * 4u));
    }

    fe_inv1(0x800B74A0u, 10);                          /* set_text_color(10) */
    y = (s16)(y + 2 * (s32)fe_inv0(0x800B3F50u));
    fe_inv1(0x800B42F0u, 10);                          /* set_font_size(10) */

    for (s32 i = 0; i < 7; i++) {
        if (!fe_inv1(0x80399394u, (u32)i)) continue;   /* item active */
        fe_inv1(0x800B74A0u, i == fe_rs32(0x803B469Cu) ? 0x16u : 1u);

        if (fe_rs32(0x803B4634u) == 1) {
            u32 rec = 0x803B42F4u + (u32)i * 0x40u;
            f32 t = fe_rf32(rec + 8);
            if (fe_rf32(0x803B9820u) < t && t < fe_rf32(0x803B9824u)) continue;  /* hidden */
            if (fe_rf32(0x803B9828u) < t && t < fe_rf32(0x803B982Cu))
                fe_invf(0x800ED66Cu, 128.0f, 0.0f, 0, 0, 0);   /* ui_fade(128) */
            else
                fe_invf(0x800ED66Cu, -1.0f, 0.0f, 0, 0, 0);    /* ui_fade(-1) */
            if (fe_rf32(rec + 8) < fe_rf32(0x803B9830u)) {
                underline();
                fe_inv1(0x800B74A0u, 1);
            } else {
                underline();
                fe_inv1(0x800B74A0u, 0x16);
            }
            title_pos(sp, rec + 0x30, sp + 0x58);
            x = (s16)(fe_rs16(sp + 0x58) - 0x2D);
            y = fe_rs16(sp + 0x5A);
        }
        u32 def = fe_r32(UI_CTX + 0x0C), tab = fe_r32(UI_CTX + 0x10);
        u32 str = fe_r32(tab + fe_r16(def + 0x2C) * 4u + (u32)i * 4u);
        fe_inv3(0x800B71D4u, (u32)(s32)x, (u32)(s32)y, str);
        y = (s16)(y + (s32)fe_inv0(0x800B3F50u));
    }

    fe_inv2(0x800B669Cu, 0, 3);                        /* ui_calc(0,3) */
    fe_invf(0x800ED66Cu, -1.0f, 0.0f, 0, 0, 0);        /* ui_fade(-1) */
    underline();
    fe_invf(0x800B65B4u, -1.0f, 0.0f, 0, 0, 0);        /* ui_text_frame_begin(-1) */
    fe_frame_pop(0x90);
    return 1;
}
