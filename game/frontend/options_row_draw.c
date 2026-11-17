/* OVERRIDE (hand decompilation) — wave2/loop.
 *   function : options_row_draw   ROM addr 0x8010A7A4   size 300 bytes
 *   source   : hand-corrected from cloud/work/ipa-groups/dot_menu_row_caller_20261005/
 *              group.c against the ROM disassembly (tools/port2/loop/mdis2.py).
 *   fixes    : the draft passed the ADDRESSES 0x801146BC/0x801146C0 as the colour pair
 *              (Color4 by value) — the ROM copies the two words stored there to
 *              0x80118E28/0x80118E2C; the pi/2 threshold is the ROM literal 0x801248D4.
 *   what     : options-menu row: colour by mode 0x80116D0C (1: by row slide angle
 *              0x8011650C[index].+8, else selected row 0x80116D9C -> 0x16), then the
 *              label at x-105 and the value at x+40 (state_utility).
 *   IPA      : index $a0, x $s1, y $s2, label $s3, value $s4 (argmaps.txt).
 * Bar: behavioural identity with the ROM (game/tests/oracle_loop/test.sh oracle). */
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
