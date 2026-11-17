/*
 * results_cell_box_draw — appends the display-list commands that draw one filled results cell.
 *
 * Writes RDP commands to the 2D list (cursor 0x80149438): pipe sync, a fill-mode setup and a fill colour taken from the four bytes at arg2 (r, g, b, a), then the rectangle fill; the draw-mode cache
 * 0x8014A248 is reset afterwards.
 *
 * ROM: 0x80100D5C (252 bytes)
 */
#include "pp_rt.h"

void pp_results_cell_box_draw(s32 ipa_t1, s32 ipa_t2, u32 arg2, s32 ipa_t3, s32 ipa_t4);

void pp_results_cell_box_draw(s32 ipa_t1, s32 ipa_t2, u32 arg2, s32 ipa_t3, s32 ipa_t4)
{
    {
        s32 temp_v1;
        s32 temp_v1_2;
        s32 temp_v1_3;
        s32 temp_v1_4;
        s32 temp_v1_5;
        temp_v1 = pp_ld_s32(0x80149438u);
        pp_st_s32(0x80149438u, temp_v1 + 8);
        pp_st_s32((u32)temp_v1 + 4 * 1u, 0);
        pp_st_s32((u32)temp_v1 + 0 * 1u, (s32)3875536896u);
        temp_v1_2 = pp_ld_s32(0x80149438u);
        pp_st_s32(0x80149438u, temp_v1_2 + 8);
        pp_st_s32((u32)temp_v1_2 + 4 * 1u, 1048576);
        pp_st_s32((u32)temp_v1_2 + 0 * 1u, (s32)3992977408u);
        temp_v1_3 = pp_ld_s32(0x80149438u);
        pp_st_s32(0x80149438u, temp_v1_3 + 8);
        pp_st_s32((u32)temp_v1_3 + 0 * 1u, (s32)4194304000u);
        pp_st_s32((u32)temp_v1_3 + 4 * 1u, pp_ld_u8(arg2 + 3 * 1u) | (pp_ld_u8(arg2 + 0 * 1u) << 24) | (pp_ld_u8(arg2 + 1 * 1u) << 16) | (pp_ld_u8(arg2 + 2 * 1u) << 8));
        temp_v1_4 = pp_ld_s32(0x80149438u);
        pp_st_s32(0x80149438u, temp_v1_4 + 8);
        pp_st_s32((u32)temp_v1_4 + 4 * 1u, (s32)4294833915u);
        pp_st_s32((u32)temp_v1_4 + 0 * 1u, (s32)4244635647u);
        temp_v1_5 = pp_ld_s32(0x80149438u);
        pp_st_s32(0x80149438u, temp_v1_5 + 8);
        pp_st_s32((u32)temp_v1_5 + 0 * 1u, (s32)((u32)(((ipa_t1 + ipa_t2) & 1023) << 14) | 4127195136u | (u32)(((ipa_t3 + ipa_t4) & 1023) * 4)));
        pp_st_s32((u32)temp_v1_5 + 4 * 1u, ((ipa_t1 & 1023) << 14) | ((ipa_t3 & 1023) * 4));
        pp_st_s32(0x8014A248u, -1);
    }
}

PPRet pp_thunk_results_cell_box_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_cell_box_draw((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_results_cell_box_draw = { "results_cell_box_draw", 0x80100D5Cu, "iiiii", 'v', 32, pp_thunk_results_cell_box_draw, 'g' };
