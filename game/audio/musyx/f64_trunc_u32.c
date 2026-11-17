/*
 * f64_trunc_u32 — truncates a double to an unsigned 32-bit integer and
 * returns it as a double again.
 *
 * ROM: 0x8001E688 (184 bytes)
 */
#include "pp_rt.h"

f64 pp_f64_trunc_u32(f64 value);

f64 pp_f64_trunc_u32(f64 value)
{
    {
        return (f64)pp_f2i_u32(value);
    }
}

PPRet pp_thunk_f64_trunc_u32(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.d = pp_f64_trunc_u32(a[0].v.d);
    return r;
}
const PPPortInfo pp_info_f64_trunc_u32 = { "f64_trunc_u32", 0x8001E688u, "d", 'd', 32, pp_thunk_f64_trunc_u32, 'g' };
