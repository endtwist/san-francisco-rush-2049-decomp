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
#include "state.h"

s32 pp_code_bits_begin(u32 a, u32 b);

s32 pp_code_bits_begin(u32 a, u32 b)
{
    {
        s32 i;
        if (LD(code_bits.inverse_pending))
            {
                ST(code_bits.inverse_pending, 0);
                for (i = 0; i < 32; i++)
                    {
                        ST(code_symbols_inverse, pp_ld_u8(LD(code_symbols.chars) + (u32)i * 1u), index, (u8)i);
                    }
            }
        ST(code_bits.byte_count, (u16)((a + b + 7) >> 3));
        if (LD(code_bits.byte_count) > 32)
            return 0;
        if (b > 32)
            return 0;
        for (i = 0; i < LD(code_bits.byte_count); i++)
            {
                pp_st_u8(0x8012E618u + (u32)i * 1u, 0);
            }
        ST(code_bits.data_bits, (u16)a);
        ST(code_bits.check_bits, (u16)b);
        ST(code_bits.cursor, 0);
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
