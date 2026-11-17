/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : pad_stick_scale
 *   ROM addr : 0x800C9590   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: input
 *   source   : SFRush2049-decomp/src/blob/groups/controller_poll/group.c (byte-matched; lock src/blob/groups/controller_poll/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/input/pad_stick_scale.c (see docs/058). */
#include "pp_rt.h"

f32 pp_pad_stick_scale(f32 range, f32 calib, s32 raw);

/* pad_stick_scale @ 0x800C9590: mechanically ported by port.py */
f32 pp_pad_stick_scale(f32 range, f32 calib, s32 raw)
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

PPRet pp_thunk_pad_stick_scale(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_pad_stick_scale(a[0].v.f, a[1].v.f, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_pad_stick_scale = { "pad_stick_scale", 0x800C9590u, "ffi", 'f', 32, pp_thunk_pad_stick_scale, 'g' };
