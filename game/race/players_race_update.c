/*
 * players_race_update — car reckon snapshot for each racing car.
 *
 * For each of the six car slots that is active (car+0x7C8) and whose record byte
 * at +0x359 is below 2, takes a car reckon snapshot (car_reckon_snapshot).
 *
 * ROM: 0x800D5050 (148 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef car_reckon_snapshot   /* the converted function, called directly */
void car_reckon_snapshot(Car *object);
#include "race/native_bound.h"
void car_reckon_snapshot(Car *object);

void pp_players_race_update(void);

void pp_players_race_update(void)
{
    s32 i;
    for (i = 0; i != 6; i++) {
        if (cars[nb_idx(i, 6)].in_game_7C8 != 0 && game_car[i].pl_excluded < 2)
            car_reckon_snapshot(&cars[i]);
    }
}

PPRet pp_thunk_players_race_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_players_race_update();
    return r;
}
const PPPortInfo pp_info_players_race_update = { "players_race_update", 0x800D5050u, "", 'v', 32, pp_thunk_players_race_update, 'g' };
