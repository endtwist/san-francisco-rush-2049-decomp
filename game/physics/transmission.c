/*
 * transmission — sets the gear ratio and total drive ratio of a car.
 *
 * ratio (car+0x428) = params[+0x0C] * the entry of the gear-ratio table at
 * 0x80110EC0 for the current gear (s16 +0x3F4) and the transmission type
 * byte (+9); total ratio (+0x42C) = params[+0xA4] (final drive) * ratio.
 *
 * ROM: 0x800E2C70 (80 bytes)
 */
#include "pp_rt.h"

void pp_transmission(u32 arg0);

/* transmission @ 0x800E2C70 */
void pp_transmission(u32 arg0)
{
    {
        pp_st_f32(arg0 + 1064 * 1u, pp_ld_f32(pp_ld_u32(arg0 + 4 * 1u) + 12 * 1u) * pp_ld_f32(0x80110EC0u + (u32)(pp_ld_s16(arg0 + 1012 * 1u) * 4 + pp_ld_s8(arg0 + 9 * 1u) * 24) * 1u));
        pp_st_f32(arg0 + 1068 * 1u, pp_ld_f32(pp_ld_u32(arg0 + 0 * 1u) + 164 * 1u) * pp_ld_f32(arg0 + 1064 * 1u));
    }
}

PPRet pp_thunk_transmission(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_transmission(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_transmission = { "transmission", 0x800E2C70u, "i", 'v', 32, pp_thunk_transmission, 'g' };
