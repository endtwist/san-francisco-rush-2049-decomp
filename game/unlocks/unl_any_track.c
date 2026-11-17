/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : unl_any_track
 *   ROM addr : 0x800F7644   size: 88 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F7644.c (byte-matched; lock src/blob/func_800F7644.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/unlocks/unl_any_track.c (see docs/058). */
#include "pp_rt.h"

s32 pp_unl_any_track(s32 idx);

/* unl_any_track @ 0x800F7644: mechanically ported by port.py */
s32 pp_unl_any_track(s32 idx)
{
    {
        s32 r = 0;
        s32 i;
        for (i = 0; i < pp_ld_s16(0x8014A108u); i++)
            {
                if (pp_ld_s8(0x80150DD8u + (u32)i * 19u + 0 /*.b*/ + (u32)idx * 1u))
                    r = 1;
            }
        return r;
    }
}

PPRet pp_thunk_unl_any_track(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_unl_any_track((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_unl_any_track = { "unl_any_track", 0x800F7644u, "i", 'i', 32, pp_thunk_unl_any_track, 'g' };
