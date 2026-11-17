/*
 * race_teardown — end-of-race teardown.
 *
 * Stops the sounds, runs the records screen, resets the car sounds, frees the
 * sound listeners and entities, and requests the next game state.
 *
 * ROM: 0x800D5A04 (428 bytes)
 */
#include "pp_rt.h"

void pp_race_teardown(void);

void pp_race_teardown(void)
{
    {
        s16 i;
        u32 node;
        u32 message;
        pp_call_v(0x800B61FCu, "i", "race_countdown_numbers_draw", 1, pp_ai(0));
        pp_call_v(0x800D58CCu, "", "race_hud_release", 0);
        if (pp_ld_u32(0x801541A4u))
            {
                pp_call_v(0x800B358Cu, "i", "RemoveBlit", 1, pp_ai(pp_ld_u32(0x801541A4u)));
                pp_st_u32(0x801541A4u, 0);
            }
        for (i = 0; i < pp_ld_s8(0x80152744u); i++)
            pp_call_v(0x800D5828u, "i", "car_sound_reset", 1, pp_ai((u32)pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1990 /*Vehicle2056.resource*/)));
        pp_call_v(0x800D5798u, "", "players_frame_update", 0);
        pp_call_v(0x800D5374u, "", "snd_listeners_free", 0);
        while ((node = pp_ld_u32(0x801391F0u)) != 0)
            pp_call_v(0x8009079Cu, "ii", "effect_node_free", 2, pp_ai(node), pp_ai(1));
        pp_call_v(0x800B0580u, "", "poly_pool_reset", 0);
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
        message = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
        pp_st_u8(message + 2 /*MessageNode.operation*/, 7);
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(message), pp_ai(0));
        if (pp_ld_s8(0x80114650u))
            pp_st_s32(0x801174B8u, 262144);
        else
            {
                pp_call_v(0x800D510Cu, "", "ghost_race_setup", 0);
                pp_call_v(0x800B912Cu, "i", "track_data_release", 1, pp_ai((u32)(s32)pp_ld_s8(0x8014978Cu)));
                pp_st_s16(0x80151AD0u, 1);
                pp_call_v(0x800A6BE4u, "i", "split_views_setup_2p_narrow", 1, pp_ai(1));
                pp_st_s32(0x801174B8u, 4);
                pp_call_v(0x800CA3B4u, "", "playgame_state_change", 0);
                pp_call_v(0x8038F454u, "", "fe_after_title_screen", 0);
            }
        pp_call_v(0x800B6138u, "", "controller_and_player_input_clear", 0);
    }
}

PPRet pp_thunk_race_teardown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_teardown();
    return r;
}
const PPPortInfo pp_info_race_teardown = { "race_teardown", 0x800D5A04u, "", 'v', 32, pp_thunk_race_teardown, 'g' };
