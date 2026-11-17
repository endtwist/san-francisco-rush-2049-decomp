/*
 * mat3_scale_rows — copies a 3x3 matrix, scaling each row by its own factor.
 *
 * Row 0 of `src` is multiplied by sx, row 1 by sy and row 2 by sz, and the result is
 * written to `dst`.
 *
 * ROM: 0x800FD754 (148 bytes)
 */
#include "pp_rt.h"

void pp_mat3_scale_rows(u32 src, u32 dst, f32 sx, f32 sy, f32 sz);

/* mat3_scale_rows @ 0x800FD754 */
void pp_mat3_scale_rows(u32 src, u32 dst, f32 sx, f32 sy, f32 sz)
{
    {
        s32 i;
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(dst + (u32)i * 4u, pp_ld_f32(src + (u32)i * 4u) * sx);
                pp_st_f32(dst + (u32)(i + 3) * 4u, pp_ld_f32(src + (u32)(i + 3) * 4u) * sy);
                pp_st_f32(dst + (u32)(i + 6) * 4u, pp_ld_f32(src + (u32)(i + 6) * 4u) * sz);
            }
    }
}

PPRet pp_thunk_mat3_scale_rows(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_mat3_scale_rows(a[0].v.i, a[1].v.i, a[2].v.f, a[3].v.f, a[4].v.f);
    return r;
}
const PPPortInfo pp_info_mat3_scale_rows = { "mat3_scale_rows", 0x800FD754u, "iifff", 'v', 32, pp_thunk_mat3_scale_rows, 'g' };
