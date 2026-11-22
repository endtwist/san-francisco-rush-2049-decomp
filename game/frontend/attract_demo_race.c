/*
 * attract_demo_race — runs the attract-mode demo race.
 *
 * Starts the demo (attract_slots_setup), sets up the camera and the race (camera_race_setup, race_init_helper, race_go_reset) and steps the race each frame (race_frame_update, players_frame_update,
 * race_prepare_step) until it ends, then cleans up (car sounds, listeners, effect nodes, polygon pool) and returns to the records screen.
 *
 * ROM: 0x800FCDF8 (532 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef camera_race_setup
#undef race_hud_release
#undef effect_node_free
#undef car_visuals_hide
#undef track_data_release
void camera_race_setup(void);
void race_frame_players(void);
void race_go_reset(void);
void race_frame_update(void);
void race_hud_release(void);
void effect_node_free(EffectNode *node, s32 unlink);
void car_visuals_hide(s16 car);
void track_data_release(s32 arg0);
void pp_poly_pool_reset(void);
void pp_snd_listeners_free(void);
void pp_players_frame_update(void);
void pp_attract_slots_setup(s8 owner);
void pp_car_sound_reset(s16 arg0);
s32 pp_race_prepare_step(s32 arg0, s32 arg1);

void pp_attract_demo_race(s32 start);

void pp_attract_demo_race(s32 start)
{
    s16 i;

    if (start)
        {
            if (!unk_8011415C)
                {
                    unk_8011415C = 1;
                    nplayers = 1;
                    if (!(gstate & 0x2000000u))
                        {
                            game_mode = 0;
                            pp_attract_slots_setup(attract_step);
                        }
                }
            if (!unk_80114154 && pp_race_prepare_step((s32)(gstate & 8), 0))
                {
                    camera_race_setup();
                    race_frame_players();
                    race_go_reset();
                    unk_80114154 = 1;
                }
            else if (unk_80114154)
                {
                    race_frame_update();
                }
        }
    else
        {
            unk_8011415C = 0;
            unk_80114154 = 0;
            for (i = 0; i < num_cars; i++)
                pp_car_sound_reset(NAT_AT(cars, i).slot_7C6);
            pp_players_frame_update();
            pp_snd_listeners_free();
            race_hud_release();
            while (freelist)
                effect_node_free(freelist, 1);
            pp_poly_pool_reset();
            for (i = 0; i < num_cars; i++)
                car_visuals_hide(i);
            /* the index byte of the four input slots: the byte of slots 0 to 3 is the first byte of players[0..3] */
            players[0].raw_0 = 0;
            players[1].raw_0 = 1;
            players[2].raw_0 = 2;
            players[3].raw_0 = 3;
            if (!(gstate & 0x2000000u))
                track_data_release(track_index);
        }
}

PPRet pp_thunk_attract_demo_race(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_attract_demo_race((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_attract_demo_race = { "attract_demo_race", 0x800FCDF8u, "i", 'v', 32, pp_thunk_attract_demo_race, 'g' };
