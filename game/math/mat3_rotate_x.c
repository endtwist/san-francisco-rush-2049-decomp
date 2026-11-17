/*
 * mat3_rotate_x — rotates a matrix about the x axis, in place.
 *
 * Skipped when |angle| is at most 0.0001. Otherwise, for each column, rows 1 and 2
 * are mixed by cos and sin of the angle (rows 1/2 of the column become
 * row1*cos - row2*sin and row2*cos + row1*sin).
 *
 * ROM: 0x80090F44 (168 bytes)
 */
#include "pp_rt.h"

void pp_mat3_rotate_x(f32 angle, u32 uv);

/* mat3_rotate_x @ 0x80090F44 */
void pp_mat3_rotate_x(f32 angle, u32 uv)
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
                        ut = pp_ld_f32(uv + 1 * 12u + (u32)i * 4u) * cost - pp_ld_f32(uv + 2 * 12u + (u32)i * 4u) * sint;
                        pp_st_f32(uv + 2 * 12u + (u32)i * 4u, pp_ld_f32(uv + 2 * 12u + (u32)i * 4u) * cost + pp_ld_f32(uv + 1 * 12u + (u32)i * 4u) * sint);
                        pp_st_f32(uv + 1 * 12u + (u32)i * 4u, ut);
                    }
            }
    }
}

PPRet pp_thunk_mat3_rotate_x(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mat3_rotate_x(a[0].v.f, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_mat3_rotate_x = { "mat3_rotate_x", 0x80090F44u, "fi", 'v', 32, pp_thunk_mat3_rotate_x, 'g' };
