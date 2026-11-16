/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DC57C
 *   ROM addr : 0x800DC57C   size: 172 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DC57C.c (byte-matched; lock src/blob/func_800DC57C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DC57C.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800DC57C(u32 arg0, u32 arg1);

/* func_800DC57C @ 0x800DC57C: mechanically ported by port.py */
s32 pp_func_800DC57C(u32 arg0, u32 arg1)
{
    {
        u16 i;
        if ((arg1 > ((u32)(32))))
            {
                return 0;
            }
        if ((((u32)(pp_ld_u16(0x801170ECu))) < (((u32)(pp_ld_u16(0x801170F4u))) + arg1)))
            {
                return 0;
            }
        pp_st_s32(arg0, 0);
        for ((i = (u16)(((u16)(0)))); (((u32)(i)) < arg1); ((i++), ({ u32 _t1 = 0x801170F4u; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; })))
            {
                ({ u32 _t2 = arg0; pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) | (s32)((((((((s32)(pp_ld_u8((0x8012E618u + (u32)((((s32)(pp_ld_u16(0x801170F4u))) >> 3)) * 1u)))) >> ((((((s32)(pp_ld_u16(0x801170F4u))) & 7))) & 31))) & 1)) << ((((s32)(i))) & 31))))); });
            }
        return 1;
    }
}

PPRet pp_thunk_func_800DC57C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800DC57C((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800DC57C = { "func_800DC57C", 0x800DC57Cu, "ii", 'i', 32, pp_thunk_func_800DC57C, 'g' };
