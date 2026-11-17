/*
 * AnimateWrongWay — per-frame task that shows the wrong-way warning.
 *
 * Unless game mode 0x8014A110 is 5, for each of the 0x80151AD0 players it decides whether the player is going the wrong way (value at +0x364 of the
 * race record outside the range 0x801248C4..0x801248C8 while state bit 0x400000 is set, car not finished, 0x801613A0 nonzero, mode not 1). It keeps a
 * flag (0x8013F2F8[i]) and start time (0x801543B8[i]) and after 2 seconds draws the warning under the 0x801461D0 lock.
 *
 * ROM: 0x80108AB0 (760 bytes)
 */
#include "pp_rt.h"

s32 pp_AnimateWrongWay(s32 arg0)
{
    PP_FRAME(fp, 0xC8);
    (void)fp;
    (void)arg0;
    if (pp_ld_s32(0x8014A110u) == 5)
        return 1;
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
    s32 n = pp_ld_s16(0x80151AD0u);
    pp_st_s32(0x80118E20u, 1);
    pp_st_s32(0x80118E24u, 1);
    u32 rec = 0x80152818u, tim = 0x801543B8u, flg = 0x8013F2F8u;
    for (s32 i = 0; i < n; i++, rec += 0x3B8u, tim += 4u, flg += 1u) {
        f32 f0 = pp_ld_f32(rec + 0x364);
        int quiet;
        if (pp_ld_f32(0x801248C4u) <= f0 && f0 <= pp_ld_f32(0x801248C8u))
            quiet = 1;
        else if ((s32)(pp_ld_u32(0x801174B4u) << 9) >= 0)
            quiet = 1;
        else if (pp_ld_s8(rec + 0xEF) == 1)
            quiet = 1;
        else if (pp_ld_s8(0x801613A0u) == 0)
            quiet = 1;
        else
            quiet = pp_ld_s32(0x8014A110u) == 1;
        if (quiet) {
            pp_st_s8(flg, 0);
            pp_st_f32(tim, pp_ld_f32(0x8002EB90u));
            continue;
        }
        f32 d = pp_ld_f32(0x8002EB90u) - pp_ld_f32(tim);
        pp_st_s8(flg, 1);
        if (d < 2.0f)
            continue;
        pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(n == 1 ? 10 : 11));
        pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
        pp_call_v(0x800ED66Cu, "f", "screen_fade_set", 1, pp_af(pp_ld_f32(0x8017A630u) * 255.0f));
        u32 v0 = (u32)(pp_ld_s16(0x80151AD0u) << 5) + (u32)(i * 8) + 0x80115F28u;
        s32 s0 = pp_ld_s32(v0 - 0x20), s1 = pp_ld_s32(v0 - 0x1C);
        pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(0));
        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)(s0 + 1)),
                  pp_ai((u32)(s32)(s16)(s1 + 1)), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x68)));
        pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(14));
        pp_call_v(0x800B71D4u, "iii", "text_draw", 3, pp_ai((u32)(s32)(s16)s0),
                  pp_ai((u32)(s32)(s16)s1), pp_ai(pp_ld_u32(pp_ld_u32(0x8017A4E4u) + 0x68)));
        n = pp_ld_s16(0x80151AD0u);
    }
    pp_st_s32(0x80118E24u, 3);
    pp_st_s32(0x80118E20u, 0);
    pp_call_v(0x800ED66Cu, "f", "screen_fade_set", 1, pp_af(-1.0f));
    pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
    return 1;
}

PPRet pp_thunk_AnimateWrongWay(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_AnimateWrongWay((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_AnimateWrongWay = { "AnimateWrongWay", 0x80108AB0u, "i", 'i', 32, pp_thunk_AnimateWrongWay, 'o' };
