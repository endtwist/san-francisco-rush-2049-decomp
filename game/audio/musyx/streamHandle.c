/*
 * streamHandle — MusyX: services the streaming sample buffers once per
 * frame.
 *
 * Each voice has a stream record (stream_slots). For every voice in
 * streaming mode (mode 1) it reads the play position with hwGetPos(). If the
 * position has moved, the stream's callback is called for the part of the
 * ring buffer that was played since the last call (in two pieces when the
 * position wrapped), to refill it, and if the callback returns non-zero that
 * part is written back from the data cache with hwFlushStream(). The new
 * position is then stored.
 *
 * Native: no record is ever in streaming mode (see below), so the callback and the flush of the original are not reachable.
 *
 * ROM: 0x8001C3CC (316 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"
#include "native/array_bounds.h"


void streamHandle(void)
{
    s32 i;
    assert(snd_voice_config.voice_count <= MX_COUNT(stream_slots));
    for (i = 0; i < snd_voice_config.voice_count; i++) {
        if (ARRAY_AT(stream_slots, i).mode == 1) {
            /* A stream record gets mode 1 only from the stream allocation of the library, which nothing in the game calls (streamInit
             * is the one writer of the mode and writes 0), so no record has a refill callback: the callback word has no target to call
             * and the refill / flush of the played part is not reached. The play position still follows the voice. */
            ARRAY_AT(stream_slots, i).position = hwGetPos(i);
        }
    }
}
