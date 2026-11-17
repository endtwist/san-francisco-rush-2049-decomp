/*
 * pak_present_get — returns byte 0 of a port's pak record.
 *
 * Reads the first byte of the 772-byte record for port arg0 at
 * 0x80144030, the flag pak_poll writes there at the end of each poll.
 *
 * ROM: 0x800A361C (36 bytes)
 */
#include "pp_rt.h"

s8 pp_pak_present_get(s32 arg0);

s8 pp_pak_present_get(s32 arg0)
{
    {
        return pp_ld_s8(0x80144030u + (u32)(arg0 * 772) * 1u);
    }
}

PPRet pp_thunk_pak_present_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_pak_present_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_present_get = { "pak_present_get", 0x800A361Cu, "i", 'i', 8, pp_thunk_pak_present_get, 'g' };
