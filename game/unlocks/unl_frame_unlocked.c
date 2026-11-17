/*
 * unl_frame_unlocked — reads one player's "frame unlocked" flag.
 *
 * Returns the byte at 0x80150F40 + row * 6 + col (6 frames per player).
 *
 * ROM: 0x800F75B0 (32 bytes)
 */
#include "pp_rt.h"

s8 pp_unl_frame_unlocked(s32 row, s32 col);

s8 pp_unl_frame_unlocked(s32 row, s32 col)
{
    {
        return pp_ld_s8(0x80150F40u + (u32)row * 6u + (u32)col * 1u);
    }
}

PPRet pp_thunk_unl_frame_unlocked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_unl_frame_unlocked((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_unl_frame_unlocked = { "unl_frame_unlocked", 0x800F75B0u, "ii", 'i', 8, pp_thunk_unl_frame_unlocked, 'g' };
