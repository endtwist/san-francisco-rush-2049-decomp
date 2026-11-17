/*
 * salNormalizeVector — MusyX: scales a 3-float vector to unit length in
 * place and returns its original length. There is no guard for a zero
 * vector.
 *
 * ROM: 0x80024C9C (104 bytes)
 */
#include "pp_rt.h"

f32 pp_salNormalizeVector(u32 vec);

f32 pp_salNormalizeVector(u32 vec)
{
    {
        f32 length;
        length = sqrtf((pp_ld_f32(vec + 0 /*Vector.x*/) * pp_ld_f32(vec + 0 /*Vector.x*/) + pp_ld_f32(vec + 4 /*Vector.y*/) * pp_ld_f32(vec + 4 /*Vector.y*/)) + pp_ld_f32(vec + 8 /*Vector.z*/) * pp_ld_f32(vec + 8 /*Vector.z*/));
        pp_st_f32(vec + 0 /*Vector.x*/, pp_ld_f32(vec + 0 /*Vector.x*/) / length);
        pp_st_f32(vec + 4 /*Vector.y*/, pp_ld_f32(vec + 4 /*Vector.y*/) / length);
        pp_st_f32(vec + 8 /*Vector.z*/, pp_ld_f32(vec + 8 /*Vector.z*/) / length);
        return length;
    }
}

PPRet pp_thunk_salNormalizeVector(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_salNormalizeVector(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_salNormalizeVector = { "salNormalizeVector", 0x80024C9Cu, "i", 'f', 32, pp_thunk_salNormalizeVector, 'g' };
