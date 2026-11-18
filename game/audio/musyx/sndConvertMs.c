/*
 * sndConvertMs — MusyX: converts the millisecond time stored at `time` to
 * 24.8 fixed point in place (multiplies by 256).
 *
 * ROM: 0x8001E930 (16 bytes)
 */
#include "pp_rt.h"
#include "records.h"

void pp_sndConvertMs(u32 time);

void pp_sndConvertMs(u32 time)
{
    {
        STR(rec2_48, time, time, LDR(rec2_48, time, time) * 256u);
    }
}

PPRet pp_thunk_sndConvertMs(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndConvertMs(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sndConvertMs = { "sndConvertMs", 0x8001E930u, "i", 'v', 32, pp_thunk_sndConvertMs, 'g' };
