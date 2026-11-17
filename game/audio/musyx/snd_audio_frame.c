/*
 * snd_audio_frame — MusyX: the audio frame callback, run on the audio
 * thread.
 *
 * Runs the optional hook at 0x80038024, enters the critical section, reads
 * how far the AI has played (the ring buffer index of the buffer playing)
 * and, if the engine is running, updates the 3D emitters (s3dHandle). Once
 * the first position has been recorded it waits for the previous DMA list,
 * resets it, runs the hook at 0x80038020, ages the codebook cache and starts
 * a new frame. If the play position has moved it latches the voice positions
 * and builds subframes (hw_subframe_process, 192 frames each, at most the
 * number a frame holds) from the last built buffer up to the play position,
 * wrapping around the ring, starts the DMA list and counts the buffers down
 * in 0x80038362. It then flushes the stream buffers, switches to the other
 * frame command buffer, waits for the previous audio task, submits the new
 * one with hw_task_submit_frame() and runs streamHandle(). Finally it leaves
 * the critical section.
 *
 * ROM: 0x80013DEC (780 bytes)
 */
#include "pp_rt.h"

void pp_snd_audio_frame(void);

void pp_snd_audio_frame(void)
{
    {
        u16 index;
        u16 offset;
        u16 count;
        u16 target;
        u32 mask;
        if (pp_ld_u32(0x80038024u) != 0)
            {
                pp_call_v(pp_ld_u32(0x80038024u), "", "indirect", 0);
            }
        pp_call_v(0x80014624u, "", "hwIRQEnterCritical", 0);
        mask = pp_call_i(0x8000C4B0u, "", "__osDisableInt", 0);
        if (pp_ld_u8(0x80038288u) == 0)
            {
                target = (u16)(pp_ld_u16(0x80038292u) - 1);
            }
        else
            {
                target = (u16)(pp_ld_u8(0x80038288u) - 1);
            }
        pp_call_v(0x8000C520u, "i", "__osRestoreInt", 1, pp_ai(mask));
        if (pp_ld_u8(0x8002C630u) != 0)
            {
                pp_call_v(0x8001DDE0u, "", "s3dHandle", 0);
            }
        if (pp_ld_u16(0x80038360u) != 65535)
            {
                pp_call_v(0x80011CD8u, "", "hw_dma_wait", 0);
                pp_call_v(0x80011894u, "", "hw_dma_list_reset", 0);
                if (pp_ld_u32(0x80038020u) != 0)
                    {
                        pp_call_v(pp_ld_u32(0x80038020u), "", "indirect", 0);
                    }
                pp_call_v(0x80012200u, "", "hw_codebook_cache_age", 0);
                pp_call_v(0x80013964u, "", "hw_frame_begin", 0);
                if (target != pp_ld_u16(0x80038360u))
                    {
                        pp_call_v(0x80013C84u, "", "hw_voice_positions_latch", 0);
                        offset = 0;
                        count = 0;
                        if (pp_ld_u16(0x80038360u) < target)
                            {
                                for (index = pp_ld_u16(0x80038360u); index < target && count < pp_ld_u16(0x800382CEu); )
                                    {
                                        (s32)pp_call_i(0x80013D70u, "ii", "hw_subframe_process", 2, pp_ai(index++), pp_ai(offset));
                                        offset = (u16)(offset + 192);
                                        count++;
                                    }
                            }
                        else
                            {
                                for (index = pp_ld_u16(0x80038360u); index < pp_ld_u16(0x80038292u) && count < pp_ld_u16(0x800382CEu); )
                                    {
                                        (s32)pp_call_i(0x80013D70u, "ii", "hw_subframe_process", 2, pp_ai(index++), pp_ai(offset));
                                        offset = (u16)(offset + 192);
                                        count++;
                                    }
                                for (index = 0; index < target && count < pp_ld_u16(0x800382CEu); )
                                    {
                                        (s32)pp_call_i(0x80013D70u, "ii", "hw_subframe_process", 2, pp_ai(index++), pp_ai(offset));
                                        offset = (u16)(offset + 192);
                                        count++;
                                    }
                            }
                        pp_call_v(0x80011D24u, "", "hw_dma_list_start", 0);
                        pp_st_s16(0x80038362u, (s16)(pp_ld_s16(0x80038362u) - count));
                        pp_st_u16(0x80038360u, index);
                    }
                pp_call_v(0x8001C508u, "", "stream_buffers_flush", 0);
                index = (u16)(pp_ld_u8(0x8003829Eu) ^ 1);
                pp_st_u32(0x800382D4u, 0x800382E0u + index * 2u);
                pp_st_u32(0x800382D0u, pp_ld_u32(0x800382D8u + index * 4u));
                pp_call_v(0x800118C0u, "", "hw_task_wait", 0);
                pp_call_v(0x800119E0u, "", "hw_task_submit_frame", 0);
                pp_st_u8(0x8003829Eu, (u8)(pp_ld_u8(0x8003829Eu) ^ 1));
                if (pp_ld_u8(0x8002C630u) != 0)
                    {
                        pp_call_v(0x8001C3CCu, "", "streamHandle", 0);
                    }
            }
        else
            {
                pp_st_u16(0x80038360u, target);
            }
        pp_call_v(0x80014650u, "", "hwIRQLeaveCritical", 0);
    }
}

PPRet pp_thunk_snd_audio_frame(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_audio_frame();
    return r;
}
const PPPortInfo pp_info_snd_audio_frame = { "snd_audio_frame", 0x80013DECu, "", 'v', 32, pp_thunk_snd_audio_frame, 'g' };
