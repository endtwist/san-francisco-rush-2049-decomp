/* GENERATED FILE — build output of gamecore/ported/shims/gen_shims.py. DO NOT EDIT.
 *   function : guMtxIdentF   (libultra guMtxIdentF (callee of gu*F))
 *   ROM addr : 0x80009394   image: static (boot segment, 0x80000400)
 *   source   : SFRush2049-decomp/src/rom/lib_9de0.c (byte-matched: PROMOTED, full-ROM SHA-1 gate)
 *   generator: port.py 1.4 (26da2ad89b) + shims pre-pass
 * Registered in the shim table (shims/shims.c); validated by shims/shim_oracle.c (docs/060). */
#include "pp_rt.h"

void pp_guMtxIdentF(u32 mtx);

/* guMtxIdentF @ 0x80009394: mechanically ported by port.py */
void pp_guMtxIdentF(u32 mtx)
{
    {
        s32 i;
        s32 j;
        f32 one = (f32)(0x1.0000000000000p+0f);
        f32 zero = (f32)(0x0.0p+0f);
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                for ((j = (s32)(0)); (j < 4); (j++))
                    {
                        if ((i == j))
                            {
                                pp_st_f32(((mtx + (u32)(i) * 16u) + (u32)(j) * 4u), one);
                            }
                        else
                            {
                                pp_st_f32(((mtx + (u32)(i) * 16u) + (u32)(j) * 4u), zero);
                            }
                    }
            }
    }
}

PPRet pp_thunk_guMtxIdentF(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_guMtxIdentF((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_guMtxIdentF = { "guMtxIdentF", 0x80009394u, "i", 'v', 32, pp_thunk_guMtxIdentF, 'g' };
