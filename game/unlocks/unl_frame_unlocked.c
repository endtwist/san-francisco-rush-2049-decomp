/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : unl_frame_unlocked
 *   ROM addr : 0x800F75B0   size: 32 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F75B0.c (byte-matched; lock src/blob/func_800F75B0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/unlocks/unl_frame_unlocked.c (see docs/058). */
#include "pp_rt.h"

s8 pp_unl_frame_unlocked(s32 row, s32 col);

/* unl_frame_unlocked @ 0x800F75B0: mechanically ported by port.py */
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
