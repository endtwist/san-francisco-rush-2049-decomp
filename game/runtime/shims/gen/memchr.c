/*
 * memchr — C library memchr.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80002730.
 *
 * ROM: 0x80002730  memchr (libc)
 */
#include "pp_rt.h"

u32 pp_memchr(u32 src, u32 c, s32 count);

/* memchr @ 0x80002730 */
u32 pp_memchr(u32 src, u32 c, s32 count)
{
    {
        u32 p = src;
        while (count--)
            {
                if (pp_ld_u8(p) == c)
                    return p;
                p++;
            }
        return 0;
    }
}

PPRet pp_thunk_memchr(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_memchr(a[0].v.i, a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_memchr = { "memchr", 0x80002730u, "iii", 'i', 32, pp_thunk_memchr, 'g' };
