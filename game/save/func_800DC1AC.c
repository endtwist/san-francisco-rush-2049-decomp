/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DC1AC
 *   ROM addr : 0x800DC1AC   size: 156 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DC1AC.c (byte-matched; lock src/blob/func_800DC1AC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DC1AC.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800DC1AC(u32 value, u32 nbits);

/* func_800DC1AC @ 0x800DC1AC: mechanically ported by port.py */
s32 pp_func_800DC1AC(u32 value, u32 nbits)
{
    {
        s32 i;
        if ((nbits > ((u32)(32))))
            return 0;
        if ((((u32)(pp_ld_u16(0x801170ECu))) < (((u32)(pp_ld_u16(0x801170F4u))) + nbits)))
            return 0;
        for ((i = (s32)(0)); (((u32)(i)) < nbits); ((({ u32 _t1 = 0x801170F4u; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; }), (value = (u32)((u32)value >> (1)))), (i++)))
            {
                ({ u32 _t2 = (0x8012E618u + (u32)((((s32)(pp_ld_u16(0x801170F4u))) >> 3)) * 1u); pp_st_u8(_t2, (u8)((u32)pp_ld_u8(_t2) | (u32)((((value & ((u32)(1)))) << ((((((s32)(pp_ld_u16(0x801170F4u))) & 7))) & 31))))); });
            }
        return 1;
    }
}

PPRet pp_thunk_func_800DC1AC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800DC1AC((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800DC1AC = { "func_800DC1AC", 0x800DC1ACu, "ii", 'i', 32, pp_thunk_func_800DC1AC, 'g' };
