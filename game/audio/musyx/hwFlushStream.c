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
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_platform.h"

void pp_hwFlushStream(void *buffer, u32 samples);

/* the stream buffer is native memory: the data cache write-back of the original is osWritebackDCache of nat_platform.h (no host effect) */
void pp_hwFlushStream(void *buffer, u32 samples)
{
    osWritebackDCache(buffer, (s32)(samples * 2));
}

PPRet pp_thunk_hwFlushStream(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwFlushStream(nat_map_host(a[0].v.i), a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hwFlushStream = { "hwFlushStream", 0x80014C40u, "ii", 'v', 32, pp_thunk_hwFlushStream, 'g' };
