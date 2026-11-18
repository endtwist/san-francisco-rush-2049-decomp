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
#include "state.h"

void pp_car_auto_clutch(u32 object);


void pp_car_auto_clutch(u32 object)
{
    {
        s32 value = pp_ld_s16(object + 2000 * 1u);
        s32 magnitude;
        if (value >= 0)
            magnitude = value;
        else
            magnitude = -value;
        if (magnitude < 1000 && pp_ld_f32(object + 1836 * 1u) < LD(k_auto_clutch.gas_limit))
            pp_st_f32(object + 1828 * 1u, 1.0f);
        else
            if (pp_ld_f32(object + 1832 * 1u) > LD(k_auto_clutch.brake_threshold))
                {
                    if (magnitude < 4000)
                        pp_st_f32(object + 1828 * 1u, 1.0f);
                    else
                        if (magnitude >= 5000)
                            pp_st_f32(object + 1828 * 1u, 0.0f);
                        else
                            pp_st_f32(object + 1828 * 1u, (f32)(5000 - magnitude) * LD(k_auto_clutch.ramp));
                }
            else
                pp_st_f32(object + 1828 * 1u, 0.0f);
    }
}

PPRet pp_thunk_car_auto_clutch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_auto_clutch(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_auto_clutch = { "car_auto_clutch", 0x800E5C9Cu, "i", 'v', 32, pp_thunk_car_auto_clutch, 'g' };
