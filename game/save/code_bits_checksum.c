/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : code_bits_checksum
 *   ROM addr : 0x800DC120   size: 140 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/championship_standings/group.c (byte-matched; lock src/blob/groups/championship_standings/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/code_bits_checksum.c (see docs/058). */
#include "pp_rt.h"

s32 pp_code_bits_checksum(void);

/* code_bits_checksum @ 0x800DC120: mechanically ported by port.py */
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

PPRet pp_thunk_code_bits_checksum(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_code_bits_checksum();
    return r;
}
const PPPortInfo pp_info_code_bits_checksum = { "code_bits_checksum", 0x800DC120u, "", 'i', 32, pp_thunk_code_bits_checksum, 'g' };
