/*
 * car_route_marker_init — resets a car's route marker to a path point.
 *
 * In the car record of the player in the state (0x80152818 + 952 * the s16 at
 * +1990, then the block at +788) it stores the point index (s16 at +36 of the
 * block), the float at 0x801543CC (+32), -1 (s16 +38), 20.0 (+0) and 0.0 (+4).
 *
 * Native: the player's state record is a Car, its car record game_car[slot_7C6] (CarData); the block at +788 is nav_along,
 * nav_across, ..., nav_switch_time (+820) and the word nav_point (+824), whose two halves (+824, +826) get the point index and
 * -1 (the model holds the halves as one s32: PUNNING, explicit shift). The float is race_clock.
 *
 * ROM: 0x800C4C9C (92 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void car_route_marker_init(const Car *car, s16 point);

/* car_route_marker_init @ 0x800C4C9C */
void car_route_marker_init(const Car *car, s16 point)
{
    CarData *gc = &game_car[NAT_IDX(car->slot_7C6, 6)];

    gc->nav_point = (s32)(((u32)(u16)point << 16) | 0xFFFFu);   /* s16 +824 = point, s16 +826 = -1 */
    gc->nav_switch_time = race_clock;
    gc->nav_along = 2.0e1f;
    gc->nav_across = 0.0f;
}

PPRet pp_thunk_car_route_marker_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_route_marker_init((const Car *)nat_map_host(a[0].v.i), (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_route_marker_init = { "car_route_marker_init", 0x800C4C9Cu, "ii", 'v', 32, pp_thunk_car_route_marker_init, 'g' };
