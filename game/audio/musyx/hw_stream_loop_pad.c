/*
 * hw_stream_loop_pad — MusyX hardware layer: pads a stream buffer for
 * looping.
 *
 * Copies the first 4 samples of `buffer` to just past its end (`samples`
 * 16-bit samples long) so the sample interpolation can read across the loop
 * point.
 *
 * ROM: 0x80014C60 (76 bytes)
 * Native: the stream buffer is a run of game memory the stream voice records name by address word (arr_8004FA50[].buffer), so the samples are
 * copied one at a time through nat_bytes_in / nat_bytes_out, in the order of the original loop (the ranges overlap for a buffer shorter than 4
 * samples). Design decision "dcache: drop": the 8 bytes written past the end need no data cache write back in native memory.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_view.h"

void pp_hw_stream_loop_pad(u32 buffer, u32 samples);

void pp_hw_stream_loop_pad(u32 buffer, u32 samples)
{
    u32 destination = buffer + samples * 2u;
    u32 i;
    u8 sample[2];

    for (i = 0; i < 4; i++) {
        nat_bytes_in(sample, buffer + i * 2u, 2);
        nat_bytes_out(sample, destination + i * 2u, 2);
    }
}
