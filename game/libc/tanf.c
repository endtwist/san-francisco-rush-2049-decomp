/*
 * tanf — libm tangent of a float.
 *
 * Returns 0 when |x| exceeds the limit at 0x80123B98. Otherwise it reduces x by the
 * nearest multiple n of pi/2 (the multiplier and the two-part pi/2 constants are at
 * 0x80123B9C..0x80123BA4, with n taken with modff and rounded away from zero at
 * 0.5) and evaluates a rational approximation xnum / xden on the remainder; for an odd n it
 * returns -xden / xnum. A remainder below the constant at 0x80123BA8 uses xden = 1.
 *
 * ROM: 0x800A557C (456 bytes)
 */
#include "pp_rt.h"

f32 pp_tanf(f32 x);

/* tanf @ 0x800A557C */
f32 pp_tanf(f32 x)
{
    PP_FRAME(_fp, 8);
    {
        f32 xnum;
        f32 y;
        f32 f;
        f32 xden;
        if (fabsf(x) > pp_ld_f32(0x80123B98u))
            {
                return 0.0f;
            }
        y = pp_call_f(0x80002A64u, "fi", "modff", 2, pp_af(x * pp_ld_f32(0x80123B9Cu)), pp_ai(_fp + 4));
        if (fabsf(y) >= 0.5f)
            {
                pp_st_f32(_fp + 4, pp_ld_f32(_fp + 4) + (x < 0.0f ? -1.0f : 1.0f));
            }
        f = pp_call_f(0x80002A64u, "fi", "modff", 2, pp_af(x), pp_ai(_fp + 0));
        xnum = ((pp_ld_f32(_fp + 0) - pp_ld_f32(_fp + 4) * pp_ld_f32(0x80123BA0u)) + f) - pp_ld_f32(_fp + 4) * pp_ld_f32(0x80123BA4u);
        f = xnum;
        if (fabsf(xnum) < pp_ld_f32(0x80123BA8u))
            {
                xden = 1.0f;
            }
        else
            {
                pp_st_f32(_fp + 0, f * f);
                xnum = (((pp_ld_f32(0x80123BACu) * pp_ld_f32(_fp + 0) + pp_ld_f32(0x80123BB0u)) * pp_ld_f32(_fp + 0) + pp_ld_f32(0x80123BB4u)) * pp_ld_f32(_fp + 0)) * f + f;
                xden = (((pp_ld_f32(0x80123BB8u) * pp_ld_f32(_fp + 0) + pp_ld_f32(0x80123BBCu)) * pp_ld_f32(_fp + 0) + pp_ld_f32(0x80123BC0u)) * pp_ld_f32(_fp + 0) + pp_ld_f32(0x80123BC4u)) * pp_ld_f32(_fp + 0) + 1.0f;
            }
        if (pp_f2i_s32(pp_ld_f32(_fp + 4)) & 1)
            {
                return xden / -xnum;
            }
        return xnum / xden;
    }
}

PPRet pp_thunk_tanf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_tanf(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_tanf = { "tanf", 0x800A557Cu, "f", 'f', 32, pp_thunk_tanf, 'g' };
