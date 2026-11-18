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
#include "state.h"
#include "rom_calls.h"
#include "records.h"

s32 pp_AnimateWrongWay(s32 arg0)
{
    PP_FRAME(fp, 0xC8);
    (void)fp;
    (void)arg0;
    if (LD(g_game_mode) == 5)
        return 1;
    text_depth_set(0.0f);
    s32 n = LD(g_nplayers);
    pp_st_s32(0x80118E20u, 1);
    pp_st_s32(0x80118E24u, 1);
    u32 rec = 0x80152818u, tim = 0x801543B8u, flg = 0x8013F2F8u;
    for (s32 i = 0; i < n; i++, rec += 0x3B8u, tim += 4u, flg += 1u) {
        f32 f0 = pp_ld_f32(rec + 0x364);
        int quiet;
        if (LD(wrong_way.range_min) <= f0 && f0 <= LD(wrong_way.range_max))
            quiet = 1;
        else if ((s32)(LD(g_gstate) << 9) >= 0)
            quiet = 1;
        else if (pp_ld_s8(rec + 0xEF) == 1)
            quiet = 1;
        else if (LD(g_hud.wrong_way_on) == 0)
            quiet = 1;
        else
            quiet = LD(g_game_mode) == 1;
        if (quiet) {
            pp_st_s8(flg, 0);
            STR(track_7188, tim, wrong_way_time, LD(g_timer_sec));
            continue;
        }
        f32 d = LD(g_timer_sec) - LDR(track_7188, tim, wrong_way_time);
        pp_st_s8(flg, 1);
        if (d < 2.0f)
            continue;
        rom_osRecvMesg(0x801461D0u, 0, 1);
        text_font_set(n == 1 ? 10 : 11);
        rom_osSendMesg(0x801461D0u, 0, 0);
        screen_fade_set(pp_ld_f32(0x8017A630u) * 255.0f);
        u32 v0 = (u32)(LD(g_nplayers) << 5) + (u32)(i * 8) + 0x80115F28u;
        s32 s0 = pp_ld_s32(v0 - 0x20), s1 = pp_ld_s32(v0 - 0x1C);
        text_color_set(0);
        text_draw((s32)(s16)(s0 + 1), (s32)(s16)(s1 + 1), pp_ld_u32(LD(g_lang_strs) + 0x68));
        text_color_set(14);
        text_draw((s32)(s16)s0, (s32)(s16)s1, pp_ld_u32(LD(g_lang_strs) + 0x68));
        n = LD(g_nplayers);
    }
    pp_st_s32(0x80118E24u, 3);
    pp_st_s32(0x80118E20u, 0);
    screen_fade_set(-1.0f);
    text_depth_set(-1.0f);
    return 1;
}

PPRet pp_thunk_AnimateWrongWay(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_AnimateWrongWay((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_AnimateWrongWay = { "AnimateWrongWay", 0x80108AB0u, "i", 'i', 32, pp_thunk_AnimateWrongWay, 'o' };
