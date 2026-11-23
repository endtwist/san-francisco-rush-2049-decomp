/*
 * matrix_heading — yaw angle of a rotation matrix, written to *out.
 *
 * Takes the angle as atan2f(m[2], m[0]) when both m[6] and m[8] are tiny (below the
 * constant at 0x80123F80, which guards the near-vertical case) and otherwise as
 * atan2f(-m[6], m[8]).
 *
 * ROM: 0x800C4180 (128 bytes)
 * Native: the matrix is a float[9] and the result a float, both through the thunk's buffers (nat_nb.h); atan2f stays a registry call.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"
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

PPRet pp_thunk_matrix_heading(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 *m = nb_load_f32(a[0].v.i, 9, NULL), result = 0.0f;
    pp_matrix_heading(m, &result);
    nb_put_f32(a[1].v.i, result);
    nb_free(m);
    return r;
}
const PPPortInfo pp_info_matrix_heading = { "matrix_heading", 0x800C4180u, "ii", 'v', 32, pp_thunk_matrix_heading, 'g' };
