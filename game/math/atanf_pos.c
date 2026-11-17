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

static f32 pp_atanf_poly(f32 arg0);
f32 pp_atanf_pos(f32 arg0);

static /* atanf_poly @ 0x8008C5E0 */
f32 pp_atanf_poly(f32 arg0)
{
    {
        f32 square;
        f32 constant;
        square = arg0 * arg0;
        constant = pp_ld_f32(0x801238C0u);
        return (((((pp_ld_f32(0x801238C4u) * square + pp_ld_f32(0x801238C8u)) * square + pp_ld_f32(0x801238CCu)) * square + pp_ld_f32(0x801238D0u)) * square + constant) / (((((square + pp_ld_f32(0x801238D4u)) * square + pp_ld_f32(0x801238D8u)) * square + pp_ld_f32(0x801238DCu)) * square + pp_ld_f32(0x801238E0u)) * square + constant)) * arg0;
    }
}

/* atanf_pos @ 0x8008C680 */
f32 pp_atanf_pos(f32 arg0)
{
    {
        if (arg0 < pp_ld_f32(0x801238E4u))
            {
                return pp_atanf_poly(arg0);
            }
        if (pp_ld_f32(0x801238E8u) < arg0)
            {
                return pp_ld_f32(0x801238ECu) - pp_atanf_poly(1.0f / arg0);
            }
        return pp_atanf_poly((arg0 - 1.0f) / (arg0 + 1.0f)) + pp_ld_f32(0x801238F0u);
    }
}

PPRet pp_thunk_atanf_pos(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_atanf_pos(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_atanf_pos = { "atanf_pos", 0x8008C680u, "f", 'f', 32, pp_thunk_atanf_pos, 'g' };
