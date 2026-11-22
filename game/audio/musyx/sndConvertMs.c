/*
 * sndConvertMs — MusyX: converts the millisecond time stored at `time` to
 * 24.8 fixed point in place (multiplies by 256).
 *
 * ROM: 0x8001E930 (16 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"

void pp_sndConvertMs(u32 *time);

void pp_sndConvertMs(u32 *time)
{
    *time = *time * 256u;
}

PPRet pp_thunk_sndConvertMs(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 time = nt_rd32(a[0].v.i);
    pp_sndConvertMs(&time);
    nt_wr32(a[0].v.i, time);
    return r;
}
const PPPortInfo pp_info_sndConvertMs = { "sndConvertMs", 0x8001E930u, "i", 'v', 32, pp_thunk_sndConvertMs, 'g' };
