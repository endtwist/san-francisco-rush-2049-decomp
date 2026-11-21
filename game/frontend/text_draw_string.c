/*
 * text_draw_string — lays out and draws one string.
 *
 * Called by text_draw. Measures the string (text_byte_len), copies it into the working buffer (memcpy, strcpy, strncpy) and passes each line to text_glyphs_emit, using the text state words around 0x80149D92 and 0x80149DD0.
 *
 * ROM: 0x800B6BEC (1280 bytes)
 * Native: the command queue is text_cmd_buf[] (800 bytes) with its length word unk_80149D90.unk_40, the style the queue last recorded is the shadow_color / amount / x / y /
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

#undef text_draw_string /* rom_calls.h: the registry call macro of this function */

void pp_text_draw_string(const u8 *str, s16 len);

#define QLOCK 0x801461D0u
#define QUEUE_END 800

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
    s32 needed, n, at;
    f32 fade;

    if (unk_80114744.unk_0 >= 0.0f) {
        n = text_byte_len(nat_map_n64(str), len);
        text_glyphs_emit(nat_map_n64(str), (u16)n);
        return;
    }
    if (unk_8011473C != 0) {
        u32 buf = nat_frame_local(frame_buf, sizeof frame_buf, 256, 0);

        if (len < 0) {
            rom_strcpy(buf, nat_map_n64(str));
        } else {
            rom_strncpy(buf, nat_map_n64(str), (s32)len);
        }
        nat_local_release(frame_buf);
    }
    rom_osRecvMesg(QLOCK, 0, 1);
    if (nat_text_q_on_get() == 0) {
        nat_text_q_on_set(1);
        unk_80149D90.unk_40 = 0;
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
    n = text_byte_len(nat_map_n64(str), len);
    at = unk_80149D90.unk_40;
    if (at + (needed + n + 2) >= QUEUE_END) {
        rom_osSendMesg(QLOCK, 0, 0);
        return;
    }
    if (track_801527A4.bank != text.font) {
        track_801527A4.bank = text.font;
        q_put(at, 0);
        q_put(at + 1, (u8)text.font);
        at += 2;
        unk_80149D90.unk_40 = at;
    }
    if (track_801527A4.mode != text.line_gap) {
        track_801527A4.mode = text.line_gap;
        q_put(at, 1);
        q_put(at + 1, (u8)text.line_gap);
        at += 2;
        unk_80149D90.unk_40 = at;
    }
    if (track_801527A4.variant != (s8)text.char_gap) {
        track_801527A4.variant = (s8)text.char_gap;
        q_put(at, 2);
        q_put(at + 1, text.char_gap);
        at += 2;
        unk_80149D90.unk_40 = at;
    }
    if (track_801527A4.x != text.x || track_801527A4.y != text.y) {
        q_put(at, 3);
        q_put(at + 1, (u16)text.x >> 8);
        q_put(at + 2, (u8)text.x);
        q_put(at + 3, (u16)text.y >> 8);
        q_put(at + 4, (u8)text.y);
        at += 5;
        unk_80149D90.unk_40 = at;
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
        unk_80149D90.unk_40 = at;
    }
    if (track_801527A4.shadow_color != text.color) {
        track_801527A4.shadow_color = text.color;
        q_put(at, 5);
        unk_80149D90.unk_40 = at + 1;
        rom_memcpy(nat_map_n64(&NAT_AT(text_cmd_buf, at + 1)), nat_map_n64(&text.color), 4);
        at = unk_80149D90.unk_40 + 4;
        unk_80149D90.unk_40 = at;
    }
    q_put(at, 6);
    q_put(at + 1, (u8)n);
    unk_80149D90.unk_40 = at + 2;
    rom_memcpy(nat_map_n64(&NAT_AT(text_cmd_buf, at + 2)), nat_map_n64(str), n);
    unk_80149D90.unk_40 = unk_80149D90.unk_40 + n;
    rom_osSendMesg(QLOCK, 0, 0);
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
