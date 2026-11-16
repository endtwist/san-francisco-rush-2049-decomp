/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80091BA8
 *   ROM addr : 0x80091BA8   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/entity_lookup/group.c (byte-matched; lock src/blob/groups/entity_lookup/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80091BA8.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_80091BA8(s32 h);

/* func_80091BA8 @ 0x80091BA8: mechanically ported by port.py */
u32 pp_func_80091BA8(s32 h)
{
    {
        if ((h == (-1)))
            {
                return ((u32)(0));
            }
        if ((pp_ld_s32(((pp_ld_u32(0x80110244u) + (u32)((h & pp_ld_s32(0x80146104u))) * 68u) + 12 /*Entity.id*/)) != h))
            {
                return ((u32)(0));
            }
        return (pp_ld_u32(0x80110244u) + (u32)((h & pp_ld_s32(0x80146104u))) * 68u);
    }
}

PPRet pp_thunk_func_80091BA8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_80091BA8((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80091BA8 = { "func_80091BA8", 0x80091BA8u, "i", 'i', 32, pp_thunk_func_80091BA8, 'g' };
