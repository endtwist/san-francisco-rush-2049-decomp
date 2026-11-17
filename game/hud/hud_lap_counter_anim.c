/*
 * hud_lap_counter_anim — draws each player's lap counter.
 *
 * Skipped in the debug state, outside a running race (0x400000), in race kinds 1 and 5 and when 0x8016137C is zero. Otherwise it draws, for every
 * player other than the team player (0x80152734) and those finished, a text string (string block at 0x8017A4E0, +0x338, via the text print call)
 * twice, shadow in colour 0 then colour 1, at the anchor from 0x80115DA8, with font 11 (one player) or 12.
 *
 * ROM: 0x80107EDC (632 bytes)
 */
#include "pp_rt.h"

s32 pp_hud_lap_counter_anim(s32 arg0);

s32 pp_hud_lap_counter_anim(s32 arg0)
{
    {
        s32 i;
        s32 x;
        s32 y;
        s32 slot;
        if ((pp_ld_u32(0x801174B4u) & 8) || !(pp_ld_u32(0x801174B4u) & 4194304) || pp_ld_s32(0x8014A110u) == 1 || pp_ld_s32(0x8014A110u) == 5 || pp_ld_s8(0x8016137Cu) == 0)
            {
                return 1;
            }
        pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(0.0f));
        pp_st_s32(0x80118E20u + 1 * 4u, 3);
        pp_st_s32(0x80118E20u + 0 * 4u, 1);
        if (pp_ld_s16(0x80151AD0u) == 1)
            {
                pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                slot = (s8)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(11));
                pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
            }
        else
            {
                pp_call_v(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                slot = (s8)pp_call_i(0x800B4200u, "i", "text_font_set", 1, pp_ai(12));
                pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
            }
        for (i = 0; i < pp_ld_s16(0x80151AD0u); i++)
            {
                if (pp_ld_s16(0x80152734u) == pp_ld_s8(0x8014A250u + (u32)i * 2056u + 2024 /*.side*/))
                    {
                        continue;
                    }
                if (pp_ld_s8(0x80152818u + (u32)i * 952u + 239 /*.state*/) == 1)
                    {
                        continue;
                    }
                x = pp_ld_s32(0x80115DA8u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 32u + (u32)i * 8u + 0 /*.x*/);
                y = pp_ld_s32(0x80115DA8u + (u32)(pp_ld_s16(0x80151AD0u) - 1) * 32u + (u32)i * 8u + 4 /*.y*/);
                pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(0));
                pp_call_v(0x800BE9E8u, "iiiii", "music_tempo_adjust", 5, pp_ai((u32)(s16)(x + 1)), pp_ai((u32)(s16)(y + 1)), pp_ai((u32)pp_ld_s32(pp_ld_u32(0x8017A4E0u + 4 /*.song*/) + 824 /*.tempo*/)), pp_ai((u32)(pp_ld_s8(0x8014A250u + (u32)i * 2056u + 2024 /*.side*/) + 1)), pp_ai((u32)(s32)pp_ld_s16(0x80152734u)));
                pp_call_v(0x800B74A0u, "i", "text_color_set", 1, pp_ai(1));
                pp_call_v(0x800BE9E8u, "iiiii", "music_tempo_adjust", 5, pp_ai((u32)(s16)x), pp_ai((u32)(s16)y), pp_ai((u32)pp_ld_s32(pp_ld_u32(0x8017A4E0u + 4 /*.song*/) + 824 /*.tempo*/)), pp_ai((u32)(pp_ld_s8(0x8014A250u + (u32)i * 2056u + 2024 /*.side*/) + 1)), pp_ai((u32)(s32)pp_ld_s16(0x80152734u)));
            }
        pp_st_s32(0x80118E20u + 1 * 4u, 3);
        pp_st_s32(0x80118E20u + 0 * 4u, 0);
        pp_call_v(0x800B65B4u, "f", "text_depth_set", 1, pp_af(-1.0f));
        return 1;
    }
}

PPRet pp_thunk_hud_lap_counter_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hud_lap_counter_anim((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hud_lap_counter_anim = { "hud_lap_counter_anim", 0x80107EDCu, "i", 'i', 32, pp_thunk_hud_lap_counter_anim, 'g' };
