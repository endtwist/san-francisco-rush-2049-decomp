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
#include "state.h"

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
        new_var3 = LD(atanf_coef.p0);
        new_var2 = arg0 * arg0;
        new_var = temp_f2;
        /* if (0) block dropped */
        return (((((LD(atanf_coef.p4) * new_var2 + LD(atanf_coef.p3)) * new_var2 + LD(atanf_coef.p2)) * new_var2 + LD(atanf_coef.p1)) * new_var + new_var3) / (((((temp_f2 + LD(atanf_coef.q4)) * new_var2 + LD(atanf_coef.q3)) * new_var2 + LD(atanf_coef.q2)) * new_var2 + LD(atanf_coef.q1)) * new_var2 + new_var3 * 1.0f)) * arg0;
    }
}
