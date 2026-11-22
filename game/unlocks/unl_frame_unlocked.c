/*
 * unl_frame_unlocked — reads one player's "frame unlocked" flag.
 *
 * Returns the byte at 0x80150F40 + row * 6 + col (6 frames per player).
 *
 * ROM: 0x800F75B0 (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

s8 pp_unl_frame_unlocked(s32 row, s32 col);

s8 pp_unl_frame_unlocked(s32 row, s32 col)
{
    if ((u32)row >= 4 || (u32)col >= 6)
        return 0;
    return unlock_frames[row].frame[col];
}
