/*
 * tanf — tangent of a float.
 *
 * Returns 0 when |x| exceeds tanf_range_limit. Otherwise it reduces x by the nearest
 * multiple n of pi/2 (n comes from nat_modff of x * tanf_two_over_pi, rounded away from zero at
 * 0.5; the two-part pi/2 is tanf_pio2_hi + tanf_pio2_lo) and evaluates a rational
 * approximation xnum / xden on the remainder; for an odd n it returns -xden / xnum. A
 * remainder below tanf_small_arg uses xden = 1.
 *
 * ROM: 0x800A557C (456 bytes)
 */
#include <math.h>
#include "native/types.h"
#include "native/nat_lib.h"

f32 pp_tanf(f32 x);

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
