/*
 * prompt_box_title_two_options_draw — draws a prompt box slot with a title and two option lines.
 *
 * Helper of prompt_box_update. One 44-byte rectangle record (0x80153FD8 + row * 88 + col * 44) gets its title (drawn with text_draw_wrapped) and two option lines (the
 * language string 0x3B0 and the menu-asset string the header names), the one the flag selects drawn in the highlight colour.
 *
 * Native: the rectangle record is prompt_boxes[row * 2 + col] (x, y, width and height are its arg[0 .. 3]); the title is a byte string the caller owns, handed on to the
 * text calls as its N64 address (the thunk gives the function a read-only view of it); the option strings are entries of the language table (native/nat_str.h): the
 * string table of the menu assets is lang_text.strings with its header lang_text.header. A record outside the eight is a fault. The text calls stay registry calls.
 *
 * ROM: 0x800DCDF4 (692 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_str.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"
void pp_text_draw(s16 x, s16 y, const u8 *object);
void pp_text_draw_wrapped(s16 x, s16 y, s16 width, s16 height, s16 page, s16 skip_lines, u8 *str);

s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
s16 pp_text_line_height(void);

void pp_prompt_box_title_two_options_draw(s32 flag, s32 row, s32 col, const u8 *buf);

#define LOCK nat_map_n64(&arr_801461C0[4])   /* the text display lock */

static void slot_locked(s32 sel)
{
    rom_osRecvMesg(LOCK, 0, 1);
    pp_text_font_set(sel);
    rom_osSendMesg(LOCK, 0, 0);
}

void pp_prompt_box_title_two_options_draw(s32 flag, s32 row, s32 col, const u8 *buf)
{
    const PromptBox *r;
    s32 w, h, n, cx, base;

    pp_text_color_set(1);
    slot_locked(11);
    r = &NAT_AT(prompt_boxes, row * 2 + col);
    w = r->arg[2];
    h = r->arg[3] - 40;
    justify = 1;
    justify_v = 1;
    pp_text_draw_wrapped((s32)(s16)(w / 2 + r->arg[0]), (s32)(s16)(h / 2 + r->arg[1] + 20), w, (s32)(s16)h, -1, 0, buf);
    n = pp_text_line_height();
    cx = r->arg[2] / 2 + r->arg[0];
    base = r->arg[3] + r->arg[1] - n * 3;
    slot_locked(flag ? 11 : 10);
    pp_text_color_set(flag ? 1 : 0x16);
    pp_text_draw((s32)(s16)cx, (s32)(s16)(base - (flag ? 0 : 1) + n), nat_str_entry(lang_text.strs, 0x3B0));
    slot_locked(flag ? 10 : 11);
    pp_text_color_set(flag ? 0x16 : 1);
    pp_text_draw((s32)(s16)cx, (s32)(s16)(base - (flag ? 1 : 0)), nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x32) * 4u));
    justify_v = 3;
    justify = 0;
}

PPRet pp_thunk_prompt_box_title_two_options_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_prompt_box_title_two_options_draw((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, nat_bytes_view(a[3].v.i, 1));
    return r;
}
const PPPortInfo pp_info_prompt_box_title_two_options_draw = { "prompt_box_title_two_options_draw", 0x800DCDF4u, "iiii", 'v', 32, pp_thunk_prompt_box_title_two_options_draw, 'o' };
