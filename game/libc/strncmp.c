/*
 * strncmp — C library strncmp.
 *
 * Compares up to n bytes of two strings and returns the difference of the bytes
 * where it stopped (a mismatch, a terminator or the n-th byte). Returns 0 when n is 0.
 *
 * ROM: 0x800950AC (116 bytes)
 */
#include "pp_rt.h"

s32 pp_strncmp(u32 s1, u32 s2, u32 n);

/* strncmp @ 0x800950AC */
s32 pp_strncmp(u32 s1, u32 s2, u32 n)
{
    {
        if (n == 0)
            return 0;
        while (n-- != 0 && pp_ld_u8(s1) == pp_ld_u8(s2))
            {
                if (n == 0 || pp_ld_u8(s1) == 0 || pp_ld_u8(s2) == 0)
                    break;
                s1++;
                s2++;
            }
        return pp_ld_u8(s1) - pp_ld_u8(s2);
    }
}

PPRet pp_thunk_strncmp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_strncmp(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_strncmp = { "strncmp", 0x800950ACu, "iii", 'i', 32, pp_thunk_strncmp, 'g' };
