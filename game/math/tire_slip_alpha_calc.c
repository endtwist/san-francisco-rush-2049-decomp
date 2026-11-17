/*
 * tire_slip_alpha_calc — divides a vector's x by its z, guarding small |z|.
 *
 * Returns x / z for 0 < z < 400 and -x / z for -400 < z < 0 (the sign is flipped for
 * negative z, so the result is x / |z|). Beyond +/-400 it returns x times a constant
 * (0x80123E04 for positive z, 0x80123E08 for negative z), and for z = 0 it returns x.
 *
 * ROM: 0x800BC21C (160 bytes)
 */
#include "pp_rt.h"

f32 pp_tire_slip_alpha_calc(u32 vector);

/* tire_slip_alpha_calc @ 0x800BC21C */
f32 pp_tire_slip_alpha_calc(u32 vector)
{
    {
        f32 value;
        f32 result;
        f32 z;
        value = pp_ld_f32(vector + 0 * 4u);
        result = value;
        z = pp_ld_f32(vector + 2 * 4u);
        if (z > 0.0f)
            {
                if (z < 4.0e2f)
                    result = value / z;
                else
                    result = value * pp_ld_f32(0x80123E04u);
            }
        else
            if (z < 0.0f)
                {
                    if (z > -4.0e2f)
                        result = -value / z;
                    else
                        result = value * pp_ld_f32(0x80123E08u);
                }
        return result;
    }
}

PPRet pp_thunk_tire_slip_alpha_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_tire_slip_alpha_calc(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_tire_slip_alpha_calc = { "tire_slip_alpha_calc", 0x800BC21Cu, "i", 'f', 32, pp_thunk_tire_slip_alpha_calc, 'g' };
