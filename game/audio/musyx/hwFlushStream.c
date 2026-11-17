/*
 * hwFlushStream — MusyX hardware layer: writes back the data cache for a
 * stream buffer.
 *
 * Calls osWritebackDCache() on `buffer` for `samples` 16-bit samples
 * (samples * 2 bytes).
 *
 * ROM: 0x80014C40 (32 bytes)
 */
#include "pp_rt.h"

void pp_hwFlushStream(u32 buffer, u32 samples);

void pp_hwFlushStream(u32 buffer, u32 samples)
{
    {
        pp_call_v(0x80007CA0u, "ii", "osWritebackDCache", 2, pp_ai(buffer), pp_ai((u32)(s32)(samples * 2)));
    }
}

PPRet pp_thunk_hwFlushStream(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwFlushStream(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hwFlushStream = { "hwFlushStream", 0x80014C40u, "ii", 'v', 32, pp_thunk_hwFlushStream, 'g' };
