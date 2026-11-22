/*
 * atan2f — arctangent of y/x with the quadrant resolved (libm atan2f).
 *
 * Returns the angle of the point (x, y). When y == y + x (x negligible next to y) it
 * returns 0 for y = 0 and otherwise the +/- pi/2 constants at 0x801238F4 and 0x801238F8.
 * For negative x it adds or subtracts pi (constants 0x801238FC, 0x80123900) around
 * atanf_pos(y / x). For positive x it is atanf(y / x).
 *
 * ROM: 0x8008C768 (268 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

f32 pp_atanf(f32 arg0);
f32 atanf_pos(f32 arg0);

f32 pp_atan2f(f32 y, f32 x);

/* atan2f @ 0x8008C768; named pp_atan2f because atan2f is libm's symbol */
f32 pp_atan2f(f32 y, f32 x)
{
    if (y == y + x) {
        if (y == 0.0f) {
            return (f32)0;
        }
        if (y > 0.0f) {
            return 1.57079637f;
        }
        return (-1.57079637f);
    }
    if (x < 0.0f) {
        if (y >= 0.0f) {
            return 3.14159274f - atanf_pos(-y / x);
        }
        return atanf_pos(y / x) + (-3.14159274f);
    }
    if (y > (f32)0) {
        return pp_atanf(y / x);
    }
    return -pp_atanf(-y / x);
}

PPRet pp_thunk_atan2f(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.f = pp_atan2f(a[0].v.f, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_atan2f = { "atan2f", 0x8008C768u, "ff", 'f', 32, pp_thunk_atan2f, 'g' };
