/*
 * prompt_box_title_draw — draws the title of a prompt box slot.
 *
 * Helper of prompt_box_update: draws the string buffer (third argument) as the title of the 44-byte rectangle record at 0x80153FD8 + row * 88 + col * 44, using text_draw_wrapped under the text lock.
 *
 * Native: the rectangle record is prompt_boxes[row * 2 + col] (x, y, width and height are its arg[0 .. 3]); the title is a byte string the caller owns, handed on to
 * text_draw_wrapped as its N64 address (the thunk gives the function a read-only view of it). A record outside the eight is a fault. The
 * text calls stay registry calls.
 *
 * ROM: 0x800DC88C (264 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);

s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);

void pp_prompt_box_title_draw(s32 row, s32 col, const u8 *buf);

#define LOCK nat_map_n64(&arr_801461C0[4])   /* the text display lock */

void pp_prompt_box_title_draw(s32 row, s32 col, const u8 *buf)
{
    const PromptBox *r;
    s32 w, h;

    rom_osRecvMesg(LOCK, 0, 1);
    pp_text_font_set(11);
    rom_osSendMesg(LOCK, 0, 0);
    pp_text_color_set(1);
    r = &NAT_AT(prompt_boxes, row * 2 + col);
    w = r->arg[2];
    h = r->arg[3];
    justify = 1;
    justify_v = 1;
    pp_text_draw_wrapped((s32)(s16)(w / 2 + r->arg[0]), (s32)(s16)(h / 2 + r->arg[1]), w, h, -1, 0, buf);
    justify_v = 3;
    justify = 0;
}

PPRet pp_thunk_prompt_box_title_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_prompt_box_title_draw((s32)a[0].v.i, (s32)a[1].v.i, nat_bytes_view(a[2].v.i, 1));
    return r;
}
const PPPortInfo pp_info_prompt_box_title_draw = { "prompt_box_title_draw", 0x800DC88Cu, "iii", 'v', 32, pp_thunk_prompt_box_title_draw, 'o' };
