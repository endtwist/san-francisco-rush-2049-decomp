/*
 * attract_demo_race — runs the attract-mode demo race.
 *
 * Starts the demo (attract_slots_setup), sets up the camera and the race (camera_race_setup, race_init_helper, race_go_reset) and steps the race each frame (race_frame_update, players_frame_update,
 * race_prepare_step) until it ends, then cleans up (car sounds, listeners, effect nodes, polygon pool) and returns to the records screen.
 *
 * ROM: 0x800FCDF8 (532 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_attract_demo_race(s32 start);

void pp_attract_demo_race(s32 start)
{
    {
        s16 i;
        if (start)
            {
                if (!pp_ld_s8(0x8011415Cu))
                    {
                        pp_st_s8(0x8011415Cu, 1);
                        pp_st_s16(0x80151AD0u, 1);
                        if (!(pp_ld_u32(0x801174B4u) & 33554432))
                            {
                                pp_st_s32(0x8014A110u, 0);
                                attract_slots_setup(pp_ld_s16(0x80114158u));
                            }
                    }
                if (!pp_ld_s8(0x80114154u) && race_prepare_step((s32)(pp_ld_u32(0x801174B4u) & 8), 0))
                    {
                        camera_race_setup();
                        rom_race_frame_players();
                        rom_race_go_reset();
                        pp_st_s8(0x80114154u, 1);
                    }
                else
                    if (pp_ld_s8(0x80114154u))
                        {
                            rom_race_frame_update();
                        }
            }
        else
            {
                pp_st_s8(0x8011415Cu, 0);
                pp_st_s8(0x80114154u, 0);
                for (i = 0; i < pp_ld_s8(0x80152744u); i++)
                    car_sound_reset(pp_ld_s16(0x8014A250u + (u32)i * 2056u + 1990 /*ModelSlot.handle*/));
                players_frame_update();
                snd_listeners_free();
                race_hud_release();
                while (pp_ld_u32(0x801391F0u))
                    effect_node_free(pp_ld_u32(0x801391F0u), 1);
                poly_pool_reset();
                for (i = 0; i < pp_ld_s8(0x80152744u); i++)
                    car_visuals_hide(i);
                for (i = 0; i < 4; i++)
                    pp_st_s8(0x8014A118u + (u32)i * 76u + 0 /*InputSlot.index*/, (s8)i);
                if (!(pp_ld_u32(0x801174B4u) & 33554432))
                    track_data_release(pp_ld_s8(0x8014978Cu));
            }
    }
}

PPRet pp_thunk_attract_demo_race(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_attract_demo_race((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_attract_demo_race = { "attract_demo_race", 0x800FCDF8u, "i", 'v', 32, pp_thunk_attract_demo_race, 'g' };
