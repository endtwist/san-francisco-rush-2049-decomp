/*
 * strcpy — C library strcpy.
 *
 * Copies the string at arg1 including its terminator to arg0 and returns arg0.
 *
 * ROM: 0x800A473C (52 bytes)
 */
#include "pp_rt.h"

u32 pp_strcpy(u32 arg0, u32 arg1);

/* strcpy @ 0x800A473C */
u32 pp_strcpy(u32 arg0, u32 arg1)
{
    {
        u32 r = arg0;
        while (pp_st_u8(arg0++, pp_ld_u8(arg1++)) != 0)
            {
            }
        return r;
    }
}

PPRet pp_thunk_strcpy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_strcpy(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_strcpy = { "strcpy", 0x800A473Cu, "ii", 'i', 32, pp_thunk_strcpy, 'g' };
