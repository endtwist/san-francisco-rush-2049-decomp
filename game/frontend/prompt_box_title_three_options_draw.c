/*
 * prompt_box_title_three_options_draw — draws a prompt box slot with a title and three option lines.
 *
 * Helper of prompt_box_update. One 44-byte rectangle record (0x80153FD8 + row * 88 + col * 44) gets its title (drawn with text_draw_wrapped) and three option lines, each highlighted by its flag (line 3 is lit
 * when either flag is set). Its inputs arrive in registers and the caller's outgoing stack words: flag1, row, col, flag2, the title buffer and the three strings.
 *
 * ROM: 0x800DC99C (820 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_prompt_box_title_three_options_draw(s32 f1, s32 row, s32 col, s32 f2, u32 buf, u32 str1, u32 str2, u32 str3);

#define LOCK 0x801461D0u

static void slot_locked(s32 sel)
{
    rom_osRecvMesg(LOCK, 0, 1);
    text_font_set(sel);
    rom_osSendMesg(LOCK, 0, 0);
}

void pp_prompt_box_title_three_options_draw(s32 f1, s32 row, s32 col, s32 f2, u32 buf, u32 str1, u32 str2, u32 str3)
{
    u32 r;
    s32 w, h, n, cx, base, any = f1 != 0 || f2 != 0;

    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    slot_locked(11);
    text_color_set(1);
    r = 0x80153FD8u + (u32)(row * 88) + (u32)(col * 44);
    w = pp_ld_s16(r + 0x1C);
    h = pp_ld_s16(r + 0x1E) - 40;
    text_draw_wrapped((s32)(s16)(w / 2 + pp_ld_s16(r + 0x18)), (s32)(s16)(h / 2 + pp_ld_s16(r + 0x1A) + 20), w, (s32)(s16)h, -1, 0, buf);
    n = text_line_height();
    cx = (s16)(pp_ld_s16(r + 0x1C) / 2 + pp_ld_s16(r + 0x18));
    base = pp_ld_s16(r + 0x1E) + pp_ld_s16(r + 0x1A) - n * 3;
    slot_locked(f1 ? 10 : 11);
    text_color_set(f1 ? 0x16 : 1);
    text_draw(cx, (s32)(s16)(base - (f1 ? 1 : 0)), str1);
    slot_locked(f2 ? 10 : 11);
    text_color_set(f2 ? 0x16 : 1);
    text_draw(cx, (s32)(s16)(base - (f2 ? 1 : 0) + n), str2);
    slot_locked(any ? 11 : 10);
    text_color_set(any ? 1 : 0x16);
    text_draw(cx, (s32)(s16)(base - (any ? 0 : 1) + n * 2), str3);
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
