/*
 * calcaa — angular acceleration from a moment.
 *
 * out[i] = moment[i] * inverse inertia[i], the diagonal inverse inertia
 * being the floats 3..5 of the record that the first argument points at.
 * Arguments: (model, moment, out).
 *
 * ROM: 0x800E1500 (64 bytes)
 */
#include "pp_rt.h"

void pp_calcaa(u32 arg0, u32 arg1, u32 arg2);


void pp_calcaa(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32(arg2 + 0 * 4u, pp_ld_f32(arg1 + 0 * 4u) * pp_ld_f32(pp_ld_u32(arg0) + 3 * 4u));
        pp_st_f32(arg2 + 1 * 4u, pp_ld_f32(arg1 + 1 * 4u) * pp_ld_f32(pp_ld_u32(arg0) + 4 * 4u));
        pp_st_f32(arg2 + 2 * 4u, pp_ld_f32(arg1 + 2 * 4u) * pp_ld_f32(pp_ld_u32(arg0) + 5 * 4u));
    }
}

PPRet pp_thunk_calcaa(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_calcaa(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_calcaa = { "calcaa", 0x800E1500u, "iii", 'v', 32, pp_thunk_calcaa, 'g' };
