/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A46CC
 *   ROM addr : 0x800A46CC   size: 112 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A46CC.c (byte-matched; lock src/blob/func_800A46CC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/libc/func_800A46CC.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800A46CC(u32 s1, u32 s2, u32 n);

/* func_800A46CC @ 0x800A46CC: mechanically ported by port.py */
u32 pp_func_800A46CC(u32 s1, u32 s2, u32 n)
{
    {
        u32 r = s1;
        while (pp_ld_u8(s1) != 0)
            s1++;
        while (n-- != 0 && pp_st_u8(s1++, pp_ld_u8(s2++)) != 0)
            {
                if (n == 0)
                    pp_st_u8(s1, 0);
            }
        return r;
    }
}

PPRet pp_thunk_func_800A46CC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_func_800A46CC(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A46CC = { "func_800A46CC", 0x800A46CCu, "iii", 'i', 32, pp_thunk_func_800A46CC, 'g' };
