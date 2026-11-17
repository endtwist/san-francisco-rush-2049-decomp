/*
 * strcat — C library strcat.
 *
 * Appends the string at arg1 (with its terminator) to the end of the string at arg0
 * and returns arg0.
 *
 * ROM: 0x800A4770 (80 bytes)
 */
#include "pp_rt.h"

u32 pp_strcat(u32 arg0, u32 arg1);

/* strcat @ 0x800A4770 */
u32 pp_strcat(u32 arg0, u32 arg1)
{
    {
        u32 r = arg0;
        while (pp_ld_u8(arg0) != 0)
            {
                arg0++;
            }
        while (pp_st_u8(arg0++, pp_ld_u8(arg1++)) != 0)
            {
            }
        return r;
    }
}

PPRet pp_thunk_strcat(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_strcat(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_strcat = { "strcat", 0x800A4770u, "ii", 'i', 32, pp_thunk_strcat, 'g' };
