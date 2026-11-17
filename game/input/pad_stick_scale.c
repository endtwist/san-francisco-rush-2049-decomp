/*
 * pad_stick_scale — scales a raw stick reading to a range.
 *
 * Returns raw * range / calib clamped to -range..range.
 *
 * ROM: 0x800C9590 (76 bytes)
 */
#include "pp_rt.h"

f32 pp_pad_stick_scale(f32 range, f32 calib, s32 raw);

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
