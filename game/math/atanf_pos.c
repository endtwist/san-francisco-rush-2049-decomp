/*
 * atanf_pos — arctangent of a non-negative float, with range reduction.
 *
 * For an argument below the constant at 0x801238E4 it uses atanf_poly directly. Above
 * the constant at 0x801238E8 it uses pi/2 - atanf_poly(1 / x). In between it uses
 * atanf_poly((x - 1) / (x + 1)) plus the constant at 0x801238F0 (pi/4).
 * The file also holds a private copy of atanf_poly (ROM 0x8008C5E0, 160 bytes).
 *
 * ROM: 0x8008C680 (160 bytes)  atanf_pos
 * ROM: 0x8008C5E0 (160 bytes)  atanf_poly
 */
#include "pp_rt.h"
#include "state.h"

static f32 pp_atanf_poly(f32 arg0);
f32 pp_atanf_pos(f32 arg0);

static /* atanf_poly @ 0x8008C5E0 */
f32 pp_atanf_poly(f32 arg0)
{
    {
        f32 square;
        f32 constant;
        square = arg0 * arg0;
        constant = LD(atanf_coef.p0);
        return (((((LD(atanf_coef.p4) * square + LD(atanf_coef.p3)) * square + LD(atanf_coef.p2)) * square + LD(atanf_coef.p1)) * square + constant) / (((((square + LD(atanf_coef.q4)) * square + LD(atanf_coef.q3)) * square + LD(atanf_coef.q2)) * square + LD(atanf_coef.q1)) * square + constant)) * arg0;
    }
}

/* atanf_pos @ 0x8008C680 */
f32 pp_atanf_pos(f32 arg0)
{
    {
        if (arg0 < LD(atanf_range.small_limit))
            {
                return pp_atanf_poly(arg0);
            }
        if (LD(atanf_range.large_limit) < arg0)
            {
                return LD(atanf_range.half_pi) - pp_atanf_poly(1.0f / arg0);
            }
        return pp_atanf_poly((arg0 - 1.0f) / (arg0 + 1.0f)) + LD(atanf_range.quarter_pi);
    }
}

PPRet pp_thunk_atanf_pos(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_atanf_pos(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_atanf_pos = { "atanf_pos", 0x8008C680u, "f", 'f', 32, pp_thunk_atanf_pos, 'g' };
