/*
 * options_row_draw — draws one row of the options menu.
 *
 * index is the row, x and y its position, label and value the strings. The text colour comes from the row's slide angle (0x8011650C table) when the list mode 0x80116D0C is 1, otherwise the selected
 * row (0x80116D9C) gets colour 0x16. The shadow colours are copied from the words at 0x801146BC / 0x801146C0 to 0x80118E28 / 0x80118E2C. The label is drawn at x - 105 and the value at x + 40.
 *
 * ROM: 0x8010A7A4 (300 bytes)
 */
#include "pp_rt.h"

static void w2_colour(s32 c) { pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai((u32)c)); }

void pp_options_row_draw(s32 index, s32 x, s32 y, u32 label, u32 value);

/* options_row_draw @ 0x8010A7A4: hand decompiled (wave2/loop) */
void pp_options_row_draw(s32 index, s32 x, s32 y, u32 label, u32 value)
{
    PP_FRAME(_fp, 0x38);
    (void)_fp;
    if (pp_ld_s32(0x80116D0Cu) == 1) {
        f32 a = pp_ld_f32(0x80116514u + (u32)(index << 6));
        u32 c0 = pp_ld_u32(0x801146BCu), c1 = pp_ld_u32(0x801146C0u);
        pp_st_u32(0x80118E28u, c0);
        pp_st_u32(0x80118E2Cu, c1);
        w2_colour(a < pp_ld_f32(0x801248D4u) ? 1 : 0x16);
    } else {
        w2_colour(index == pp_ld_s16(0x80116D9Cu) ? 0x16 : 1);
    }
    s32 ry = (s16)y;
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)(x - 0x69)), pp_ai((u32)ry), pp_ai(label));
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)(x + 0x28)), pp_ai((u32)ry), pp_ai(value));
}

PPRet pp_thunk_options_row_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_options_row_draw((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_options_row_draw = { "options_row_draw", 0x8010A7A4u, "iiiii", 'v', 32, pp_thunk_options_row_draw, 'o' };
