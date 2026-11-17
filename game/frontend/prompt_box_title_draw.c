/*
 * prompt_box_title_draw — draws the title of a prompt box slot.
 *
 * Helper of prompt_box_update: draws the string buffer (third argument) as the title of the 44-byte rectangle record at 0x80153FD8 + row * 88 + col * 44, using text_draw_wrapped under the text lock.
 *
 * ROM: 0x800DC88C (264 bytes)
 */
#include "pp_rt.h"

void pp_prompt_box_title_draw(s32 row, s32 col, u32 buf);

#define LOCK 0x801461D0u

void pp_prompt_box_title_draw(s32 row, s32 col, u32 buf)
{
    u32 r;
    s32 w, h;

    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(11));
    pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(LOCK), pp_ai(0), pp_ai(0));
    pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
    r = 0x80153FD8u + (u32)(row * 88) + (u32)(col * 44);
    w = pp_ld_s16(r + 0x1C);
    h = pp_ld_s16(r + 0x1E);
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    pp_call_v(0x800BE078u, "iiiiiii", "text_draw_wrapped", 7, pp_ai((u32)(s32)(s16)(w / 2 + pp_ld_s16(r + 0x18))),
              pp_ai((u32)(s32)(s16)(h / 2 + pp_ld_s16(r + 0x1A))), pp_ai((u32)w), pp_ai((u32)h),
              pp_ai((u32)-1), pp_ai(0), pp_ai(buf));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
}

PPRet pp_thunk_prompt_box_title_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_prompt_box_title_draw((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_title_draw = { "prompt_box_title_draw", 0x800DC88Cu, "iii", 'v', 32, pp_thunk_prompt_box_title_draw, 'o' };
