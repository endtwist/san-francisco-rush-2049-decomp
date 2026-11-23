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

static f32 atanf_poly(f32 arg0);
f32 atanf_pos(f32 arg0);

static f32 atanf_poly(f32 arg0)
{
    f32 square;
    f32 constant;
    square = arg0 * arg0;
    constant = atanf_coef.p0;
    return (((((atanf_coef.p4 * square + atanf_coef.p3) * square + atanf_coef.p2) * square + atanf_coef.p1) * square + constant) / (((((square + atanf_coef.q4) * square + atanf_coef.q3) * square + atanf_coef.q2) * square + atanf_coef.q1) * square + constant)) * arg0;
}

f32 atanf_pos(f32 arg0)
{
    if (arg0 < atanf_range.small_limit) {
        return atanf_poly(arg0);
    }
    if (atanf_range.large_limit < arg0) {
        return atanf_range.half_pi - atanf_poly(1.0f / arg0);
    }
    return atanf_poly((arg0 - 1.0f) / (arg0 + 1.0f)) + atanf_range.quarter_pi;
}
