/*
 * s3d_clamp_14bit — MusyX 3D sound: limits a value to 0x3FFF.
 *
 * ROM: 0x8001CCC0 (28 bytes)
 */
#include "pp_rt.h"

u16 pp_s3d_clamp_14bit(u32 value);

u16 pp_s3d_clamp_14bit(u32 value)
{
    {
        if (value > 16383)
            {
                return 16383;
            }
        return (u16)value;
    }
}

PPRet pp_thunk_s3d_clamp_14bit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_s3d_clamp_14bit(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_s3d_clamp_14bit = { "s3d_clamp_14bit", 0x8001CCC0u, "i", 'i', 16, pp_thunk_s3d_clamp_14bit, 'g' };
