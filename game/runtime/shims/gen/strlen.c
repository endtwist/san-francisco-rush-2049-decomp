/*
 * strlen — C library strlen.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80007C40.
 *
 * ROM: 0x80007C40  strlen (libc)
 */
#include "pp_rt.h"

u32 pp_strlen(u32 str);

/* strlen @ 0x80007C40 */
u32 pp_strlen(u32 str)
{
    {
        u32 p;
        p = str;
        if (pp_ld_u8(p) != 0)
            {
                do
                    {
                        p++;
                    }
                while (pp_ld_u8(p) != 0);
            }
        return (u32)((s32)(p - str) / 1);
    }
}

PPRet pp_thunk_strlen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_strlen(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_strlen = { "strlen", 0x80007C40u, "i", 'i', 32, pp_thunk_strlen, 'g' };
