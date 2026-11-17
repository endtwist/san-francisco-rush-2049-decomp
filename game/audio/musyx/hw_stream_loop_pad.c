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

void pp_hw_stream_loop_pad(u32 buffer, u32 samples);

void pp_hw_stream_loop_pad(u32 buffer, u32 samples)
{
    {
        u32 destination;
        destination = buffer + samples * 2u;
        pp_st_s16(destination + 0 * 2u, pp_ld_s16(buffer + 0 * 2u));
        pp_st_s16(destination + 1 * 2u, pp_ld_s16(buffer + 1 * 2u));
        pp_st_s16(destination + 2 * 2u, pp_ld_s16(buffer + 2 * 2u));
        pp_st_s16(destination + 3 * 2u, pp_ld_s16(buffer + 3 * 2u));
        pp_call_v(0x80007CA0u, "ii", "osWritebackDCache", 2, pp_ai(destination), pp_ai(8));
    }
}

PPRet pp_thunk_hw_stream_loop_pad(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_stream_loop_pad(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_stream_loop_pad = { "hw_stream_loop_pad", 0x80014C60u, "ii", 'v', 32, pp_thunk_hw_stream_loop_pad, 'g' };
