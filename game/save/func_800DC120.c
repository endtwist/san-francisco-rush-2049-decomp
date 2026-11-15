/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800DC120
 *   ROM addr : 0x800DC120   size: 140 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/championship_standings/group.c (byte-matched; lock src/blob/groups/championship_standings/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800DC120.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800DC120(void);

/* func_800DC120 @ 0x800DC120: mechanically ported by port.py */
s32 pp_func_800DC120(void)
{
    {
        u32 bit;
        u32 i;
        s32 sum;
        if ((((s32)(pp_ld_u16(0x801170F0u))) == 0))
            {
                return 0;
            }
        (i = (u32)(((u32)(0))));
        (sum = (s32)(0));
        while ((i < ((u32)(pp_ld_u16(0x801170ECu)))))
            {
                (bit = (u32)(((u32)((((s32)(pp_ld_u8((0x8012E618u + (u32)((i >> 3)) * 1u)))) & ((1 << ((((i & ((u32)(7))))) & 31))))))));
                (i++);
                while ((bit >= ((u32)(((1 << ((((s32)(pp_ld_u16(0x801170F0u)))) & 31)))))))
                    {
                        (bit = (u32)((u32)bit >> (((((s32)(pp_ld_u16(0x801170F0u)))) & 31))));
                    }
                (sum = (s32)((u32)sum + (u32)(bit)));
            }
        return sum;
    }
}

PPRet pp_thunk_func_800DC120(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800DC120();
    return r;
}
const PPPortInfo pp_info_func_800DC120 = { "func_800DC120", 0x800DC120u, "", 'i', 32, pp_thunk_func_800DC120, 'g' };
