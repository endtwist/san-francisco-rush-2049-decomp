/*
 * make_quat_from_uvs — converts a 3x3 rotation matrix to a quaternion.
 *
 * Reads the matrix at arg0 (row-major, nine floats) and writes four floats at arg1.
 * It picks the largest of the diagonal-based terms (trace test on m[0], m[4], m[8]) to
 * avoid dividing by a small value, writes the quaternion components unnormalised and
 * leaves the scaling to the caller.
 *
 * ROM: 0x800D14F4 (424 bytes)
 */
#include "pp_rt.h"

void pp_make_quat_from_uvs(u32 arg0, u32 arg1);

/* make_quat_from_uvs @ 0x800D14F4 */
void pp_make_quat_from_uvs(u32 arg0, u32 arg1)
{
    {
        f32 temp_f0;
        f32 temp_f12;
        f32 temp_f2;
        f32 new_var;
        temp_f0 = pp_ld_f32(arg0 + 0 * 1u);
        if (temp_f0 >= 0.0f)
            {
                temp_f2 = pp_ld_f32(arg0 + 32 * 1u);
                temp_f12 = pp_ld_f32(arg0 + 16 * 1u);
                if (temp_f2 + temp_f12 >= 0.0f)
                    {
                        new_var = (1.0f + temp_f0) + temp_f12;
                        pp_st_f32(arg1 + 0 * 1u, temp_f2 + new_var);
                        pp_st_f32(arg1 + 4 * 1u, pp_ld_f32(arg0 + 28 * 1u) - pp_ld_f32(arg0 + 20 * 1u));
                        pp_st_f32(arg1 + 8 * 1u, pp_ld_f32(arg0 + 8 * 1u) - pp_ld_f32(arg0 + 24 * 1u));
                        pp_st_f32(arg1 + 12 * 1u, pp_ld_f32(arg0 + 12 * 1u) - pp_ld_f32(arg0 + 4 * 1u));
                        return;
                    }
                pp_st_f32(arg1 + 0 * 1u, pp_ld_f32(arg0 + 28 * 1u) - pp_ld_f32(arg0 + 20 * 1u));
                pp_st_f32(arg1 + 4 * 1u, ((1.0f + pp_ld_f32(arg0 + 0 * 1u)) - pp_ld_f32(arg0 + 16 * 1u)) - pp_ld_f32(arg0 + 32 * 1u));
                pp_st_f32(arg1 + 8 * 1u, pp_ld_f32(arg0 + 12 * 1u) + pp_ld_f32(arg0 + 4 * 1u));
                pp_st_f32(arg1 + 12 * 1u, pp_ld_f32(arg0 + 8 * 1u) + pp_ld_f32(arg0 + 24 * 1u));
                return;
            }
        if (pp_ld_f32(arg0 + 32 * 1u) <= pp_ld_f32(arg0 + 16 * 1u))
            {
                pp_st_f32(arg1 + 0 * 1u, pp_ld_f32(arg0 + 8 * 1u) - pp_ld_f32(arg0 + 24 * 1u));
                pp_st_f32(arg1 + 4 * 1u, pp_ld_f32(arg0 + 12 * 1u) + pp_ld_f32(arg0 + 4 * 1u));
                pp_st_f32(arg1 + 8 * 1u, ((1.0f - pp_ld_f32(arg0 + 0 * 1u)) + pp_ld_f32(arg0 + 16 * 1u)) - pp_ld_f32(arg0 + 32 * 1u));
                pp_st_f32(arg1 + 12 * 1u, pp_ld_f32(arg0 + 28 * 1u) + pp_ld_f32(arg0 + 20 * 1u));
                return;
            }
        pp_st_f32(arg1 + 0 * 1u, pp_ld_f32(arg0 + 12 * 1u) - pp_ld_f32(arg0 + 4 * 1u));
        pp_st_f32(arg1 + 4 * 1u, pp_ld_f32(arg0 + 8 * 1u) + pp_ld_f32(arg0 + 24 * 1u));
        pp_st_f32(arg1 + 8 * 1u, pp_ld_f32(arg0 + 28 * 1u) + pp_ld_f32(arg0 + 20 * 1u));
        pp_st_f32(arg1 + 12 * 1u, ((1.0f - pp_ld_f32(arg0 + 0 * 1u)) - pp_ld_f32(arg0 + 16 * 1u)) + pp_ld_f32(arg0 + 32 * 1u));
    }
}

PPRet pp_thunk_make_quat_from_uvs(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_make_quat_from_uvs(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_make_quat_from_uvs = { "make_quat_from_uvs", 0x800D14F4u, "ii", 'v', 32, pp_thunk_make_quat_from_uvs, 'g' };
