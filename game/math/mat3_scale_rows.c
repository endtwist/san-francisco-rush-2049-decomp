/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : mat3_scale_rows
 *   ROM addr : 0x800FD754   size: 148 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FD754.c (byte-matched; lock src/blob/func_800FD754.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/mat3_scale_rows.c (see docs/058). */
#include "pp_rt.h"

void pp_mat3_scale_rows(u32 src, u32 dst, f32 sx, f32 sy, f32 sz);

/* mat3_scale_rows @ 0x800FD754: mechanically ported by port.py */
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
