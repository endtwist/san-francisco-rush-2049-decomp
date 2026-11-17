/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : target_overlap_none
 *   ROM addr : 0x8010C7CC   size: 40 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8010C7CC.c (byte-matched; lock src/blob/func_8010C7CC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/target_overlap_none.c (see docs/058). */
#include "pp_rt.h"

s32 pp_target_overlap_none(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

/* target_overlap_none @ 0x8010C7CC: mechanically ported by port.py */
s32 pp_target_overlap_none(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
{
    {
        return 0;
    }
}

PPRet pp_thunk_target_overlap_none(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_target_overlap_none((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_target_overlap_none = { "target_overlap_none", 0x8010C7CCu, "iiii", 'i', 32, pp_thunk_target_overlap_none, 'g' };
