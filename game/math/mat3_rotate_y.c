/*
 * mat3_rotate_y — rotates a matrix about the y axis, in place.
 *
 * Skipped when |angle| is at most 0.0001. Otherwise, for each column, rows 0 and 2
 * are mixed by cos and sin of the angle (row 0 becomes row0*cos + row2*sin, row 2
 * becomes row2*cos - row0*sin).
 *
 * ROM: 0x80090E9C (168 bytes)
 */
#include "pp_rt.h"

void pp_mat3_rotate_y(f32 angle, u32 uv);

/* mat3_rotate_y @ 0x80090E9C */
void pp_mat3_rotate_y(f32 angle, u32 uv)
{
    {
        f32 ut;
        f32 sint;
        f32 cost;
        s32 i;
        if (angle < -0.0001f || angle > 0.0001f)
            {
                sint = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(angle));
                cost = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(angle));
                for (i = 0; i < 3; i++)
                    {
                        ut = pp_ld_f32(uv + 0 * 12u + (u32)i * 4u) * cost + pp_ld_f32(uv + 2 * 12u + (u32)i * 4u) * sint;
                        pp_st_f32(uv + 2 * 12u + (u32)i * 4u, pp_ld_f32(uv + 2 * 12u + (u32)i * 4u) * cost - pp_ld_f32(uv + 0 * 12u + (u32)i * 4u) * sint);
                        pp_st_f32(uv + 0 * 12u + (u32)i * 4u, ut);
                    }
            }
    }
}

PPRet pp_thunk_mat3_rotate_y(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mat3_rotate_y(a[0].v.f, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_mat3_rotate_y = { "mat3_rotate_y", 0x80090E9Cu, "fi", 'v', 32, pp_thunk_mat3_rotate_y, 'g' };
