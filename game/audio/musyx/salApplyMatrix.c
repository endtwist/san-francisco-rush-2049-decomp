/*
 * salApplyMatrix — MusyX: transforms a 3-float vector.
 *
 * out = 3x3 matrix * in + translation, where the matrix is nine floats
 * followed by the three-float translation at offset 36.
 *
 * ROM: 0x80024BF0 (172 bytes)
 */
#include "pp_rt.h"

void pp_salApplyMatrix(u32 mat, u32 in, u32 out);

void pp_salApplyMatrix(u32 mat, u32 in, u32 out)
{
    {
        pp_st_f32(out + 0 /*SalVector.x*/, ((pp_ld_f32(mat + 0 /*SalMatrix.m*/ + 0 * 12u + 0 * 4u) * pp_ld_f32(in + 0 /*SalVector.x*/) + pp_ld_f32(mat + 0 /*SalMatrix.m*/ + 0 * 12u + 1 * 4u) * pp_ld_f32(in + 4 /*SalVector.y*/)) + pp_ld_f32(mat + 0 /*SalMatrix.m*/ + 0 * 12u + 2 * 4u) * pp_ld_f32(in + 8 /*SalVector.z*/)) + pp_ld_f32(mat + 36 /*SalMatrix.t*/ + 0 * 4u));
        pp_st_f32(out + 4 /*SalVector.y*/, ((pp_ld_f32(mat + 0 /*SalMatrix.m*/ + 1 * 12u + 0 * 4u) * pp_ld_f32(in + 0 /*SalVector.x*/) + pp_ld_f32(mat + 0 /*SalMatrix.m*/ + 1 * 12u + 1 * 4u) * pp_ld_f32(in + 4 /*SalVector.y*/)) + pp_ld_f32(mat + 0 /*SalMatrix.m*/ + 1 * 12u + 2 * 4u) * pp_ld_f32(in + 8 /*SalVector.z*/)) + pp_ld_f32(mat + 36 /*SalMatrix.t*/ + 1 * 4u));
        pp_st_f32(out + 8 /*SalVector.z*/, ((pp_ld_f32(mat + 0 /*SalMatrix.m*/ + 2 * 12u + 0 * 4u) * pp_ld_f32(in + 0 /*SalVector.x*/) + pp_ld_f32(mat + 0 /*SalMatrix.m*/ + 2 * 12u + 1 * 4u) * pp_ld_f32(in + 4 /*SalVector.y*/)) + pp_ld_f32(mat + 0 /*SalMatrix.m*/ + 2 * 12u + 2 * 4u) * pp_ld_f32(in + 8 /*SalVector.z*/)) + pp_ld_f32(mat + 36 /*SalMatrix.t*/ + 2 * 4u));
    }
}

PPRet pp_thunk_salApplyMatrix(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_salApplyMatrix(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_salApplyMatrix = { "salApplyMatrix", 0x80024BF0u, "iii", 'v', 32, pp_thunk_salApplyMatrix, 'g' };
