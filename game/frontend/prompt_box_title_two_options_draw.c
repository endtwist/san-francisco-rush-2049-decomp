/*
 * prompt_box_title_two_options_draw — draws a prompt box slot with a title and two option lines.
 *
 * Helper of prompt_box_update. Draws the 44-byte rectangle record at 0x80153FD8 + row * 88 + col * 44 with its title (text_draw_wrapped, string buffer passed in) and two option lines, highlighted by flag.
 * Same drawing sequence as the wide branch of prompt_box_text_draw.
 *
 * ROM: 0x800DCDF4 (692 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_prompt_box_title_two_options_draw(s32 flag, s32 row, s32 col, u32 buf);

#define LOCK 0x801461D0u
#define UI   0x8017A4E0u

static void slot_locked(s32 sel)
{
    rom_osRecvMesg(LOCK, 0, 1);
    text_font_set(sel);
    rom_osSendMesg(LOCK, 0, 0);
}

void pp_prompt_box_title_two_options_draw(s32 flag, s32 row, s32 col, u32 buf)
{
    u32 r;
    s32 w, h, n, cx, base;

    text_color_set(1);
    slot_locked(11);
    r = 0x80153FD8u + (u32)(row * 88) + (u32)(col * 44);
    w = pp_ld_s16(r + 0x1C);
    h = pp_ld_s16(r + 0x1E) - 40;
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    text_draw_wrapped((s32)(s16)(w / 2 + pp_ld_s16(r + 0x18)), (s32)(s16)(h / 2 + pp_ld_s16(r + 0x1A) + 20), w, (s32)(s16)h, -1, 0, buf);
    n = text_line_height();
    cx = pp_ld_s16(r + 0x1C) / 2 + pp_ld_s16(r + 0x18);
    base = pp_ld_s16(r + 0x1E) + pp_ld_s16(r + 0x1A) - n * 3;
    slot_locked(flag ? 11 : 10);
    text_color_set(flag ? 1 : 0x16);
    text_draw((s32)(s16)cx, (s32)(s16)(base - (flag ? 0 : 1) + n), pp_ld_u32(pp_ld_u32(UI + 4) + 0x3B0));
    slot_locked(flag ? 10 : 11);
    text_color_set(flag ? 0x16 : 1);
    text_draw((s32)(s16)cx, (s32)(s16)(base - (flag ? 1 : 0)), pp_ld_u32(pp_ld_u32(UI + 0x10) + pp_ld_u16(pp_ld_u32(UI + 0xC) + 0x32) * 4u));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
}

PPRet pp_thunk_prompt_box_title_two_options_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_prompt_box_title_two_options_draw((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_title_two_options_draw = { "prompt_box_title_two_options_draw", 0x800DCDF4u, "iiii", 'v', 32, pp_thunk_prompt_box_title_two_options_draw, 'o' };
