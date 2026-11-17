/*
 * prompt_box_title_three_options_draw — draws a prompt box slot with a title and three option lines.
 *
 * Helper of prompt_box_update. One 44-byte rectangle record (0x80153FD8 + row * 88 + col * 44) gets its title (drawn with text_draw_wrapped) and three option lines, each highlighted by its flag (line 3 is lit
 * when either flag is set). Its inputs arrive in registers and the caller's outgoing stack words: flag1, row, col, flag2, the title buffer and the three strings.
 *
 * ROM: 0x800DC99C (820 bytes)
 */
#include "pp_rt.h"

void pp_prompt_box_title_three_options_draw(s32 f1, s32 row, s32 col, s32 f2, u32 buf, u32 str1, u32 str2, u32 str3);

#define LOCK 0x801461D0u

static void slot_locked(s32 sel)
{
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai((u32)sel));
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(0));
}

void pp_prompt_box_title_three_options_draw(s32 f1, s32 row, s32 col, s32 f2, u32 buf, u32 str1, u32 str2, u32 str3)
{
    u32 r;
    s32 w, h, n, cx, base, any = f1 != 0 || f2 != 0;

    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    slot_locked(11);
    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
    r = 0x80153FD8u + (u32)(row * 88) + (u32)(col * 44);
    w = pp_ld_s16(r + 0x1C);
    h = pp_ld_s16(r + 0x1E) - 40;
    pp_call_v(0x800BE078u, "iiiiiii", "text_draw_wrapped", 7, pp_ai((u32)(s32)(s16)(w / 2 + pp_ld_s16(r + 0x18))),
              pp_ai((u32)(s32)(s16)(h / 2 + pp_ld_s16(r + 0x1A) + 20)), pp_ai((u32)w), pp_ai((u32)(s32)(s16)h),
              pp_ai((u32)-1), pp_ai(0), pp_ai(buf));
    n = (s32)pp_call_i(0x800B3F50u, "", "text_line_height", 0);
    cx = (s16)(pp_ld_s16(r + 0x1C) / 2 + pp_ld_s16(r + 0x18));
    base = pp_ld_s16(r + 0x1E) + pp_ld_s16(r + 0x1A) - n * 3;
    slot_locked(f1 ? 10 : 11);
    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(f1 ? 0x16 : 1));
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)cx), pp_ai((u32)(s32)(s16)(base - (f1 ? 1 : 0))),
              pp_ai(str1));
    slot_locked(f2 ? 10 : 11);
    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(f2 ? 0x16 : 1));
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)cx),
              pp_ai((u32)(s32)(s16)(base - (f2 ? 1 : 0) + n)), pp_ai(str2));
    slot_locked(any ? 11 : 10);
    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(any ? 1 : 0x16));
    pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)cx),
              pp_ai((u32)(s32)(s16)(base - (any ? 0 : 1) + n * 2)), pp_ai(str3));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
}

PPRet pp_thunk_prompt_box_title_three_options_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_prompt_box_title_three_options_draw((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, a[4].v.i, a[5].v.i,
                            a[6].v.i, a[7].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_title_three_options_draw = { "prompt_box_title_three_options_draw", 0x800DC99Cu, "iiiiiiii", 'v', 32, pp_thunk_prompt_box_title_three_options_draw, 'o' };
