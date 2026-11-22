/*
 * race_go_start — the start of play.
 *
 * Starts every car's sounds (0x800D5E64), sets 0x8011EAE4, and sets the sim run
 * flag (running, 0x801525F0).
 *
 * ROM: 0x800D60AC (180 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "race/native_bound.h"
void pp_car_sounds_start(Car *vehicle);

void pp_race_go_start(void);

void pp_race_go_start(void)
{
    s32 i;
    if ((gstate & 8) || (gstate & 8126464)) {
        for (i = 0; i < num_cars; i++)
            pp_car_sounds_start(&cars[nb_idx(i, 6)]);
    }
    if (!(gstate & 8))
        rumble.enabled = 1;
    running = 1;
}

PPRet pp_thunk_race_go_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_go_start();
    return r;
}
const PPPortInfo pp_info_race_go_start = { "race_go_start", 0x800D60ACu, "", 'v', 32, pp_thunk_race_go_start, 'g' };
