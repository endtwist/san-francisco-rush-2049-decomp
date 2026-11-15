/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008B32C
 *   ROM addr : 0x8008B32C   size: 116 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008B32C.c (byte-matched; lock src/blob/func_8008B32C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008B32C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008B32C(u32 src, u32 dst, f32 scale);

/* func_8008B32C @ 0x8008B32C: mechanically ported by port.py */
void pp_func_8008B32C(u32 src, u32 dst, f32 scale)
{
    {
        s32 i;
        s32 j;
        for ((i = (s32)(0)); (i < 3); (i++))
            {
                for ((j = (s32)(0)); (j < 3); (j++))
                    {
                        pp_st_f32(((dst + (u32)(i) * 12u) + (u32)(j) * 4u), (pp_ld_f32(((src + (u32)(i) * 12u) + (u32)(j) * 4u)) * scale));
                    }
            }
    }
}

PPRet pp_thunk_func_8008B32C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008B32C((u32)a[0].v.i, (u32)a[1].v.i, (f32)a[2].v.f);
    return r;
}
const PPPortInfo pp_info_func_8008B32C = { "func_8008B32C", 0x8008B32Cu, "iif", 'v', 32, pp_thunk_func_8008B32C, 'g' };
