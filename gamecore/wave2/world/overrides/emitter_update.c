/* wave-2 hand port (gamecore/wave2/world/overrides).
 *   function : emitter_update   ROM addr : 0x800EEDB0   size: 1240 bytes
 *   source   : hand-decompiled from the ROM disassembly. The inventory name is a guess;
 *              the src/game/game.c particle_update draft and the work/ attempts describe
 *              a particle emitter and differ on every real state (~193 bytes).
 * Countdown-clock HUD task handler (descriptor 0x801150D0, "ELAPSEBG"; arg = task
 * record, unused; returns 1). Only with HUD flag 0x400000 (0x801174B4) and the clock
 * enabled (0x8015B24C), not in modes 0/1/3 (nor 6 without 0x80140B08, nor 4 with
 * 0x801407BC == 1). Seconds left = trunc(func_80001578()) (>= 0) -> 0x80124F74; under 31 s
 * a beep counter (0x801161B8) ticks down and plays entity_flags_apply(2,0,2,0); under
 * 6 s the clock blinks (frame flag 8 of 0x8002EB64). Draws "m:ss" (leading minute
 * zero suppressed) at the per-player-count anchor, digit by digit, shadow + text. */
#include "pp_rt.h"

#define NPLAYERS 0x80151AD0u

s32 pp_emitter_update(s32 arg0)
{
    PP_FRAME(fp, 0xD8);
    (void)arg0;
    if ((s32)(pp_ld_u32(0x801174B4u) << 9) >= 0)
        return 1;
    if (pp_ld_s8(0x8015B24Cu) == 0)
        return 1;
    s32 mode = pp_ld_s32(0x8014A110u);
    if (mode == 6 && pp_ld_u32(0x80140B08u) == 0)
        return 1;
    if (mode == 4 && pp_ld_s32(0x801407BCu) == 1)
        return 1;
    if (mode == 0 || mode == 1 || mode == 3)
        return 1;
    f32 left = pp_call_f(0x80001578u, "", "func_80001578", 0);
    s32 s0 = pp_f2i_s32(left);
    if (s0 < 0)
        s0 = 0;
    pp_st_s32(0x80124F74u, s0);
    if (s0 < 31) {
        s32 v0 = pp_ld_s32(0x801161B8u);
        if (!(v0 < s0)) {
            pp_st_s32(0x801161B8u, v0 < 6 ? v0 - 1 : 5);
            if (pp_ld_s8(0x8011FFC0u) != 0)
                pp_call_i(0x80092360u, "iiii", "entity_flags_apply", 4, pp_ai(2), pp_ai(0), pp_ai(2), pp_ai(0));
        }
        if (pp_ld_s32(0x80124F74u) < 6 && (pp_ld_u32(0x8002EB64u) & 8))
            return 1;
    } else {
        pp_st_s32(0x801161B8u, 30);
    }
    u32 v = (u32)(pp_ld_s16(NPLAYERS) << 3) + 0x80115C68u;
    s32 x = pp_ld_s32(v - 8), y = pp_ld_s32(v - 4);
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 1);
    if (pp_ld_s32(0x8014A110u) == 4) {
        s32 n = pp_ld_s16(NPLAYERS);
        if (n >= 2) {
            u32 a = (u32)(n << 3) + 0x801160A8u;
            x = pp_ld_s32(a - 8);
            y = pp_ld_s32(a - 4);
            pp_st_u32(0x80118E24u, 1);
        }
    }
    u32 buf = fp + 0xCC;
    pp_st_u8(buf + 0, (u8)(s0 / 600 + '0'));
    pp_st_u8(buf + 1, (u8)((s0 / 60) % 10 + '0'));
    pp_st_u8(buf + 2, ':');
    pp_st_u8(buf + 3, (u8)((s0 / 10) % 6 + '0'));
    pp_st_u8(buf + 4, (u8)(s0 % 10 + '0'));
    s32 n = pp_ld_s16(NPLAYERS);
    s32 slot = n == 1 ? 9 : n < 4 ? 8 : 5;
    pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai((u32)slot));
    pp_call_i(0x800075E0u, "iii", "func_800075E0", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
    s32 wd = (s32)pp_call_i(0x800BDDFCu, "i", "camera_shake_update", 1, pp_ai(0x38)) + 1;
    s32 wc = (s32)pp_call_i(0x800BDDFCu, "i", "camera_shake_update", 1, pp_ai(0x3A));
    s32 wcol = wc + 1;
    pp_st_s32(fp + 0xC0, wcol);
    x -= (wd * 3 + wc + 1) / 2;
    u32 str = fp + 0xC8;
    for (u32 p = buf; p != buf + 5; p++) {
        u8 ch = pp_ld_u8(p);
        pp_st_u8(str + 1, 0);
        pp_st_u8(str, ch);
        if (!(p < buf + 1) || ch != '0') {
            s32 ys = (s16)y, y1 = (s16)(y + 1);
            pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(0));
            pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)(x + 1)), pp_ai((u32)y1), pp_ai(str));
            pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(14));
            pp_call_v(0x800B71D4u, "iii", "state_utility", 3, pp_ai((u32)(s32)(s16)x), pp_ai((u32)ys), pp_ai(str));
        }
        if (p == buf + 1 || p == buf + 2)
            x += (wd + pp_ld_s32(fp + 0xC0)) / 2;
        else
            x += wd;
    }
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    return 1;
}

PPRet pp_thunk_emitter_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_emitter_update((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_emitter_update = { "emitter_update", 0x800EEDB0u, "i", 'i', 32, pp_thunk_emitter_update, 'o' };
