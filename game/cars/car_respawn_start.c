/*
 * car_respawn_start — starts the respawn of a car.
 *
 * Does nothing when the float at 0x801543CC is below 5.0. Otherwise: in
 * game_mode 4 aborts the stunt (ROM 0x800C3578), in game_mode 6 calls an
 * overlay routine (ROM 0x8038CA24), re-places the car with
 * car_place_on_path mode 2, sets the player record's byte +856 to 2 and
 * its byte +857 to 0 (if reset_speed is set and the second argument is
 * non-zero) or -1.
 *
 * ROM: 0x800C54F0 (244 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
#undef car_place_on_path

extern void battle_player_reset(s32 player);   /* battle/battle_player_reset.c */
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"
void car_place_on_path(s16 mode, Car *state, s32 callbackFlag, const RoadPointV *route_pts, const RoadPointV *route_set);
void pp_stunt_abort(s32 idx);


void car_respawn_start(s16 slot, s32 arg1);

void car_respawn_start(s16 slot, s32 arg1)
{
    if (race_clock < 5.0f)
        return;
    NAT_IDX(slot, 6);
    if (game_mode == 4)
        pp_stunt_abort((s32)slot);
    if (game_mode == 6)
        battle_player_reset((s32)slot);
    car_place_on_path(2, &cars[slot], 1, NULL, NULL);   /* mode 2 reads only the car record: no route tables */
    game_car[slot].clear = 2;
    if (elimination_rule != 0 && arg1 != 0)
        game_car[slot].pl_excluded = 0;
    else
        game_car[slot].pl_excluded = -1;
}

PPRet pp_thunk_car_respawn_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_respawn_start((s16)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_respawn_start = { "car_respawn_start", 0x800C54F0u, "ii", 'v', 32, pp_thunk_car_respawn_start, 'g' };
