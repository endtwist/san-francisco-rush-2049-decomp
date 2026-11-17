/*
 * code_bits_begin — starts a new circuit-code bit stream.
 *
 * `a` is the number of data bits and `b` the checksum field width. The
 * first time it runs (while the s32 at 0x801170F8 is non-zero) it builds
 * the 32-entry inverse of the symbol permutation held at *0x80116FE4 into
 * 0x80116FE8. It then stores the byte count (a + b + 7) / 8 at 0x801170E8,
 * fails with 0 if that exceeds 32 or if b exceeds 32, clears that many
 * bytes of the bit buffer at 0x8012E618, stores a (0x801170EC) and b
 * (0x801170F0), resets the bit cursor (0x801170F4) and returns 1.
 *
 * ROM: 0x800DC628 (248 bytes)
 */
#include "pp_rt.h"

s32 pp_code_bits_begin(u32 a, u32 b);

s32 pp_code_bits_begin(u32 a, u32 b)
{
    {
        s32 i;
        if (pp_ld_s32(0x801170F8u))
            {
                pp_st_s32(0x801170F8u, 0);
                for (i = 0; i < 32; i++)
                    {
                        pp_st_u8(0x80116FE8u + pp_ld_u8(pp_ld_u32(0x80116FE4u) + (u32)i * 1u) * 1u, (u8)i);
                    }
            }
        pp_st_u16(0x801170E8u, (u16)((a + b + 7) >> 3));
        if (pp_ld_u16(0x801170E8u) > 32)
            return 0;
        if (b > 32)
            return 0;
        for (i = 0; i < pp_ld_u16(0x801170E8u); i++)
            {
                pp_st_u8(0x8012E618u + (u32)i * 1u, 0);
            }
        pp_st_u16(0x801170ECu, (u16)a);
        pp_st_u16(0x801170F0u, (u16)b);
        pp_st_u16(0x801170F4u, 0);
        return 1;
    }
}

PPRet pp_thunk_code_bits_begin(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_code_bits_begin(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_code_bits_begin = { "code_bits_begin", 0x800DC628u, "ii", 'i', 32, pp_thunk_code_bits_begin, 'g' };
