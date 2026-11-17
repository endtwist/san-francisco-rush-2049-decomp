/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : code_bits_begin
 *   ROM addr : 0x800DC628   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DC628.c (byte-matched; lock src/blob/func_800DC628.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/code_bits_begin.c (see docs/058). */
#include "pp_rt.h"

s32 pp_code_bits_begin(u32 a, u32 b);

/* NOTE: static local D_801170F8 mapped to its address */

/* code_bits_begin @ 0x800DC628: mechanically ported by port.py */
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
