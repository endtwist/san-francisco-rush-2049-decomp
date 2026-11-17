/*
 * tournament_trophy_award — finishes the code bit buffer with its checksum and writes it out as a text code.
 *
 * Despite its name it awards no trophy. It appends the checksum (code_bits_checksum) to
 * the end of the bit buffer at 0x8012E618, then reads the buffer five bits at a time and
 * writes one character per group to `out` through the character table whose pointer is at
 * 0x80116FE4, ending with a zero byte. It is the inverse of championship_standings.
 * The file holds a private copy of code_bits_checksum (ROM 0x800DC120).
 *
 * ROM: 0x800DC3F8 (388 bytes)  tournament_trophy_award
 * ROM: 0x800DC120 (140 bytes)  code_bits_checksum
 */
#include "pp_rt.h"

static s32 pp_code_bits_checksum(void);
void pp_tournament_trophy_award(u32 out);

static /* code_bits_checksum @ 0x800DC120 */
s32 pp_code_bits_checksum(void)
{
    {
        u32 bit;
        u32 i;
        s32 sum;
        if (pp_ld_u16(0x801170F0u) == 0)
            {
                return 0;
            }
        i = 0;
        sum = 0;
        while (i < pp_ld_u16(0x801170ECu))
            {
                bit = (u32)(pp_ld_u8(0x8012E618u + (i >> 3) * 1u) & (1 << (i & 7 & 31)));
                i++;
                while (bit >= (u32)(1 << (pp_ld_u16(0x801170F0u) & 31)))
                    {
                        bit = bit >> (pp_ld_u16(0x801170F0u) & 31);
                    }
                sum = (s32)((u32)sum + bit);
            }
        return sum;
    }
}

/* tournament_trophy_award @ 0x800DC3F8 */
void pp_tournament_trophy_award(u32 out)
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
        i = pp_ld_u16(0x801170ECu);
        for (j = 0; j < pp_ld_u16(0x801170F0u); j++, i++, sum = sum >> 1)
            {
                p = 0x8012E618u + (u32)(i >> 3) * 1u;
                b = i & 7;
                pp_st_u8(p, (u8)(pp_ld_u8(p) & ~(1 << (b & 31))));
                pp_st_u8(p, (u8)(pp_ld_u8(p) | ((sum & 1) << (b & 31))));
            }
        total = (u16)(pp_ld_u16(0x801170ECu) + pp_ld_u16(0x801170F0u));
        n = 0;
        i = 0;
        k = 0;
        acc = 0;
        for (; i < total; i++)
            {
                acc = (u8)(acc | (((pp_ld_u8(0x8012E618u + (u32)(i >> 3) * 1u) >> (i & 7 & 31)) & 1) << (k & 31)));
                if (k == 4)
                    {
                        pp_st_u8(out + n++ * 1u, pp_ld_u8(pp_ld_u32(0x80116FE4u) + acc * 1u));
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
                pp_st_u8(out + n++ * 1u, pp_ld_u8(pp_ld_u32(0x80116FE4u) + acc * 1u));
            }
        pp_st_u8(out + n * 1u, 0);
    }
}

PPRet pp_thunk_tournament_trophy_award(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tournament_trophy_award(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_tournament_trophy_award = { "tournament_trophy_award", 0x800DC3F8u, "i", 'v', 32, pp_thunk_tournament_trophy_award, 'g' };
