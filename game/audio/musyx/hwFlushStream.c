/*
 * hwFlushStream — MusyX hardware layer: writes back the data cache for a
 * stream buffer.
 *
 * The original calls osWritebackDCache() on `buffer` for `samples` 16-bit
 * samples (samples * 2 bytes); native memory has no data cache, so nothing
 * is left to do.
 *
 * ROM: 0x80014C40 (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_hwFlushStream(void *buffer, u32 samples);

/* design decision "dcache: drop": the stream buffer is native memory, there is no data cache to write back */
void pp_hwFlushStream(void *buffer, u32 samples)
{
    (void)buffer;
    (void)samples;
}

PPRet pp_thunk_hwFlushStream(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwFlushStream(nat_map_host(a[0].v.i), a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hwFlushStream = { "hwFlushStream", 0x80014C40u, "ii", 'v', 32, pp_thunk_hwFlushStream, 'g' };
