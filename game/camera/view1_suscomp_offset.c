/*
 * view1_suscomp_offset — returns the suspension compression offset of a car.
 *
 * Returns max(0, (compression[0] + compression[1]) / 2 - rest) from car +0x75C
 * and +0x760.
 *
 * ROM: 0x800EAFDC (76 bytes)
 */
#include "pp_rt.h"

f32 pp_view1_suscomp_offset(u32 arg0);

/* view1_suscomp_offset @ 0x800EAFDC */
f32 pp_view1_suscomp_offset(u32 arg0)
{
    {
        f32 t = 0.0f;
        if (pp_ld_f32(0x80124518u))
            {
            }
        t = (pp_ld_f32(arg0 + 1884 * 1u) + pp_ld_f32(arg0 + 1888 * 1u)) * 0.5f;
        if (pp_ld_f32(0x80124518u) < t)
            {
                return t - pp_ld_f32(0x80124518u);
            }
        return 0.0f;
    }
}

PPRet pp_thunk_view1_suscomp_offset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_view1_suscomp_offset(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_view1_suscomp_offset = { "view1_suscomp_offset", 0x800EAFDCu, "i", 'f', 32, pp_thunk_view1_suscomp_offset, 'g' };
