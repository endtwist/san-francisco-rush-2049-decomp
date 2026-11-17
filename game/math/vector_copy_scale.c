/*
 * vector_copy_scale — writes a vector scaled to unit length.
 *
 * dst = src * vec3_inv_len(src). arg0 is the source and arg1 the destination;
 * they may be the same vector.
 *
 * ROM: 0x8008B474 (80 bytes)
 */
#include "pp_rt.h"

void pp_vector_copy_scale(u32 arg0, u32 arg1);

/* vector_copy_scale @ 0x8008B474 */
void pp_vector_copy_scale(u32 arg0, u32 arg1)
{
    {
        f32 temp_f0;
        temp_f0 = pp_call_f(0x8008B424u, "i", "vec3_inv_len", 1, pp_ai(arg0));
        pp_st_f32(arg1 + 0 * 1u, pp_ld_f32(arg0 + 0 * 1u) * temp_f0);
        pp_st_f32(arg1 + 4 * 1u, pp_ld_f32(arg0 + 4 * 1u) * temp_f0);
        pp_st_f32(arg1 + 8 * 1u, pp_ld_f32(arg0 + 8 * 1u) * temp_f0);
    }
}

PPRet pp_thunk_vector_copy_scale(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vector_copy_scale(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_vector_copy_scale = { "vector_copy_scale", 0x8008B474u, "ii", 'v', 32, pp_thunk_vector_copy_scale, 'g' };
