/*
 * memcpy — C library memcpy.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80007C68.
 *
 * ROM: 0x80007C68  memcpy (libc)
 */
#include "pp_rt.h"

u32 pp_memcpy(u32 s1, u32 s2, u32 n);

/* memcpy @ 0x80007C68 */
u32 pp_memcpy(u32 s1, u32 s2, u32 n)
{
    {
        u32 su1 = s1;
        u32 su2 = s2;
        while (n > 0)
            {
                pp_st_u8(su1, pp_ld_u8(su2));
                su1++;
                su2++;
                n--;
            }
        return s1;
    }
}

PPRet pp_thunk_memcpy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_memcpy(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_memcpy = { "memcpy", 0x80007C68u, "iii", 'i', 32, pp_thunk_memcpy, 'g' };
