/*
 * hw_stream_loop_pad — MusyX hardware layer: pads a stream buffer for
 * looping.
 *
 * Copies the first 4 samples of `buffer` to just past its end (`samples`
 * 16-bit samples long) so the sample interpolation can read across the loop
 * point, and writes those 8 bytes back with osWritebackDCache().
 *
 * ROM: 0x80014C60 (76 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"
#include "rom_calls.h"
#include <stdlib.h>

void pp_hw_stream_loop_pad(s16 *buffer, u32 samples);

/* design decision "dcache: drop": the 8 bytes written past the end need no data cache write back in native memory */
void pp_hw_stream_loop_pad(s16 *buffer, u32 samples)
{
    s16 *destination = buffer + samples;
    s32 i;
    for (i = 0; i < 4; i++)
        destination[i] = buffer[i];
}

PPRet pp_thunk_hw_stream_loop_pad(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        /* the stream buffer is a run of the state image: view the samples the function can touch (the buffer, its 4 padding samples and
         * 4 samples past them, so that a write beyond the padding shows) and write the view back */
        u32 samples = a[1].v.i, n = samples + 8u;
        u8 *bytes = (u8 *)calloc((size_t)n * 2u, 1);
        s16 *view = (s16 *)calloc(n, sizeof(s16));
        u32 k;
        nat_bytes_in(bytes, a[0].v.i, n * 2u);
        for (k = 0; k < n; k++)
            view[k] = (s16)(((u16)bytes[2 * k] << 8) | bytes[2 * k + 1]);
        pp_hw_stream_loop_pad(view, samples);
        for (k = 0; k < n; k++) {
            bytes[2 * k] = (u8)((u16)view[k] >> 8);
            bytes[2 * k + 1] = (u8)view[k];
        }
        nat_bytes_out(bytes, a[0].v.i, n * 2u);
        free(view);
        free(bytes);
        /* the write back the original makes is the host's cache operation: the harness keeps it in the call log, the game code does not make it */
        rom_osWritebackDCache(a[0].v.i + samples * 2u, 8);
    }
    return r;
}
const PPPortInfo pp_info_hw_stream_loop_pad = { "hw_stream_loop_pad", 0x80014C60u, "ii", 'v', 32, pp_thunk_hw_stream_loop_pad, 'g' };
