/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : memcmp
 *   ROM addr : 0x800A1910   size: 300 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/func_800A1910.c (byte-matched; lock src/blob/func_800A1910.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/libc/memcmp.c (see docs/058). */
#include "pp_rt.h"

s32 pp_memcmp(u32 memory, u32 right, s32 count);

/* memcmp @ 0x800A1910: mechanically ported by port.py */
s32 pp_memcmp(u32 memory, u32 right, s32 count)
{
    {
        if (count != 0)
            {
                u32 left = memory;
                do
                    {
                        if (pp_ld_u8(left++) != pp_ld_u8(right++))
                            return pp_ld_u8(--left) - pp_ld_u8(--right);
                    }
                while (--count != 0);
            }
        return 0;
    }
}

PPRet pp_thunk_memcmp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_memcmp(a[0].v.i, a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_memcmp = { "memcmp", 0x800A1910u, "iii", 'i', 32, pp_thunk_memcmp, 'g' };
