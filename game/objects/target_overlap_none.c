/*
 * target_overlap_none — overlap test that never overlaps.
 *
 * The shape test of object kind 3: takes the four shape-test arguments, ignores them and returns 0.
 *
 * ROM: 0x8010C7CC (40 bytes)
 */
#include "pp_rt.h"

s32 pp_target_overlap_none(s32 first, s32 second, s32 third, s32 flag);

s32 pp_target_overlap_none(s32 first, s32 second, s32 third, s32 flag)
{
    (void)first;
    (void)second;
    (void)third;
    (void)flag;
    return 0;
}
