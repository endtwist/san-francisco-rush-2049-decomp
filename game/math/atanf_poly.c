/*
 * atanf_poly — rational polynomial core of the arctangent.
 *
 * Evaluates x * P(x^2) / Q(x^2), a fifth-order rational approximation of atan(x) with
 * its coefficients read from the constants at 0x801238C0..0x801238E0. It is only
 * accurate for small arguments; atanf_pos reduces the range before calling it.
 *
 * ROM: 0x8008C5E0 (160 bytes)
 */
#include "pp_rt.h"

f32 pp_atanf_poly(f32 arg0);

/* atanf_poly @ 0x8008C5E0 */
f32 pp_atanf_poly(f32 arg0)
{
    {
        f32 new_var2;
        f32 new_var;
        f32 temp_f2;
        f32 new_var3;
        temp_f2 = arg0 * arg0;
        new_var3 = pp_ld_f32(0x801238C0u);
        new_var2 = arg0 * arg0;
        new_var = temp_f2;
        /* if (0) block dropped */
        return (((((pp_ld_f32(0x801238C4u) * new_var2 + pp_ld_f32(0x801238C8u)) * new_var2 + pp_ld_f32(0x801238CCu)) * new_var2 + pp_ld_f32(0x801238D0u)) * new_var + new_var3) / (((((temp_f2 + pp_ld_f32(0x801238D4u)) * new_var2 + pp_ld_f32(0x801238D8u)) * new_var2 + pp_ld_f32(0x801238DCu)) * new_var2 + pp_ld_f32(0x801238E0u)) * new_var2 + new_var3 * 1.0f)) * arg0;
    }
}

PPRet pp_thunk_atanf_poly(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_atanf_poly(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_atanf_poly = { "atanf_poly", 0x8008C5E0u, "f", 'f', 32, pp_thunk_atanf_poly, 'g' };
