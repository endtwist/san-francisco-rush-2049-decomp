/*
 * prompt_box_text_draw — draws the text of a prompt box slot.
 *
 * row and col come from the caller's argument home slots (prompt_box_update) and select a 44-byte slot record at 0x80153FD8 + 88 * row + 44 * col (x, y, width and height as s16 at +0x18..+0x1E). It builds the
 * string (text_strcpy and text_strcat) in a 256-byte buffer and draws it centred in the rectangle; outside the front-end states (none of the bits 0x7C03FFFE set in 0x801174B4) it draws two more lines. Each draw runs
 * under the 0x801461D0 text lock.
 *
 * ROM: 0x800DD0C0 (908 bytes)
 * Native: the slot record is prompt_boxes[row * 2 + col] (x, y, width, height are its arg[0 .. 3], the option flag its enabled byte; a record outside the eight is a fault); the game
 * state is gstate; the string pieces are entries of the language table (native/nat_str.h) and of the menu-asset table (lang_text.strings with the header halfword +0x32); the
 * string buffer is a local array at its frame address (nat_frame_local) for the text_strcpy / text_strcat callees.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "rom_calls.h"
void pp_text_draw(s16 x, s16 y, const u8 *object);

s32 pp_text_font_set(s32 selection);
void pp_text_color_set(s32 mode);
s16 pp_text_line_height(void);

#undef prompt_box_text_draw /* rom_calls.h: the registry call macro of this function */

void pp_prompt_box_text_draw(s32 row, s32 col);

#define LOCK nat_map_n64(&arr_801461C0[4])   /* the text display lock */

static void slot_locked(s32 sel)
{
    rom_osRecvMesg(LOCK, 0, 1);
    pp_text_font_set(sel);
    rom_osSendMesg(LOCK, 0, 0);
}

void pp_prompt_box_text_draw(s32 row, s32 col)
{
    u8 str[268];
    u32 buf;
    s32 wide = (gstate & 0x7C03FFFEu) == 0;
    s32 v1, s4, a2, x, y, h;
    const PromptBox *r;

    buf = nat_frame_local(str, sizeof str, 0x1B8, 0xAC);
    slot_locked(11);
    pp_text_color_set(1);
    text_strcpy(buf, nat_map_n64(nat_str_entry(lang_text.strs, 0x1A0)));
    text_strcat(buf, nat_map_n64(nat_str_entry(lang_text.strs, wide ? 0x19C : 0x198)));
    justify = 1;
    justify_v = 1;
    v1 = wide ? 40 : 20;
    s4 = wide ? 40 : 20;
    r = &NAT_AT(prompt_boxes, row * 2 + col);
    a2 = r->arg[2];
    h = r->arg[3];
    x = (s16)(a2 / 2 + r->arg[0]);
    y = (s16)((h - v1) / 2 + r->arg[1] + 20);
    text_draw_wrapped(x, y, a2, (s32)(s16)(h - s4), -1, 0, buf);
    if (wide) {
        s32 n = pp_text_line_height();
        s32 cx = r->arg[2] / 2 + r->arg[0];
        s32 base = r->arg[3] + r->arg[1] - n * 3;
        s32 flag;

        flag = r->enabled;
        slot_locked(flag ? 11 : 10);
        pp_text_color_set(flag ? 1 : 0x16);
        pp_text_draw((s32)(s16)cx, (s32)(s16)(base - (flag ? 0 : 1) + n), nat_str_entry(lang_text.strs, 0x3B0));
        slot_locked(flag ? 10 : 11);
        pp_text_color_set(flag ? 0x16 : 1);
        pp_text_draw((s32)(s16)cx, (s32)(s16)(base - (flag ? 1 : 0)), nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x32) * 4u));
    }
    justify_v = 3;
    justify = 0;
    slot_locked(11);
    nat_local_release(str);
}

PPRet pp_thunk_prompt_box_text_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_prompt_box_text_draw((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_prompt_box_text_draw = { "prompt_box_text_draw", 0x800DD0C0u, "ii", 'v', 32, pp_thunk_prompt_box_text_draw, 'o' };
