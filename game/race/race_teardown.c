/*
 * race_teardown — end-of-race teardown.
 *
 * Stops the sounds, runs the records screen, resets the car sounds, frees the
 * sound listeners and entities, and requests the next game state.
 *
 * ROM: 0x800D5A04 (428 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_race_teardown(void);

void pp_race_teardown(void)
{
    {
        s16 i;
        u32 node;
        u32 message;
        race_countdown_numbers_draw(0);
        race_hud_release();
        if (pp_ld_u32(0x801541A4u))
            {
                RemoveBlit(pp_ld_u32(0x801541A4u));
                pp_st_u32(0x801541A4u, 0);
            }
        for (i = 0; i < pp_ld_s8(0x80152744u); i++)
            car_sound_reset(pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1990 /*Vehicle2056.resource*/));
        players_frame_update();
        snd_listeners_free();
        while ((node = pp_ld_u32(0x801391F0u)) != 0)
            effect_node_free(node, 1);
        poly_pool_reset();
        rom_osRecvMesg(0x80142728u, 0, 1);
        message = snd_cmd_alloc();
        pp_st_u8(message + 2 /*MessageNode.operation*/, 7);
        rom_osSendMesg(0x80142728u, 0, 0);
        rom_osSendMesg(0x801427A8u, message, 0);
        if (pp_ld_s8(0x80114650u))
            pp_st_s32(0x801174B8u, 262144);
        else
            {
                pp_call_v(0x800D510Cu, "", "ghost_race_setup", 0);
                track_data_release((s32)pp_ld_s8(0x8014978Cu));
                pp_st_s16(0x80151AD0u, 1);
                pp_call_v(0x800A6BE4u, "i", "split_views_setup_2p_narrow", 1, pp_ai(1));
                pp_st_s32(0x801174B8u, 4);
                playgame_state_change();
                pp_call_v(0x8038F454u, "", "fe_after_title_screen", 0);
            }
        controller_and_player_input_clear();
    }
}

PPRet pp_thunk_race_teardown(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_teardown();
    return r;
}
const PPPortInfo pp_info_race_teardown = { "race_teardown", 0x800D5A04u, "", 'v', 32, pp_thunk_race_teardown, 'g' };
