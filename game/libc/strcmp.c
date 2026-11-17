/*
 * strcmp — C library strcmp.
 *
 * Compares two strings byte by byte as unsigned values and returns the difference at
 * the first mismatch or at the terminator.
 *
 * ROM: 0x8008AD04 (68 bytes)
 */
#include "pp_rt.h"

s32 pp_strcmp(u32 arg0, u32 arg1);

/* strcmp @ 0x8008AD04 */
s32 pp_strcmp(u32 arg0, u32 arg1)
{
    {
        s32 v;
        v = pp_ld_u8(arg0);
        if (v != 0 && v == pp_ld_u8(arg1))
            {
                do
                    {
                        v = pp_ld_u8(arg0 + 1 * 1u);
                        arg0++;
                        arg1++;
                    }
                while (v != 0 && v == pp_ld_u8(arg1));
            }
        return v - pp_ld_u8(arg1);
    }
}

PPRet pp_thunk_strcmp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_strcmp(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_strcmp = { "strcmp", 0x8008AD04u, "ii", 'i', 32, pp_thunk_strcmp, 'g' };
