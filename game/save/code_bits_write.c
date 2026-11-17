/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : code_bits_write
 *   ROM addr : 0x800DC1AC   size: 156 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DC1AC.c (byte-matched; lock src/blob/func_800DC1AC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/code_bits_write.c (see docs/058). */
#include "pp_rt.h"

s32 pp_code_bits_write(u32 value, u32 nbits);

/* code_bits_write @ 0x800DC1AC: mechanically ported by port.py */
s32 pp_code_bits_write(u32 value, u32 nbits)
{
    {
        s32 i;
        if (nbits > 32)
            return 0;
        if (pp_ld_u16(0x801170ECu) < pp_ld_u16(0x801170F4u) + nbits)
            return 0;
        for (i = 0; (u32)i < nbits; ({ u32 _t1 = 0x801170F4u; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; }), value = value >> 1, i++)
            {
                ({ u32 _t2 = 0x8012E618u + (u32)(pp_ld_u16(0x801170F4u) >> 3) * 1u; pp_st_u8(_t2, (u8)(pp_ld_u8(_t2) | ((value & 1) << (pp_ld_u16(0x801170F4u) & 7 & 31)))); });
            }
        return 1;
    }
}

PPRet pp_thunk_code_bits_write(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_code_bits_write(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_code_bits_write = { "code_bits_write", 0x800DC1ACu, "ii", 'i', 32, pp_thunk_code_bits_write, 'g' };
