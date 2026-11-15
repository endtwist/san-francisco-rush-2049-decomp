/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800AC660
 *   ROM addr : 0x800AC660   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_level_objects/group.c (byte-matched; lock src/blob/groups/frontier_level_objects/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800AC660.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800AC660(s16 id);

/* func_800AC660 @ 0x800AC660: mechanically ported by port.py */
u32 pp_func_800AC660(s16 id)
{
    {
        return ((u32)(pp_ld_s32(((0x8012E700u + (u32)(id) * 68u) + 0 /*Ent.flags*/))));
    }
}

PPRet pp_thunk_func_800AC660(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800AC660((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800AC660 = { "func_800AC660", 0x800AC660u, "i", 'i', 32, pp_thunk_func_800AC660, 'g' };
