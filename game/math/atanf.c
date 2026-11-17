/*
 * atanf — arctangent of a float (libm atanf).
 *
 * Odd function: for a positive argument it returns atanf_pos(x), otherwise
 * -atanf_pos(-x).
 *
 * ROM: 0x8008C720 (72 bytes)
 */
#include "pp_rt.h"

f32 pp_atanf(f32 arg0);

/* atanf @ 0x8008C720 */
f32 pp_atanf(f32 arg0)
{
    {
        if (arg0 > 0.0f)
            {
                return pp_call_f(0x8008C680u, "f", "atanf_pos", 1, pp_af(arg0));
            }
        return -pp_call_f(0x8008C680u, "f", "atanf_pos", 1, pp_af(-arg0));
    }
}

PPRet pp_thunk_atanf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_atanf(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_atanf = { "atanf", 0x8008C720u, "f", 'f', 32, pp_thunk_atanf, 'g' };
