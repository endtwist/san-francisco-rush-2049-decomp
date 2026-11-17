/*
 * mat3_transpose — transposes a 3x3 float matrix in place.
 *
 * Swaps entries (0,1)/(1,0), (0,2)/(2,0) and (1,2)/(2,1).
 *
 * ROM: 0x800C0828 (52 bytes)
 */
#include "pp_rt.h"

void pp_mat3_transpose(u32 a);

/* mat3_transpose @ 0x800C0828 */
void pp_mat3_transpose(u32 a)
{
    {
        f32 t;
        t = pp_ld_f32(a + 1 * 4u);
        pp_st_f32(a + 1 * 4u, pp_ld_f32(a + 3 * 4u));
        pp_st_f32(a + 3 * 4u, t);
        t = pp_ld_f32(a + 2 * 4u);
        pp_st_f32(a + 2 * 4u, pp_ld_f32(a + 6 * 4u));
        pp_st_f32(a + 6 * 4u, t);
        t = pp_ld_f32(a + 5 * 4u);
        pp_st_f32(a + 5 * 4u, pp_ld_f32(a + 7 * 4u));
        pp_st_f32(a + 7 * 4u, t);
    }
}

PPRet pp_thunk_mat3_transpose(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mat3_transpose(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_mat3_transpose = { "mat3_transpose", 0x800C0828u, "i", 'v', 32, pp_thunk_mat3_transpose, 'g' };
