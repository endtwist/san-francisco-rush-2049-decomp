/*
 * text_cmd_queue_replay — applies the saved text commands for the current menu mode.
 *
 * Does nothing while the text queue is off. Otherwise, under the font lock, it stores `arg` in
 * text_replay_mode, loads the default style (text_style_defaults), selects the font (text_font_set) and
 * replays the queue text_cmd_buf (length text_cmd_count, written by text_draw_string): record 0 selects a
 * font, 1 sets the line gap, 2 the character gap, 3 the position, 4 a fade (the float's big-endian bits,
 * handed to screen_fade_set), 5 the colour and 6 draws a string (its bytes in the queue are handed to
 * text_glyphs_emit).
 *
 * ROM: 0x800ED804 (712 bytes)
 */
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_text.h"
#include "native/nat_lock_ids.h"
void pp_text_glyphs_emit(const u8 *str, u32 length);
void pp_text_style_defaults(u32 *rgba, f32 *amount, s16 *x, s16 *y, s8 *bank, s8 *mode, s8 *variant);
void pp_text_line_spacing_set(s16 a);
void pp_text_char_spacing_set(s16 a);
void screen_fade_set(f32 amount);
void pp_set_text_rgba(u8 a, u8 b, u8 c, u8 d);
s32 pp_text_font_set(s32 selection);


void pp_text_cmd_queue_replay(s32 arg);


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
    nat_lock_take(NAT_LOCK_FONT);
    text_replay_mode = (s8)arg;
    pp_text_style_defaults(&text.color, &text_defaults.fade_amount, &text.x, &text.y, &text.font, &text.line_gap, (s8 *)&text.char_gap);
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
    nat_lock_give(NAT_LOCK_FONT);
}
