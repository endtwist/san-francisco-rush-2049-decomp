/*
 * race_car_tracked — is the distance of this slot's car tracked this tick.
 *
 * Zero when the slot's record has its clear byte set, or the car's crash byte (enabled) is set, or the car is respawning
 * (respawn is not -1), or the finish byte done_b is clear, or the car is hidden (hide_car_7DF_); otherwise 1. The slot is an
 * s16. The sessions call it with slot 6 (three recorded calls: pak_rumble, pt_circuit, race), one past the last of the six game
 * records; the original reads the words beyond the table and returns 0 each time. A slot outside the table is not tracked (0):
 * native code has no record there to read.
 *
 * ROM: 0x800CF604 (152 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#undef race_car_tracked   /* rom_calls.h: the registry call macro of this function */

s32 race_car_tracked(s32 slot);

s32 race_car_tracked(s32 slot)
{
    s32 s = (s16)slot;
    CarData *rec;
    Car *car;

    if ((u32)s >= 6)
        return 0;
    rec = &game_car[s];
    car = &cars[s];
    if (rec->clear != 0)
        return 0;
    if (car->enabled != 0)
        return 0;
    if (car->respawn != -1)
        return 0;
    if (car->done_b == 0)
        return 0;
    return car->hide_car_7DF_ == 0;
}

PPRet pp_thunk_race_car_tracked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)race_car_tracked((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_car_tracked = { "race_car_tracked", 0x800CF604u, "i", 'i', 32, pp_thunk_race_car_tracked, 'h' };
