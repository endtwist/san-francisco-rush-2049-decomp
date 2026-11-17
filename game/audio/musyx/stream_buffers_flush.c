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

void pp_stream_buffers_flush(void);

void pp_stream_buffers_flush(void)
{
    {
        s32 i;
        for (i = 0; i < pp_ld_u8(0x8004FA18u); i++)
            {
                if (pp_ld_u8(0x8004FA50u + (u32)i * 24u + 0 /*SampleBuffer.mode*/) == 1)
                    {
                        pp_call_v(0x80014C60u, "ii", "hw_stream_loop_pad", 2, pp_ai(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 8 /*SampleBuffer.buffer*/)), pp_ai(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 12 /*SampleBuffer.samples*/)));
                    }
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
