/*
 * stream_buffers_flush — MusyX: prepares every streaming voice's buffer for
 * the audio task.
 *
 * For each voice in streaming mode (mode 1) calls hw_stream_loop_pad on
 * its sample buffer, which copies the first samples past the end and writes
 * them back.
 *
 * ROM: 0x8001C508 (120 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"
#include "native/array_bounds.h"


void stream_buffers_flush(void)
{
    s32 i;
    assert(snd_voice_config.voice_count <= MX_COUNT(stream_slots));
    for (i = 0; i < snd_voice_config.voice_count; i++) {
        if (ARRAY_AT(stream_slots, i).mode == 1) {
            hw_stream_loop_pad(ARRAY_AT(stream_slots, i).buffer, ARRAY_AT(stream_slots, i).samples);
        }
    }
}
