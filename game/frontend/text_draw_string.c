/*
 * text_draw_string — lays out and draws one string.
 *
 * Called by text_draw. Measures the string (text_byte_len), copies it into the working buffer (memcpy, strcpy, strncpy) and passes each line to text_glyphs_emit, using the text state words around 0x80149D92 and 0x80149DD0.
 *
 * ROM: 0x800B6BEC (1280 bytes)
 * Native: the command queue is text_cmd_buf[] (800 bytes) with its length word text_cmd_count, the style the queue last recorded is the shadow_color / amount / x / y /
 * bank / mode / variant members of track_801527A4; the queue records are 0 font, 1 line gap, 2 character gap, 3 position, 4 fade, 5 colour, 6 string. The string is a
 * `const u8 *` into a window of the bytes at its N64 address, handed on to the callees through the address map. The 256-byte frame buffer of the original (the
 * strcpy / strncpy target that nothing reads again) is a local array at its frame address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"
#include "native/nat_text.h"
#include "rom_calls.h"
#include "frontend/text_native.h"
u8 *pp_strcpy(u8 *dest, const u8 *src);                  /* libc/strcpy.c */
u8 *pp_strncpy(u8 *dest, const u8 *src, u32 n);          /* libc/strncpy.c */
s32 pp_text_byte_len(const u8 *str, s16 max);
void pp_text_glyphs_emit(const u8 *str, u32 length);

#undef text_draw_string /* rom_calls.h: the registry call macro of this function */

void pp_text_draw_string(const u8 *str, s16 len);

#define QUEUE_END 800

/* The text display lock: the queue of one message at arr_801461C0[4] that serialises the text command queue. The queue object is the kernel's
 * (osCreateMesgQueue in the boot code), so it is taken and given through the kernel calls. */
void pp_text_lock_acquire(void)
{
    rom_osRecvMesg(nat_map_n64(&arr_801461C0[4]), 0, 1);
}

void pp_text_lock_release(void)
{
    rom_osSendMesg(nat_map_n64(&arr_801461C0[4]), 0, 0);
}

/* appends one byte to the command queue */
static void q_put(s32 at, u32 v)
{
    NAT_AT(text_cmd_buf, at).byte = (u8)v;
}

static u32 f32_bits(f32 f)
{
    u32 bits;

    memcpy(&bits, &f, sizeof bits);
    return bits;
}

void pp_text_draw_string(const u8 *str, s16 len)
{
    u8 frame_buf[256];
    s32 needed, n, at, k;
    f32 fade;

    if (unk_80114744.unk_0 >= 0.0f) {
        n = pp_text_byte_len(str, len);
        pp_text_glyphs_emit(str, (u16)n);
        return;
    }
    if (unk_8011473C != 0) {
        if (len < 0) {
            pp_strcpy(frame_buf, str);
        } else {
            pp_strncpy(frame_buf, str, (u32)len);
        }
    }
    pp_text_lock_acquire();
    if (nat_text_q_on_get() == 0) {
        nat_text_q_on_set(1);
        text_cmd_count = 0;
        track_801527A4.shadow_color = 0xE6E6E6FFu;
        track_801527A4.amount = -1.0f;
        track_801527A4.x = 0;
        track_801527A4.y = 0;
        track_801527A4.bank = -1;
        track_801527A4.mode = -1;
        track_801527A4.variant = -1;
    }
    needed = 0;
    if (track_801527A4.bank != text.font) needed += 2;
    if (track_801527A4.mode != text.line_gap) needed += 2;
    if (track_801527A4.variant != (s8)text.char_gap) needed += 2;
    if (track_801527A4.x != text.x || track_801527A4.y != text.y) needed += 5;
    fade = text_801146BC.fade_amount;
    if (track_801527A4.amount != fade) needed += 5;
    if (track_801527A4.shadow_color != text.color) needed += 5;
    n = pp_text_byte_len(str, len);
    at = text_cmd_count;
    if (at + (needed + n + 2) >= QUEUE_END) {
        pp_text_lock_release();
        return;
    }
    if (track_801527A4.bank != text.font) {
        track_801527A4.bank = text.font;
        q_put(at, 0);
        q_put(at + 1, (u8)text.font);
        at += 2;
        text_cmd_count = at;
    }
    if (track_801527A4.mode != text.line_gap) {
        track_801527A4.mode = text.line_gap;
        q_put(at, 1);
        q_put(at + 1, (u8)text.line_gap);
        at += 2;
        text_cmd_count = at;
    }
    if (track_801527A4.variant != (s8)text.char_gap) {
        track_801527A4.variant = (s8)text.char_gap;
        q_put(at, 2);
        q_put(at + 1, text.char_gap);
        at += 2;
        text_cmd_count = at;
    }
    if (track_801527A4.x != text.x || track_801527A4.y != text.y) {
        q_put(at, 3);
        q_put(at + 1, (u16)text.x >> 8);
        q_put(at + 2, (u8)text.x);
        q_put(at + 3, (u16)text.y >> 8);
        q_put(at + 4, (u8)text.y);
        at += 5;
        text_cmd_count = at;
        track_801527A4.x = text.x;
        track_801527A4.y = text.y;
    }
    if (track_801527A4.amount != fade) {
        u32 bits = f32_bits(fade);

        track_801527A4.amount = fade;
        q_put(at, 4);
        q_put(at + 1, bits >> 24);
        q_put(at + 2, bits >> 16);
        q_put(at + 3, bits >> 8);
        q_put(at + 4, bits);
        at += 5;
        text_cmd_count = at;
    }
    if (track_801527A4.shadow_color != text.color) {
        track_801527A4.shadow_color = text.color;
        q_put(at, 5);
        text_cmd_count = at + 1;
        for (k = 0; k < 4; k++)
            q_put(at + 1 + k, text.color >> (24 - 8 * k));      /* the colour word, big-endian */
        at = text_cmd_count + 4;
        text_cmd_count = at;
    }
    q_put(at, 6);
    q_put(at + 1, (u8)n);
    text_cmd_count = at + 2;
    for (k = 0; k < n; k++)
        q_put(at + 2 + k, str[k]);
    text_cmd_count = text_cmd_count + n;
    pp_text_lock_release();
}

PPRet pp_thunk_text_draw_string(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin w;
    const u8 *str;

    str = nat_win_open(&w, a[0].v.i, NAT_WIN);
    nat_win_map(&w);
    pp_text_draw_string(str, (s16)a[1].v.i);
    nat_win_unmap(&w);
    nat_win_close(&w);
    return r;
}
const PPPortInfo pp_info_text_draw_string = { "text_draw_string", 0x800B6BECu, "ii", 'v', 32, pp_thunk_text_draw_string, 'g' };
