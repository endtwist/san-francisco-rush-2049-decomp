/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80097468
 *   ROM addr : 0x80097468   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/groups/audio_heap/group.c (byte-matched; lock src/blob/groups/audio_heap/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80097468.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_80097468(u32 heap);

/* func_80097468 @ 0x80097468: mechanically ported by port.py */
u32 pp_func_80097468(u32 heap)
{
    {
        if ((heap != ((u32)(0))))
            {
                return heap;
            }
        return pp_ld_u32(0x801527C8u);
    }
}

PPRet pp_thunk_func_80097468(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_80097468((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80097468 = { "func_80097468", 0x80097468u, "i", 'i', 32, pp_thunk_func_80097468, 'g' };
