/*
 * memcmp — C library memcmp.
 *
 * Compares `count` bytes of two buffers and returns the difference of the first
 * pair of bytes that differ (unsigned), or 0 when all match.
 *
 * ROM: 0x800A1910 (300 bytes)
 */
#include "pp_rt.h"

s32 pp_memcmp(u32 memory, u32 right, s32 count);

/* memcmp @ 0x800A1910 */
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
