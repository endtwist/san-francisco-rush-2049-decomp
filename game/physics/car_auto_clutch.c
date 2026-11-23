/*
 * car_auto_clutch — sets the automatic clutch input (car+0x724).
 *
 * With m = |s16 at car+0x7D0|: if m < 1000 and the gas value (+0x72C) is
 * below a constant, the clutch is 1.0. Otherwise, when the brake value
 * (+0x728) is above a constant, the clutch is 1.0 below 4000, 0.0 from
 * 5000 and falls linearly in between ((5000 - m) * constant); with the
 * brake value at or below it the clutch is 0.
 *
 * ROM: 0x800E5C9C (200 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void car_auto_clutch(Car *car);

void car_auto_clutch(Car *car)
{
    s32 magnitude = car->rpm >= 0 ? car->rpm : -car->rpm;

    if (magnitude < 1000 && car->gas < k_auto_clutch.gas_limit) {
        car->mainin_clutch = 1.0f;
    } else if (car->mainin_brake > k_auto_clutch.brake_threshold) {
        if (magnitude < 4000)
            car->mainin_clutch = 1.0f;
        else if (magnitude >= 5000)
            car->mainin_clutch = 0.0f;
        else
            car->mainin_clutch = (f32)(5000 - magnitude) * k_auto_clutch.ramp;
    } else {
        car->mainin_clutch = 0.0f;
    }
}

PPRet pp_thunk_car_auto_clutch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    car_auto_clutch((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_car_auto_clutch = { "car_auto_clutch", 0x800E5C9Cu, "i", 'v', 32, pp_thunk_car_auto_clutch, 'g' };
