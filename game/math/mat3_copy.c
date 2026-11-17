/*
 * mat3_copy — copies nine floats (a 3x3 matrix) from arg0 to arg1.
 *
 * A plain copy of a 3x3 float matrix (nine floats), with no arithmetic. The name does
 * not describe it.
 *
 * ROM: 0x8008D6B0 (76 bytes)
 */
#include "pp_rt.h"

void pp_mat3_copy(u32 arg0, u32 arg1);

/* mat3_copy @ 0x8008D6B0 */
void pp_mat3_copy(u32 arg0, u32 arg1)
{
    {
        pp_st_f32(arg1 + 0 * 1u, pp_ld_f32(arg0 + 0 * 1u));
        pp_st_f32(arg1 + 4 * 1u, pp_ld_f32(arg0 + 4 * 1u));
        pp_st_f32(arg1 + 8 * 1u, pp_ld_f32(arg0 + 8 * 1u));
        pp_st_f32(arg1 + 12 * 1u, pp_ld_f32(arg0 + 12 * 1u));
        pp_st_f32(arg1 + 16 * 1u, pp_ld_f32(arg0 + 16 * 1u));
        pp_st_f32(arg1 + 20 * 1u, pp_ld_f32(arg0 + 20 * 1u));
        pp_st_f32(arg1 + 24 * 1u, pp_ld_f32(arg0 + 24 * 1u));
        pp_st_f32(arg1 + 28 * 1u, pp_ld_f32(arg0 + 28 * 1u));
        pp_st_f32(arg1 + 32 * 1u, pp_ld_f32(arg0 + 32 * 1u));
    }
}

PPRet pp_thunk_mat3_copy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mat3_copy(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_mat3_copy = { "mat3_copy", 0x8008D6B0u, "ii", 'v', 32, pp_thunk_mat3_copy, 'g' };
