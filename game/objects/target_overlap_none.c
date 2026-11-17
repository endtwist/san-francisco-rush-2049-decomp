/*
 * target_overlap_none — overlap test that never overlaps.
 *
 * Takes four arguments, ignores them and returns 0.
 *
 * ROM: 0x8010C7CC (40 bytes)
 */
#include "pp_rt.h"

s32 pp_target_overlap_none(s32 arg0, s32 arg1, s32 arg2, s32 arg3);

/* target_overlap_none @ 0x8010C7CC */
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
