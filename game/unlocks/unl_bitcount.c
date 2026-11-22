/*
 * unl_bitcount — counts the set bits of a value, looking at no more than n of them.
 *
 * Walks the low n (a u8) bits of x from the bottom and stops early once x is 0. Used on the coin bytes of the player profile.
 *
 * ROM: 0x800B78A4 (76 bytes)
 */
#include "pp_rt.h"

s32 pp_unl_bitcount(u32 x, u8 n);

s32 pp_unl_bitcount(u32 x, u8 n)
{
    {
        s32 c = 0;
        while (n != 0 && x != 0)
            {
                if (x & 1)
                    {
                        c++;
                    }
                n--;
                x = x >> 1;
            }
        return c;
    }
}

PPRet pp_thunk_unl_bitcount(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_unl_bitcount(a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_unl_bitcount = { "unl_bitcount", 0x800B78A4u, "ii", 'i', 32, pp_thunk_unl_bitcount, 'g' };
