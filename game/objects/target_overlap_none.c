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
