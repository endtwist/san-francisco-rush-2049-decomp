/*
 * code_string_decode — decodes an entered code string into the code bit buffer and checks its checksum.
 *
 * Despite its name it has nothing to do with standings. It clears the bit buffer
 * (0x8012E618, length 0x801170E8), then turns each character of `str` into 5 bits through
 * the table at 0x80116FE8 and appends them (code_bits_write); a character that is not in
 * the table, or a string longer than the buffer, returns 0. It then sums the data bits
 * folded to the checksum width (code_bits_checksum) and compares that with the checksum
 * bits stored at the end of the code; returns 1 when they match, otherwise 0. The file holds
 * private copies of code_bits_checksum (ROM 0x800DC120) and code_bits_write (0x800DC1AC).
 *
 * ROM: 0x800DC248 (432 bytes)  code_string_decode
 * ROM: 0x800DC120 (140 bytes)  code_bits_checksum
 * ROM: 0x800DC1AC (156 bytes)  code_bits_write
 */
#include "pp_rt.h"
#include "state.h"

s32 pp_code_string_decode(u32 str);
static s32 pp_code_bits_checksum(void);
static s32 pp_code_bits_write(u32 value, u32 nbits);

/* code_string_decode @ 0x800DC248 */
s32 pp_code_string_decode(u32 str)
{
    {
        u16 i;
        u8 c;
        s32 v;
        s32 sum;
        s32 got;
        u16 pos;
        for (i = 0; i < LD(code_bits.byte_count); i++)
            {
                pp_st_u8(0x8012E618u + i * 1u, 0);
            }
        ST(code_bits.cursor, 0);
        ({ u32 _t1 = 0x801170ECu; pp_st_u16(_t1, (u16)(pp_ld_u16(_t1) + LD(code_bits.check_bits))); });
        while ((c = pp_ld_u8(str)) != 0)
            {
                v = LD(code_symbols_inverse, c, index);
                str++;
                if (v == 255)
                    {
                        ({ u32 _t2 = 0x801170ECu; pp_st_u16(_t2, (u16)(pp_ld_u16(_t2) - LD(code_bits.check_bits))); });
                        return 0;
                    }
                if (!pp_code_bits_write((u32)v, 5))
                    {
                        ({ u32 _t3 = 0x801170ECu; pp_st_u16(_t3, (u16)(pp_ld_u16(_t3) - LD(code_bits.check_bits))); });
                        return 0;
                    }
            }
        ({ u32 _t4 = 0x801170ECu; pp_st_u16(_t4, (u16)(pp_ld_u16(_t4) - LD(code_bits.check_bits))); });
        i = 0;
        sum = pp_code_bits_checksum() & ((1 << (LD(code_bits.check_bits) & 31)) - 1);
        got = 0;
        pos = LD(code_bits.data_bits);
        for (i = 0; i < LD(code_bits.check_bits); i++, pos = (u16)(pos + 1))
            {
                got = got | (((pp_ld_u8(0x8012E618u + (u32)(pos >> 3) * 1u) >> (pos & 7 & 31)) & 1) << (i & 31));
            }
        if (sum != got)
            {
                return 0;
            }
        ST(code_bits.cursor, 0);
        return 1;
    }
}

PPRet pp_thunk_code_string_decode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_code_string_decode(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_code_string_decode = { "code_string_decode", 0x800DC248u, "i", 'i', 32, pp_thunk_code_string_decode, 'g' };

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

static /* code_bits_write @ 0x800DC1AC */
s32 pp_code_bits_write(u32 value, u32 nbits)
{
    {
        s32 i;
        if (nbits > 32)
            return 0;
        if (LD(code_bits.data_bits) < LD(code_bits.cursor) + nbits)
            return 0;
        for (i = 0; (u32)i < nbits; ({ u32 _t1 = 0x801170F4u; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; }), value = value >> 1, i++)
            {
                ({ u32 _t2 = 0x8012E618u + (u32)(LD(code_bits.cursor) >> 3) * 1u; pp_st_u8(_t2, (u8)(pp_ld_u8(_t2) | ((value & 1) << (LD(code_bits.cursor) & 7 & 31)))); });
            }
        return 1;
    }
}
