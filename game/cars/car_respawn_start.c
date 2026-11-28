/*
 * car_respawn_start -- starts the respawn of a car.
 *
 * Does nothing while race_clock is below 5.0. Otherwise: in game_mode 4 aborts the stunt, in game_mode 6 resets the battle player, re-places the car
 * with car_place_on_path mode 2, sets the player record's clear to 2 and its pl_excluded to 0 (if elimination_rule is set and the second argument
 * is non-zero) or -1.
 *
 * ROM: 0x800C54F0
 */
#include "native/n64_stage.h"

extern void battle_player_reset(s32 player);   /* battle/battle_player_reset.c */
#include "native/track_b6.h"
#include "native/array_bounds.h"
void car_place_on_path(s16 mode, Car *state, s32 callbackFlag);
void pp_stunt_abort(s32 idx);

void car_respawn_start(s16 slot, s32 arg1);

void car_respawn_start(s16 slot, s32 arg1)
{
    if (race_clock < 5.0f)
        return;
    if (game_mode == 4)
        pp_stunt_abort((s32)slot);
    if (game_mode == 6)
        battle_player_reset((s32)slot);
    car_place_on_path(2, &ARRAY_AT(cars, slot), 1);
    ARRAY_AT(game_car, slot).clear = 2;
    if (elimination_rule != 0 && arg1 != 0)
        ARRAY_AT(game_car, slot).pl_excluded = 0;
    else
        ARRAY_AT(game_car, slot).pl_excluded = -1;
}
