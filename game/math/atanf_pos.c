/*
 * atanf_pos — arctangent of a non-negative float, with range reduction.
 *
 * For an argument below atanf_range.small_limit it uses atanf_poly directly. Above
 * atanf_range.large_limit it uses pi/2 - atanf_poly(1 / x). In between it uses
 * atanf_poly((x - 1) / (x + 1)) plus pi/4.
 * The file also holds a private copy of atanf_poly.
 *
 * ROM: 0x8008C680 (160 bytes)  atanf_pos
 * ROM: 0x8008C5E0 (160 bytes)  atanf_poly
 */
#include "native/types.h"

static f32 atanf_poly(f32 x);
f32 atanf_pos(f32 x);

static f32 atanf_poly(f32 x)
{
    f32 square;
    f32 constant;
    square = x * x;
    constant = atanf_coef.p0;
    return (((((atanf_coef.p4 * square + atanf_coef.p3) * square + atanf_coef.p2) * square + atanf_coef.p1) * square + constant) / (((((square + atanf_coef.q4) * square + atanf_coef.q3) * square + atanf_coef.q2) * square + atanf_coef.q1) * square + constant)) * x;
}

f32 atanf_pos(f32 x)
{
    if (x < atanf_range.small_limit) {
        return atanf_poly(x);
    }
    if (atanf_range.large_limit < x) {
        return atanf_range.half_pi - atanf_poly(1.0f / x);
    }
    return atanf_poly((x - 1.0f) / (x + 1.0f)) + atanf_range.quarter_pi;
}
