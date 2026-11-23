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
 * Native: the frame words of the original (the two modff out-parameters and a scratch float) are locals; modff is called directly by its native signature (diffcheck replays the recorded modff calls through tools/native/targeted/b9_modff_replay.c, linked with --extra); the constants are the model's tanf_range_limit .. tanf_den_g1 floats.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_lib.h"

f32 pp_tanf(f32 x);

/* tan(x) by the rational approximation: reduces x by multiples of pi/2 (constants tanf_range_limit .. tanf_den_g1), returns 0 beyond the range limit, and the quotient is inverted and negated for odd multiples. */
f32 pp_tanf(f32 x)
{
    f32 xnum;
    f32 y;
    f32 f;
    f32 xden;
    f32 quadrant;        /* integer part of x * 2/pi after rounding to nearest */
    f32 whole;           /* integer part of x */
    f32 g;
    if (fabsf(x) > tanf_range_limit)
        return 0.0f;
    y = nat_modff(x * tanf_two_over_pi, &quadrant);
    if (fabsf(y) >= 0.5f)
        quadrant = quadrant + (x < 0.0f ? -1.0f : 1.0f);
    f = nat_modff(x, &whole);
    xnum = ((whole - quadrant * tanf_pio2_hi) + f) - quadrant * tanf_pio2_lo;
    f = xnum;
    if (fabsf(xnum) < tanf_small_arg) {
        xden = 1.0f;
    } else {
        g = f * f;
        xnum = (((tanf_num_g3 * g + tanf_num_g2) * g + tanf_num_g1) * g) * f + f;
        xden = (((tanf_den_g4 * g + tanf_den_g3) * g + tanf_den_g2) * g + tanf_den_g1) * g + 1.0f;
    }
    if (pp_f2i_s32(quadrant) & 1)
        return xden / -xnum;
    return xnum / xden;
}

PPRet pp_thunk_tanf(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_tanf(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_tanf = { "tanf", 0x800A557Cu, "f", 'f', 32, pp_thunk_tanf, 'g' };
