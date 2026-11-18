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
#include "state.h"
#include "rom_calls.h"

s32 pp_hud_lap_counter_anim(s32 arg0);

s32 pp_hud_lap_counter_anim(s32 arg0)
{
    {
        s32 i;
        s32 x;
        s32 y;
        s32 slot;
        if ((LD(g_gstate) & 8) || !(LD(g_gstate) & 4194304) || LD(g_game_mode) == 1 || LD(g_game_mode) == 5 || LD(hud_options.show_lap_place_counters) == 0)
            {
                return 1;
            }
        text_depth_set(0.0f);
        pp_st_s32(0x80118E20u + 1 * 4u, 3);
        pp_st_s32(0x80118E20u + 0 * 4u, 1);
        if (LD(g_nplayers) == 1)
            {
                rom_osRecvMesg(0x801461D0u, 0, 1);
                slot = (s8)text_font_set(11);
                rom_osSendMesg(0x801461D0u, 0, 0);
            }
        else
            {
                rom_osRecvMesg(0x801461D0u, 0, 1);
                slot = (s8)text_font_set(12);
                rom_osSendMesg(0x801461D0u, 0, 0);
            }
        for (i = 0; i < LD(g_nplayers); i++)
            {
                if (LD(total_laps) == LD(cars, i, laps))
                    {
                        continue;
                    }
                if (LD(game_car, i, place_locked) == 1)
                    {
                        continue;
                    }
                x = pp_ld_s32(0x80115DA8u + (u32)(LD(g_nplayers) - 1) * 32u + (u32)i * 8u + 0 /*.x*/);
                y = pp_ld_s32(0x80115DA8u + (u32)(LD(g_nplayers) - 1) * 32u + (u32)i * 8u + 4 /*.y*/);
                text_color_set(0);
                pp_call_v(0x800BE9E8u, "iiiii", "music_tempo_adjust", 5, pp_ai((u32)(s16)(x + 1)), pp_ai((u32)(s16)(y + 1)), pp_ai((u32)pp_ld_s32(LD(g_lang_strs) + 824 /*.tempo*/)), pp_ai((u32)(LD(cars, i, laps) + 1)), pp_ai((u32)(s32)LD(total_laps)));
                text_color_set(1);
                pp_call_v(0x800BE9E8u, "iiiii", "music_tempo_adjust", 5, pp_ai((u32)(s16)x), pp_ai((u32)(s16)y), pp_ai((u32)pp_ld_s32(LD(g_lang_strs) + 824 /*.tempo*/)), pp_ai((u32)(LD(cars, i, laps) + 1)), pp_ai((u32)(s32)LD(total_laps)));
            }
        pp_st_s32(0x80118E20u + 1 * 4u, 3);
        pp_st_s32(0x80118E20u + 0 * 4u, 0);
        text_depth_set(-1.0f);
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
