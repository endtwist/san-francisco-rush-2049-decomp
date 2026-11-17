/*
 * matrix_heading — yaw angle of a rotation matrix, written to *out.
 *
 * Takes the angle as atan2f(m[2], m[0]) when both m[6] and m[8] are tiny (below the
 * constant at 0x80123F80, which guards the near-vertical case) and otherwise as
 * atan2f(-m[6], m[8]).
 *
 * ROM: 0x800C4180 (128 bytes)
 */
#include "pp_rt.h"

void pp_matrix_heading(u32 m, u32 out);

/* matrix_heading @ 0x800C4180 */
void pp_matrix_heading(u32 m, u32 out)
{
    {
        f32 x = pp_ld_f32(m + 6 * 4u);
        if (fabsf(x) < pp_ld_f32(0x80123F80u) && fabsf(pp_ld_f32(m + 8 * 4u)) < pp_ld_f32(0x80123F80u))
            {
                pp_st_f32(out, pp_call_f(0x8008C768u, "ff", "atan2f", 2, pp_af(pp_ld_f32(m + 2 * 4u)), pp_af(pp_ld_f32(m + 0 * 4u))));
            }
        else
            {
                pp_st_f32(out, pp_call_f(0x8008C768u, "ff", "atan2f", 2, pp_af(-x), pp_af(pp_ld_f32(m + 8 * 4u))));
            }
    }
}

PPRet pp_thunk_matrix_heading(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_matrix_heading(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_matrix_heading = { "matrix_heading", 0x800C4180u, "ii", 'v', 32, pp_thunk_matrix_heading, 'g' };
