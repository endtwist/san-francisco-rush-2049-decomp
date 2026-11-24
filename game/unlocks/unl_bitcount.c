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
