/*
 * matrix_heading — yaw angle of a rotation matrix, written to *out.
 *
 * Takes the angle as atan2f(m[2], m[0]) when both m[6] and m[8] are tiny (below
 * matrix_heading_degenerate_limit, which guards the near-vertical case) and otherwise
 * as atan2f(-m[6], m[8]).
 *
 * ROM: 0x800C4180 (128 bytes)
 */
#include <math.h>
#include "native/types.h"
f32 pp_atan2f(f32 y, f32 x);

void pp_matrix_heading(const f32 *m, f32 *out);

/* Heading angle (atan2) of a 3x3 matrix whose elements 0, 2, 6 and 8 are used: from (m[2], m[0]) when both m[6] and m[8] are below the threshold matrix_heading_degenerate_limit in magnitude, else from (-m[6], m[8]). */
void pp_matrix_heading(const f32 *m, f32 *out)
{
    f32 x = m[6];
    if (fabsf(x) < matrix_heading_degenerate_limit && fabsf(m[8]) < matrix_heading_degenerate_limit)
        *out = pp_atan2f(m[2], m[0]);
    else
        *out = pp_atan2f(-x, m[8]);
}
