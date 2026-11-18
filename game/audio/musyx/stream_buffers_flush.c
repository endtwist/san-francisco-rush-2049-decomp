/*
 * stream_buffers_flush — MusyX: prepares every streaming voice's buffer for
 * the audio task.
 *
 * For each voice in streaming mode (mode 1) calls hw_stream_loop_pad() on
 * its sample buffer, which copies the first samples past the end and writes
 * them back.
 *
 * ROM: 0x8001C508 (120 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_stream_buffers_flush(void);

void pp_stream_buffers_flush(void)
{
    s32 i;
    assert(snd_engine_8004FA18.voice_count <= MX_COUNT(arr_8004FA50));
    for (i = 0; i < snd_engine_8004FA18.voice_count; i++) {
        MX_CHECK(i, arr_8004FA50);
        if (arr_8004FA50[i].mode == 1) {
            hw_stream_loop_pad(arr_8004FA50[i].buffer, arr_8004FA50[i].samples);
        }
    }
}

PPRet pp_thunk_stream_buffers_flush(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_stream_buffers_flush();
    return r;
}
const PPPortInfo pp_info_stream_buffers_flush = { "stream_buffers_flush", 0x8001C508u, "", 'v', 32, pp_thunk_stream_buffers_flush, 'g' };
