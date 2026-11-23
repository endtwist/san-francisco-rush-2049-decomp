/*
 * car_vis_flag_clear — clears one visibility flag of a car.
 *
 * Works on the flag word of the car (carflags[car]): with arg1 nonzero it clears bit
 * 0x8000, otherwise bit 0x4000.
 *
 * ROM: 0x80092484 (112 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

void car_vis_flag_clear(s16 car, s16 which);

/* car_vis_flag_clear @ 0x80092484 */
void car_vis_flag_clear(s16 car, s16 which)
{
    u32 *flags = &NAT_AT(carflags, car).flags;

    if (which != 0)
        *flags &= 0xFFFF7FFFu;
    else
        *flags &= ~0x4000u;
}

PPRet pp_thunk_car_vis_flag_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    car_vis_flag_clear((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_vis_flag_clear = { "car_vis_flag_clear", 0x80092484u, "ii", 'v', 32, pp_thunk_car_vis_flag_clear, 'g' };
