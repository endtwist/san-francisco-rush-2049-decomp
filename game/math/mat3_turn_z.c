/*
 * mat3_turn_z — rotates a matrix's columns about z, in place (row-vector form).
 *
 * Skipped when |angle| is at most 0.001. Otherwise, for each row i, entries 0 and 1
 * are mixed by cos and sin (entry 0 becomes e0*cos - e1*sin, entry 1 becomes
 * e1*cos + e0*sin). It is the transposed counterpart of mat3_rotate_z, with a
 * wider dead zone.
 *
 * ROM: 0x800B5940 (168 bytes)
 */
#include "pp_rt.h"

void pp_mat3_turn_z(f32 angle, u32 uv);

/* mat3_turn_z @ 0x800B5940 */
void pp_mat3_turn_z(f32 angle, u32 uv)
{
    {
        f32 ut;
        f32 sint;
        f32 cost;
        s32 i;
        if (angle < -0.001f || angle > 0.001f)
            {
                sint = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(angle));
                cost = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(angle));
                for (i = 0; i < 3; i++)
                    {
                        ut = pp_ld_f32(uv + (u32)i * 12u + 0 * 4u) * cost - pp_ld_f32(uv + (u32)i * 12u + 1 * 4u) * sint;
                        pp_st_f32(uv + (u32)i * 12u + 1 * 4u, pp_ld_f32(uv + (u32)i * 12u + 1 * 4u) * cost + pp_ld_f32(uv + (u32)i * 12u + 0 * 4u) * sint);
                        pp_st_f32(uv + (u32)i * 12u + 0 * 4u, ut);
                    }
            }
    }
}

PPRet pp_thunk_mat3_turn_z(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mat3_turn_z(a[0].v.f, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_mat3_turn_z = { "mat3_turn_z", 0x800B5940u, "fi", 'v', 32, pp_thunk_mat3_turn_z, 'g' };
