/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C9590
 *   ROM addr : 0x800C9590   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/groups/controller_poll/group.c (byte-matched; lock src/blob/groups/controller_poll/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/input/func_800C9590.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800C9590(f32 range, f32 calib, s32 raw);

/* func_800C9590 @ 0x800C9590: mechanically ported by port.py */
f32 pp_func_800C9590(f32 range, f32 calib, s32 raw)
{
    {
        f32 v;
        v = ((f32)raw * range) / calib;
        if (v < -range)
            {
                v = -range;
            }
        else
            if (range < v)
                {
                    v = range;
                }
        return v;
    }
}

PPRet pp_thunk_func_800C9590(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800C9590(a[0].v.f, a[1].v.f, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C9590 = { "func_800C9590", 0x800C9590u, "ffi", 'f', 32, pp_thunk_func_800C9590, 'g' };
