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
 * Native: the frame words of the original (the two modff out-parameters and a scratch float) are locals; modff is called directly by its native signature (diffcheck replays the recorded modff calls through tools/native/targeted/b9_modff_replay.c, linked with --extra); the constants are the model's unk_80123B98 .. unk_80123BC4 floats.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

f32 pp_tanf(f32 x);
f32 pp_modff(f32 input, f32 *ip);   /* libm modff (game/runtime/shims/gen/modff.c) */

/* tan(x) by the rational approximation: reduces x by multiples of pi/2 (constants unk_80123B98 .. unk_80123BC4), returns 0 beyond the range limit, and the quotient is inverted and negated for odd multiples. */
f32 pp_tanf(f32 x)
{
    f32 xnum;
    f32 y;
    f32 f;
    f32 xden;
    f32 quadrant;        /* integer part of x * 2/pi after rounding to nearest */
    f32 whole;           /* integer part of x */
    f32 g;
    if (fabsf(x) > unk_80123B98)
        return 0.0f;
    y = pp_modff(x * unk_80123B9C, &quadrant);
    if (fabsf(y) >= 0.5f)
        quadrant = quadrant + (x < 0.0f ? -1.0f : 1.0f);
    f = pp_modff(x, &whole);
    xnum = ((whole - quadrant * unk_80123BA0) + f) - quadrant * unk_80123BA4;
    f = xnum;
    if (fabsf(xnum) < unk_80123BA8) {
        xden = 1.0f;
    } else {
        g = f * f;
        xnum = (((unk_80123BAC * g + unk_80123BB0) * g + unk_80123BB4) * g) * f + f;
        xden = (((unk_80123BB8 * g + unk_80123BBC) * g + unk_80123BC0) * g + unk_80123BC4) * g + 1.0f;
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
