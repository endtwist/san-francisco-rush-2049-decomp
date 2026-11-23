/*
 * atanf_poly — rational polynomial core of the arctangent.
 *
 * Evaluates x * P(x^2) / Q(x^2), a fifth-order rational approximation of atan(x) with
 * the coefficients of atanf_coef. It is only accurate for small arguments; atanf_pos
 * reduces the range before calling it.
 *
 * ROM: 0x8008C5E0 (160 bytes)
 */
#include "native/types.h"

f32 pp_atanf_poly(f32 arg0);

f32 pp_atanf_poly(f32 arg0)
{
    f32 square = arg0 * arg0;
    f32 constant = atanf_coef.p0;

    return (((((atanf_coef.p4 * square + atanf_coef.p3) * square + atanf_coef.p2) * square + atanf_coef.p1) * square + constant)
            / (((((square + atanf_coef.q4) * square + atanf_coef.q3) * square + atanf_coef.q2) * square + atanf_coef.q1) * square + constant * 1.0f))
           * arg0;
}
