/*
 * hud_time_remaining_clock — draws the countdown clock in the HUD.
 *
 * HUD task handler (always returns 1). It draws only when HUD flag 0x400000
 * of 0x801174B4 and the clock-enabled byte 0x8015B24C are set, and not in modes
 * 0, 1 or 3 (nor mode 6 without 0x80140B08, nor mode 4 with 0x801407BC == 1).
 * Seconds left (from func_80001578) are clamped at 0 and stored at 0x80124F74.
 * Under 31 seconds a beep counter (0x801161B8) ticks down and plays sound
 * (2, 0, 2, 0); under 6 seconds the clock blinks with frame bit 8 of
 * 0x8002EB64. The time is printed as "m:ss" digit by digit at the anchor for
 * the player count, a shadow first and then the text, leaving out a leading
 * zero.
 *
 * ROM: 0x800EEDB0 (1240 bytes)
 * Native: the anchors are clock_anchor[players - 1] and, in mode 4 with two or more players, map_origin[players - 1] (spec); the beep counter is
 * arr_80116198[4].unk_0. The five digits are a local array; text_draw is still a registry call that takes the address of a string, so each character
 * goes through the string slot of the unconverted port (216-byte frame, offset 0xC8: character and terminator; audio/nat_frame.h), which disappears
 * when text_draw takes the string.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "native/nat_nb.h"
#include "audio/nat_frame.h"
#include "rom_calls.h"
#include "native/nat_lock_ids.h"
void pp_text_draw(s16 x, s16 y, const u8 *object);
#undef snd_play
#undef viGetTimeToDeadline
f32 pp_shim_viGetTimeToDeadline(void);   /* runtime/shims/shims.c: (deadline - tick) * seconds per tick */
#undef text_color_set
#undef text_depth_set
#undef text_font_set
u32 pp_snd_play(u32 index, u32 other, u32 value, u8 mode);
void pp_text_color_set(s32 mode);
void pp_text_depth_set(f32 value);
s32 pp_text_font_set(s32 selection);
s32 pp_font_char_width(u16 id);

s32 pp_hud_time_remaining_clock(s32 arg0);

s32 pp_hud_time_remaining_clock(s32 arg0)
{
    u8 digit[5];
    u8 str[2];
    u32 lock;
    s32 mode;
    f32 left;
    s32 s0;
    s32 x;
    s32 y;
    s32 n;
    s32 slot;
    s32 wd;
    s32 wc;
    s32 wcol;
    s32 k;

    (void)arg0;
    if ((s32)(gstate << 9) >= 0)
        return 1;
    if (hud_options_8015B24C.clock_enabled == 0)
        return 1;
    mode = game_mode;
    if (mode == 6 && battle_rules.win_type == 0)
        return 1;
    if (mode == 4 && stunt_rules.win_type == 1)
        return 1;
    if (mode == 0 || mode == 1 || mode == 3)
        return 1;
    left = pp_shim_viGetTimeToDeadline();
    s0 = pp_f2i_s32(left);
    if (s0 < 0)
        s0 = 0;
    unk_80124F74 = s0;
    if (s0 < 31) {
        s32 beeps = arr_80116198[4].unk_0;

        if (!(beeps < s0)) {
            arr_80116198[4].unk_0 = beeps < 6 ? beeps - 1 : 5;
            if (unk_8011FFC0 != 0)
                pp_snd_play(2, 0, 2, 0);
        }
        if (unk_80124F74 < 6 && (sched.retrace_count & 8))
            return 1;
    } else {
        arr_80116198[4].unk_0 = 30;
    }
    x = NAT_AT(clock_anchor, nplayers - 1).x;
    y = clock_anchor[nplayers - 1].y;
    pp_text_depth_set(0.0f);
    justify_v = 3;
    justify = 1;
    if (game_mode == 4) {
        n = nplayers;
        if (n >= 2) {
            x = NAT_AT(map_origin, n - 1).x;
            y = map_origin[n - 1].y;
            justify_v = 1;
        }
    }
    digit[0] = (u8)(s0 / 600 + '0');
    digit[1] = (u8)(s0 / 60 % 10 + '0');
    digit[2] = ':';
    digit[3] = (u8)(s0 / 10 % 6 + '0');
    digit[4] = (u8)(s0 % 10 + '0');
    n = nplayers;
    slot = n == 1 ? 9 : n < 4 ? 8 : 5;
    nat_lock_take(NAT_LOCK_FONT);
    pp_text_font_set(slot);
    nat_lock_give(NAT_LOCK_FONT);
    wd = pp_font_char_width(0x38) + 1;
    wc = pp_font_char_width(0x3A);
    wcol = wc + 1;
    x -= (wd * 3 + wc + 1) / 2;
    for (k = 0; k < 5; k++) {
        u8 ch = digit[k];

        str[1] = 0;
        str[0] = ch;
        if (!(k < 1) || ch != '0') {
            s32 ys = (s16)y;
            s32 y1 = (s16)(y + 1);

            pp_text_color_set(0);
            pp_text_draw((s16)(x + 1), (s16)y1, str);
            pp_text_color_set(14);
            pp_text_draw((s16)x, (s16)ys, str);
        }
        if (k == 1 || k == 2)
            x += (wd + wcol) / 2;
        else
            x += wd;
    }
    justify_v = 3;
    justify = 0;
    pp_text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_hud_time_remaining_clock(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_hud_time_remaining_clock((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hud_time_remaining_clock = { "hud_time_remaining_clock", 0x800EEDB0u, "i", 'i', 32, pp_thunk_hud_time_remaining_clock, 'o' };
