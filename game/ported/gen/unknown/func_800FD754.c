/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FD754
 *   ROM addr : 0x800FD754   size: 148 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FD754.c (byte-matched; lock src/blob/func_800FD754.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800FD754.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800FD754(u32 src, u32 dst, f32 sx, f32 sy, f32 sz);

/* func_800FD754 @ 0x800FD754: mechanically ported by port.py */
void pp_func_800FD754(u32 src, u32 dst, f32 sx, f32 sy, f32 sz)
{
    {
        s32 i;
        for ((i = (s32)(0)); (i < 3); (i++))
            {
                pp_st_f32((dst + (u32)(i) * 4u), (pp_ld_f32((src + (u32)(i) * 4u)) * sx));
                pp_st_f32((dst + (u32)((i + 3)) * 4u), (pp_ld_f32((src + (u32)((i + 3)) * 4u)) * sy));
                pp_st_f32((dst + (u32)((i + 6)) * 4u), (pp_ld_f32((src + (u32)((i + 6)) * 4u)) * sz));
            }
    }
}

PPRet pp_thunk_func_800FD754(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800FD754((u32)a[0].v.i, (u32)a[1].v.i, (f32)a[2].v.f, (f32)a[3].v.f, (f32)a[4].v.f);
    return r;
}
const PPPortInfo pp_info_func_800FD754 = { "func_800FD754", 0x800FD754u, "iifff", 'v', 32, pp_thunk_func_800FD754, 'g' };
