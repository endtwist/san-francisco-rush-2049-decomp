/*
 * code_bits_checksum — checksum of the circuit-code bit stream.
 *
 * Returns 0 when the stream's width field (0x801170F0) is 0. Otherwise it
 * visits each of the 0x801170EC bits of the buffer at 0x8012E618; for every
 * set bit it takes the bit's weight within its byte (1 << (i & 7)),
 * shifts it right by the width until it is below 1 << width, and adds the
 * result to the sum.
 *
 * ROM: 0x800DC120 (140 bytes)
 */
#include "pp_rt.h"
#include "state.h"

s32 pp_code_bits_checksum(void);

s32 pp_code_bits_checksum(void)
{
    {
        u32 bit;
        u32 i;
        s32 sum;
        if (LD(code_bits.check_bits) == 0)
            {
                return 0;
            }
        i = 0;
        sum = 0;
        while (i < LD(code_bits.data_bits))
            {
                bit = (u32)(pp_ld_u8(0x8012E618u + (i >> 3) * 1u) & (1 << (i & 7 & 31)));
                i++;
                while (bit >= (u32)(1 << (LD(code_bits.check_bits) & 31)))
                    {
                        bit = bit >> (LD(code_bits.check_bits) & 31);
                    }
                sum = (s32)((u32)sum + bit);
            }
        return sum;
    }
}

PPRet pp_thunk_code_bits_checksum(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_code_bits_checksum();
    return r;
}
const PPPortInfo pp_info_code_bits_checksum = { "code_bits_checksum", 0x800DC120u, "", 'i', 32, pp_thunk_code_bits_checksum, 'g' };
