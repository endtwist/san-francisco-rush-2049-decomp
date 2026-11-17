/*
 * streamHandle — MusyX: services the streaming sample buffers once per
 * frame.
 *
 * Each voice has a 24-byte stream record at 0x8004FA50. For every voice in
 * streaming mode (mode 1) it reads the play position with hwGetPos(). If the
 * position has moved, the stream's callback is called for the part of the
 * ring buffer that was played since the last call (in two pieces when the
 * position wrapped), to refill it, and if the callback returns non-zero that
 * part is written back from the data cache with hwFlushStream(). The new
 * position is then stored.
 *
 * ROM: 0x8001C3CC (316 bytes)
 */
#include "pp_rt.h"

void pp_streamHandle(void);

void pp_streamHandle(void)
{
    {
        s32 i;
        u32 position;
        for (i = 0; i < pp_ld_u8(0x8004FA18u); i++)
            {
                if (pp_ld_u8(0x8004FA50u + (u32)i * 24u + 0 /*SampleBuffer.mode*/) == 1)
                    {
                        position = pp_call_i(0x80014C18u, "i", "hwGetPos", 1, pp_ai((u32)i));
                        if (position != pp_ld_u32(0x8004FA50u + (u32)i * 24u + 16 /*SampleBuffer.position*/))
                            {
                                if (position > pp_ld_u32(0x8004FA50u + (u32)i * 24u + 16 /*SampleBuffer.position*/))
                                    {
                                        if ((s32)pp_call_i(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 4 /*SampleBuffer.callback*/), "iiiii", "indirect", 5, pp_ai(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 8 /*SampleBuffer.buffer*/) + pp_ld_u32(0x8004FA50u + (u32)i * 24u + 16 /*SampleBuffer.position*/) * 2u), pp_ai(position - pp_ld_u32(0x8004FA50u + (u32)i * 24u + 16 /*SampleBuffer.position*/)), pp_ai(0), pp_ai(0), pp_ai(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 20 /*SampleBuffer.context*/))))
                                            {
                                                pp_call_v(0x80014C40u, "ii", "hwFlushStream", 2, pp_ai(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 8 /*SampleBuffer.buffer*/) + pp_ld_u32(0x8004FA50u + (u32)i * 24u + 16 /*SampleBuffer.position*/) * 2u), pp_ai(position - pp_ld_u32(0x8004FA50u + (u32)i * 24u + 16 /*SampleBuffer.position*/)));
                                            }
                                    }
                                else
                                    {
                                        if ((s32)pp_call_i(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 4 /*SampleBuffer.callback*/), "iiiii", "indirect", 5, pp_ai(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 8 /*SampleBuffer.buffer*/) + pp_ld_u32(0x8004FA50u + (u32)i * 24u + 16 /*SampleBuffer.position*/) * 2u), pp_ai(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 12 /*SampleBuffer.samples*/) - pp_ld_u32(0x8004FA50u + (u32)i * 24u + 16 /*SampleBuffer.position*/)), pp_ai(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 8 /*SampleBuffer.buffer*/)), pp_ai(position), pp_ai(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 20 /*SampleBuffer.context*/))))
                                            {
                                                pp_call_v(0x80014C40u, "ii", "hwFlushStream", 2, pp_ai(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 8 /*SampleBuffer.buffer*/) + pp_ld_u32(0x8004FA50u + (u32)i * 24u + 16 /*SampleBuffer.position*/) * 2u), pp_ai(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 12 /*SampleBuffer.samples*/) - pp_ld_u32(0x8004FA50u + (u32)i * 24u + 16 /*SampleBuffer.position*/)));
                                                pp_call_v(0x80014C40u, "ii", "hwFlushStream", 2, pp_ai(pp_ld_u32(0x8004FA50u + (u32)i * 24u + 8 /*SampleBuffer.buffer*/)), pp_ai(position));
                                            }
                                    }
                            }
                        pp_st_u32(0x8004FA50u + (u32)i * 24u + 16 /*SampleBuffer.position*/, position);
                    }
            }
    }
}

PPRet pp_thunk_streamHandle(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_streamHandle();
    return r;
}
const PPPortInfo pp_info_streamHandle = { "streamHandle", 0x8001C3CCu, "", 'v', 32, pp_thunk_streamHandle, 'g' };
