/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DC628
 *   ROM addr : 0x800DC628   size: 248 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800DC628.c (byte-matched; lock src/blob/func_800DC628.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DC628.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800DC628(u32 a, u32 b);

/* NOTE: static local D_801170F8 mapped to its address */

/* func_800DC628 @ 0x800DC628: mechanically ported by port.py */
s32 pp_func_800DC628(u32 a, u32 b)
{
    {
        s32 i;
        if (pp_ld_s32(0x801170F8u))
            {
                pp_st_s32(0x801170F8u, 0);
                for ((i = (s32)(0)); (i < 32); (i++))
                    {
                        pp_st_u8((0x80116FE8u + (u32)(pp_ld_u8((pp_ld_u32(0x80116FE4u) + (u32)(i) * 1u))) * 1u), ((u8)(i)));
                    }
            }
        pp_st_u16(0x801170E8u, ((u16)(((((a + b) + ((u32)(7)))) >> 3))));
        if ((((s32)(pp_ld_u16(0x801170E8u))) > 32))
            return 0;
        if ((b > ((u32)(32))))
            return 0;
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u16(0x801170E8u)))); (i++))
            {
                pp_st_u8((0x8012E618u + (u32)(i) * 1u), ((u8)(0)));
            }
        pp_st_u16(0x801170ECu, ((u16)(a)));
        pp_st_u16(0x801170F0u, ((u16)(b)));
        pp_st_u16(0x801170F4u, ((u16)(0)));
        return 1;
    }
}

PPRet pp_thunk_func_800DC628(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800DC628((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800DC628 = { "func_800DC628", 0x800DC628u, "ii", 'i', 32, pp_thunk_func_800DC628, 'g' };
