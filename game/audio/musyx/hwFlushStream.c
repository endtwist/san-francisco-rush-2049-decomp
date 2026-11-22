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

void pp_hwFlushStream(void *buffer, u32 samples);

/* design decision "dcache: drop": the stream buffer is native memory, there is no data cache to write back */
void pp_hwFlushStream(void *buffer, u32 samples)
{
    (void)buffer;
    (void)samples;
}
