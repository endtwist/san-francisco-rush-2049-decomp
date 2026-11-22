/*
 * text_cmd_queue_replay — applies the saved text style for the current menu mode.
 *
 * Does nothing while the byte at 0x8011474C is 0. Otherwise, under the display
 * lock (0x801461D0), it stores arg in 0x8011473C, loads the default style
 * (text_style_defaults), selects fonts (text_font_set) and passes the style
 * state at 0x80149D92 to 0x80149DD8 through text_char_spacing_set and text_line_spacing_set.
 *
 * ROM: 0x800ED804 (712 bytes)
 * Native: the queue is text_cmd_buf[] with its length word text_cmd_count (written by text_draw_string): records 0 font, 1 line gap, 2 character gap, 3 position,
 * 4 fade, 5 colour, 6 string; the 4-byte fade of record 4 is the float's big-endian bits, handed to screen_fade_set. A string record's text is handed to text_glyphs_emit
 * as the N64 address of its bytes in the queue.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_text.h"
#include "rom_calls.h"
#undef screen_fade_set   /* the function itself is called, not the registry macro */
void pp_text_glyphs_emit(const u8 *str, u32 length);
void pp_text_style_defaults(u32 *rgba, f32 *amount, s16 *x, s16 *y, s8 *bank, s8 *mode, s8 *variant);
void pp_text_line_spacing_set(s16 a);
void pp_text_char_spacing_set(s16 a);
void screen_fade_set(f32 amount);
void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d);
s32 pp_text_font_set(s32 selection);

#undef text_cmd_queue_replay /* rom_calls.h: the registry call macro of this function */

void pp_text_cmd_queue_replay(s32 arg);

#define QLOCK 0x801461D0u

static u32 q_at(s32 i)
{
    return NAT_AT(text_cmd_buf, i).byte;
}

void pp_text_cmd_queue_replay(s32 arg)
{
    s32 i;
    s32 n;
    s32 p;

    if (nat_text_q_on_get() == 0)
        return;
    rom_osRecvMesg(QLOCK, 0, 1);
    unk_8011473C = (s8)arg;
    pp_text_style_defaults(&text.color, &text_801146BC.fade_amount, &text.x, &text.y, &text.font, &text.line_gap, (s8 *)&text.char_gap);
    pp_text_font_set((s32)text.font);
    text.flags = text.flags & 32768;
    n = text_cmd_count;
    for (i = 0; i < n; ) {
        u32 op = q_at(i);

        p = i + 1;
        i++;
        if (op >= 7)
            continue;
        switch (op) {
        case 0:
            i++;
            pp_text_font_set((s32)q_at(p));
            n = text_cmd_count;
            break;
        case 1:
            i++;
            pp_text_line_spacing_set((s16)q_at(p));
            n = text_cmd_count;
            break;
        case 2:
            i++;
            pp_text_char_spacing_set((s16)q_at(p));
            n = text_cmd_count;
            break;
        case 3: {
            s16 x = (s16)((q_at(p) << 8) | q_at(p + 1));
            s16 y = (s16)((q_at(p + 2) << 8) | q_at(p + 3));

            if (x != -32768)
                text.x = x;
            if (y != -32768)
                text.y = y;
            i = i + 4;
            break;
        }
        case 4: {
            u32 bits = (q_at(p) << 24) | (q_at(p + 1) << 16) | (q_at(p + 2) << 8) | q_at(p + 3);
            f32 fade;

            i = i + 4;
            memcpy(&fade, &bits, sizeof fade);
            screen_fade_set(fade);
            n = text_cmd_count;
            break;
        }
        case 5:
            pp_set_text_rgba(q_at(p), q_at(p + 1), q_at(p + 2), q_at(p + 3));
            i = i + 4;
            n = text_cmd_count;
            break;
        case 6: {
            s32 len = (s32)q_at(p);

            i++;
            pp_text_glyphs_emit(&NAT_AT(text_cmd_buf, i), len);
            n = text_cmd_count;
            i = i + len;
            break;
        }
        }
    }
    rom_osSendMesg(QLOCK, 0, 0);
}

PPRet pp_thunk_text_cmd_queue_replay(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_text_cmd_queue_replay((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_text_cmd_queue_replay = { "text_cmd_queue_replay", 0x800ED804u, "i", 'v', 32, pp_thunk_text_cmd_queue_replay, 'g' };
