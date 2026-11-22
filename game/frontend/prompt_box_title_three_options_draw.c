/*
 * prompt_box_title_three_options_draw — draws a prompt box slot with a title and three option lines.
 *
 * Helper of prompt_box_update. One 44-byte rectangle record (0x80153FD8 + row * 88 + col * 44) gets its title (drawn with text_draw_wrapped) and three option lines, each highlighted by its flag (line 3 is lit
 * when either flag is set). Its inputs arrive in registers and the caller's outgoing stack words: flag1, row, col, flag2, the title buffer and the three strings.
 *
 * Native: the rectangle record is prompt_boxes[row * 2 + col] (x, y, width and height are its arg[0 .. 3]); the title and the three option strings are byte
 * strings the caller owns, handed on to the text calls as their N64 addresses (the thunk gives the function read-only views of them). A record
 * outside the eight is a fault. The text calls stay registry calls.
 *
 * ROM: 0x800DC99C (820 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
void pp_text_draw(s16 x, s16 y, const u8 *object);
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);

s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
s16 pp_text_line_height(void);

void pp_prompt_box_title_three_options_draw(s32 f1, s32 row, s32 col, s32 f2, const u8 *buf, const u8 *str1, const u8 *str2, const u8 *str3);

#define LOCK nat_map_n64(&arr_801461C0[4])   /* the text display lock */

static void slot_locked(s32 sel)
{
    rom_osRecvMesg(LOCK, 0, 1);
    pp_text_font_set(sel);
    rom_osSendMesg(LOCK, 0, 0);
}

void pp_prompt_box_title_three_options_draw(s32 f1, s32 row, s32 col, s32 f2, const u8 *buf, const u8 *str1, const u8 *str2, const u8 *str3)
{
    const PromptBox *r;
    s32 w, h, n, cx, base, any = f1 != 0 || f2 != 0;

    justify = 1;
    justify_v = 1;
    slot_locked(11);
    pp_text_color_set(1);
    r = &NAT_AT(prompt_boxes, row * 2 + col);
    w = r->arg[2];
    h = r->arg[3] - 40;
    pp_text_draw_wrapped((s32)(s16)(w / 2 + r->arg[0]), (s32)(s16)(h / 2 + r->arg[1] + 20), w, (s32)(s16)h, -1, 0, buf);
    n = pp_text_line_height();
    cx = (s16)(r->arg[2] / 2 + r->arg[0]);
    base = r->arg[3] + r->arg[1] - n * 3;
    slot_locked(f1 ? 10 : 11);
    pp_text_color_set(f1 ? 0x16 : 1);
    pp_text_draw(cx, (s32)(s16)(base - (f1 ? 1 : 0)), str1);
    slot_locked(f2 ? 10 : 11);
    pp_text_color_set(f2 ? 0x16 : 1);
    pp_text_draw(cx, (s32)(s16)(base - (f2 ? 1 : 0) + n), str2);
    slot_locked(any ? 11 : 10);
    pp_text_color_set(any ? 1 : 0x16);
    pp_text_draw(cx, (s32)(s16)(base - (any ? 0 : 1) + n * 2), str3);
    justify_v = 3;
    justify = 0;
}

PPRet pp_thunk_prompt_box_title_three_options_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_prompt_box_title_three_options_draw((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, nat_bytes_view(a[4].v.i, 1),
                                           nat_bytes_view(a[5].v.i, 1), nat_bytes_view(a[6].v.i, 1), nat_bytes_view(a[7].v.i, 1));
    return r;
}
const PPPortInfo pp_info_prompt_box_title_three_options_draw = { "prompt_box_title_three_options_draw", 0x800DC99Cu, "iiiiiiii", 'v', 32, pp_thunk_prompt_box_title_three_options_draw, 'o' };
