/*
 * s3d_clamp_7bit — MusyX 3D sound: limits a byte to 127.
 *
 * ROM: 0x8001CC9C (36 bytes)
 */
#include "pp_rt.h"

u8 pp_s3d_clamp_7bit(u8 value);

u8 pp_s3d_clamp_7bit(u8 value)
{
    {
        if (value > 127)
            return 127;
        return value;
    }
}

PPRet pp_thunk_s3d_clamp_7bit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_s3d_clamp_7bit((u8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_s3d_clamp_7bit = { "s3d_clamp_7bit", 0x8001CC9Cu, "i", 'i', 8, pp_thunk_s3d_clamp_7bit, 'g' };
