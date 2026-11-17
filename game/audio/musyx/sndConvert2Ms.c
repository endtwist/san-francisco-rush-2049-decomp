/*
 * sndConvert2Ms — MusyX: converts a 24.8 fixed-point time to milliseconds
 * (divides by 256).
 *
 * ROM: 0x8001E9A0 (16 bytes)
 */
#include "pp_rt.h"

u32 pp_sndConvert2Ms(u32 time);

u32 pp_sndConvert2Ms(u32 time)
{
    {
        return pp_div_u32(time, 256u);
    }
}

PPRet pp_thunk_sndConvert2Ms(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_sndConvert2Ms(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sndConvert2Ms = { "sndConvert2Ms", 0x8001E9A0u, "i", 'i', 32, pp_thunk_sndConvert2Ms, 'g' };
