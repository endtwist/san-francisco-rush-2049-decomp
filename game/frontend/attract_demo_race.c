/*
 * attract_demo_race — runs the attract-mode demo race.
 *
 * Starts the demo (attract_slots_setup), sets up the camera and the race (camera_race_setup, race_init_helper, race_go_reset) and steps the race each frame (race_frame_update, players_frame_update,
 * race_prepare_step) until it ends, then cleans up (car sounds, listeners, effect nodes, polygon pool) and returns to the records screen.
 *
 * ROM: 0x800FCDF8 (532 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

void camera_race_setup(void);
void race_frame_players(void);
void race_go_reset(void);
void race_frame_update(void);
void race_hud_release(void);
void effect_node_free(EffectNode *node, s32 unlink);
void car_visuals_hide(s16 car);
void track_data_release(s32 arg0);
void pp_poly_pool_reset(void);
void snd_listeners_free(void);
void pp_players_frame_update(void);
void pp_attract_slots_setup(s8 owner);
void car_sound_reset(s16 arg0);
s32 pp_race_prepare_step(s32 arg0, s32 arg1);

void pp_attract_demo_race(s32 start)
{
    s16 i;

    if (start) {
        if (!attract_started) {
            attract_started = 1;
            nplayers = 1;
            if (!(gstate & 0x2000000u)) {
                game_mode = 0;
                pp_attract_slots_setup(attract_step);
            }
        }
        if (!attract_race_running && pp_race_prepare_step((s32)(gstate & 8), 0)) {
            camera_race_setup();
            race_frame_players();
            race_go_reset();
            attract_race_running = 1;
        } else if (attract_race_running) {
            race_frame_update();
        }
        return;
    }
    attract_started = 0;
    attract_race_running = 0;
    for (i = 0; i < num_cars; i++)
        car_sound_reset(ARRAY_AT(cars, i).slot);
    pp_players_frame_update();
    snd_listeners_free();
    race_hud_release();
    while (freelist)
        effect_node_free(freelist, 1);
    pp_poly_pool_reset();
    for (i = 0; i < num_cars; i++)
        car_visuals_hide(i);
    /* the first four player records name the four input slots */
    for (i = 0; i < 4; i++)
        ARRAY_AT(players, i).car_slot = (u8)i;
    if (!(gstate & 0x2000000u))
        track_data_release(track_index);
}
