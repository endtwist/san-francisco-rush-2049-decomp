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
#include "rom_calls.h"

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
        hwIRQEnterCritical();
        mask = __osDisableInt();
        if (pp_ld_u8(0x80038288u) == 0)
            {
                target = (u16)(pp_ld_u16(0x80038292u) - 1);
            }
        else
            {
                target = (u16)(pp_ld_u8(0x80038288u) - 1);
            }
        __osRestoreInt(mask);
        if (pp_ld_u8(0x8002C630u) != 0)
            {
                s3dHandle();
            }
        if (pp_ld_u16(0x80038360u) != 65535)
            {
                hw_dma_wait();
                hw_dma_list_reset();
                if (pp_ld_u32(0x80038020u) != 0)
                    {
                        pp_call_v(pp_ld_u32(0x80038020u), "", "indirect", 0);
                    }
                hw_codebook_cache_age();
                hw_frame_begin();
                if (target != pp_ld_u16(0x80038360u))
                    {
                        hw_voice_positions_latch();
                        offset = 0;
                        count = 0;
                        if (pp_ld_u16(0x80038360u) < target)
                            {
                                for (index = pp_ld_u16(0x80038360u); index < target && count < pp_ld_u16(0x800382CEu); )
                                    {
                                        hw_subframe_process(index++, offset);
                                        offset = (u16)(offset + 192);
                                        count++;
                                    }
                            }
                        else
                            {
                                for (index = pp_ld_u16(0x80038360u); index < pp_ld_u16(0x80038292u) && count < pp_ld_u16(0x800382CEu); )
                                    {
                                        hw_subframe_process(index++, offset);
                                        offset = (u16)(offset + 192);
                                        count++;
                                    }
                                for (index = 0; index < target && count < pp_ld_u16(0x800382CEu); )
                                    {
                                        hw_subframe_process(index++, offset);
                                        offset = (u16)(offset + 192);
                                        count++;
                                    }
                            }
                        hw_dma_list_start();
                        pp_st_s16(0x80038362u, (s16)(pp_ld_s16(0x80038362u) - count));
                        pp_st_u16(0x80038360u, index);
                    }
                stream_buffers_flush();
                index = (u16)(pp_ld_u8(0x8003829Eu) ^ 1);
                pp_st_u32(0x800382D4u, 0x800382E0u + index * 2u);
                pp_st_u32(0x800382D0u, pp_ld_u32(0x800382D8u + index * 4u));
                hw_task_wait();
                hw_task_submit_frame();
                pp_st_u8(0x8003829Eu, (u8)(pp_ld_u8(0x8003829Eu) ^ 1));
                if (pp_ld_u8(0x8002C630u) != 0)
                    {
                        streamHandle();
                    }
            }
        else
            {
                pp_st_u16(0x80038360u, target);
            }
        hwIRQLeaveCritical();
    }
}

PPRet pp_thunk_snd_audio_frame(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_audio_frame();
    return r;
}
const PPPortInfo pp_info_snd_audio_frame = { "snd_audio_frame", 0x80013DECu, "", 'v', 32, pp_thunk_snd_audio_frame, 'g' };
