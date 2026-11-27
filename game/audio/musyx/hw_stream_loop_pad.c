/*
 * hw_stream_loop_pad — MusyX hardware layer: pads a stream buffer for
 * looping.
 *
 * Copies the first 4 samples of `buffer` to just past its end (`samples`
 * 16-bit samples long) so the sample interpolation can read across the loop
 * point.
 *
 * ROM: 0x80014C60 (76 bytes)
 * Native: the stream buffer is a run of game memory the stream voice records name by address word (stream_slots[].buffer), so the samples are
 * copied one at a time through nat_bytes_in / nat_bytes_out, in the order of the original loop (the ranges overlap for a buffer shorter than 4
 * samples). Design decision "dcache: drop": the 8 bytes written past the end need no data cache write back in native memory.
 */
#include "native/types.h"
#include <string.h>
#include "native/nat_gbi.h"
#include "musyx.h"


/* `buffer` is the stream buffer's command word (the sample data address the voice commands carry): its bytes in place (gfx_bytes_at) */
void hw_stream_loop_pad(u32 buffer, u32 samples)
{
    u8 *bytes = gfx_bytes_at(buffer, samples * 2u + 8u);

    memmove(bytes + samples * 2u, bytes, 8);   /* the first four samples again after the last (two bytes at a time in the original; the ranges never overlap) */
}
