/*
 * code_string_encode — finishes the code bit buffer with its checksum and writes it out as a text code.
 *
 * Despite its name it awards no trophy. It appends the checksum (code_bits_checksum) to
 * the end of the bit buffer at 0x8012E618, then reads the buffer five bits at a time and
 * writes one character per group to `out` through the character table whose pointer is at
 * 0x80116FE4, ending with a zero byte. It is the inverse of code_string_decode.
 * The file holds a private copy of code_bits_checksum (ROM 0x800DC120).
 *
 * ROM: 0x800DC3F8 (388 bytes)  code_string_encode
 * ROM: 0x800DC120 (140 bytes)  code_bits_checksum
 */
#include "pp_rt.h"
#include "state.h"

static s32 pp_code_bits_checksum(void);
void pp_code_string_encode(u32 out);

static /* code_bits_checksum @ 0x800DC120 */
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

/* code_string_encode @ 0x800DC3F8 */
void pp_code_string_encode(u32 out)
{
    {
        u32 sum;
        u16 i;
        u16 j;
        u16 n;
        u16 total;
        u16 k;
        u8 acc;
        u32 p;
        s32 b;
        sum = (u32)pp_code_bits_checksum();
        i = LD(code_bits.data_bits);
        for (j = 0; j < LD(code_bits.check_bits); j++, i++, sum = sum >> 1)
            {
                p = 0x8012E618u + (u32)(i >> 3) * 1u;
                b = i & 7;
                pp_st_u8(p, (u8)(pp_ld_u8(p) & ~(1 << (b & 31))));
                pp_st_u8(p, (u8)(pp_ld_u8(p) | ((sum & 1) << (b & 31))));
            }
        total = (u16)(LD(code_bits.data_bits) + LD(code_bits.check_bits));
        n = 0;
        i = 0;
        k = 0;
        acc = 0;
        for (; i < total; i++)
            {
                acc = (u8)(acc | (((pp_ld_u8(0x8012E618u + (u32)(i >> 3) * 1u) >> (i & 7 & 31)) & 1) << (k & 31)));
                if (k == 4)
                    {
                        pp_st_u8(out + n++ * 1u, pp_ld_u8(LD(code_symbols.chars) + acc * 1u));
                        acc = 0;
                        k = 0;
                    }
                else
                    {
                        k++;
                    }
            }
        if (k != 0)
            {
                pp_st_u8(out + n++ * 1u, pp_ld_u8(LD(code_symbols.chars) + acc * 1u));
            }
        pp_st_u8(out + n * 1u, 0);
    }
}

PPRet pp_thunk_code_string_encode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_code_string_encode(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_code_string_encode = { "code_string_encode", 0x800DC3F8u, "i", 'v', 32, pp_thunk_code_string_encode, 'g' };
