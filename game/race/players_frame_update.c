/*
 * players_frame_update — per-frame player clean-up.
 *
 * Clears the sim run flag (running, 0x801525F0), stops the car sounds of every car
 * (num_cars) and, unless attract mode is on (state bit 8), re-initialises the
 * rumble motors (rumble_init_all).
 *
 * ROM: 0x800D5798 (144 bytes)
 *
 * dc-direct: 0x800A13E8=game/input/rumble_init_all.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "race/native_bound.h"
#include "input/input.h"
void pp_car_sounds_stop(Car *car);

void pp_players_frame_update(void);
void pp_rumble_init_all(void);   /* input/rumble_init_all.c */

void pp_players_frame_update(void)
{
    s32 i;
    running = 0;
    for (i = 0; i < num_cars; i++)
        pp_car_sounds_stop(&cars[nb_idx(i, 6)]);
    if (!(gstate & 8))
        pp_rumble_init_all();
}

PPRet pp_thunk_players_frame_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_players_frame_update();
    return r;
}
const PPPortInfo pp_info_players_frame_update = { "players_frame_update", 0x800D5798u, "", 'v', 32, pp_thunk_players_frame_update, 'g' };
