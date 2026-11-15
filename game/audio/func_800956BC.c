/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800956BC
 *   ROM addr : 0x800956BC   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800956BC.c (byte-matched; lock src/blob/func_800956BC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800956BC.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800956BC(s32 key);

/* func_800956BC @ 0x800956BC: mechanically ported by port.py */
u32 pp_func_800956BC(s32 key)
{
    {
        u32 node;
        for ((node = (u32)(((u32)(pp_ld_u32((0x80146160u + 12 /*.head*/)))))); (node != ((u32)(0))); (node = (u32)(pp_ld_u32((node + 4 /*Node.next*/)))))
            {
                if (((pp_ld_s32((node + 12 /*Node.key*/)) == key) && (((s32)(pp_ld_u8((node + 8 /*Node.kind*/)))) == 3)))
                    return node;
            }
        return ((u32)(0));
    }
}

PPRet pp_thunk_func_800956BC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800956BC((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800956BC = { "func_800956BC", 0x800956BCu, "i", 'i', 32, pp_thunk_func_800956BC, 'g' };
