/*
 * race_car_snapshot — copies a car's frame values into its snapshot fields.
 *
 * The car's angular acceleration (RWA x, y, z) goes unchanged to the snapshot words at 0x734, 0x738, 0x73C; the angular
 * velocity (RWV x, y, z) multiplied by the time fudge (time_fudge_7F4_) to 0x740, 0x744, 0x748; the three rotation words RWR
 * to 0x74C, 0x750, 0x754. The second argument is spilled by the original and never read.
 *
 * ROM: 0x800D4D84 (120 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
#undef race_car_snapshot   /* rom_calls.h: the registry call macro of this function */

void race_car_snapshot(s32 car_index, s32 unused);

void race_car_snapshot(s32 car_index, s32 unused)
{
    Car *car;
    f32 k;

    (void)unused;
    NAT_IDX(car_index, 9);
    car = &cars[car_index];
    k = car->time_fudge_7F4_;
    car->base_RWA_x = car->RWA_x;
    car->base_RWA_y = car->RWA_y;
    car->base_RWA_z = car->RWA_z;
    car->base_RWV_x = car->RWV_x * k;
    car->base_RWV_y = car->RWV_y * k;
    car->base_RWV_z = car->RWV_z * k;
    car->base_RWR_x = car->RWR[0];
    car->base_RWR_y = car->RWR[1];
    car->base_RWR_z = car->RWR[2];
}

PPRet pp_thunk_race_car_snapshot(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    race_car_snapshot((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_race_car_snapshot = { "race_car_snapshot", 0x800D4D84u, "ii", 'v', 32, pp_thunk_race_car_snapshot, 'h' };
