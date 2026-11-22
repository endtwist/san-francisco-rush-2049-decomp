/*
 * snd_audio_frame — MusyX: the audio frame callback, run on the audio
 * thread.
 *
 * Enters the critical section, reads
 * how far the AI has played (the ring buffer index of the buffer playing)
 * and, if the engine is running, updates the 3D emitters (s3dHandle). Once
 * the first position has been recorded it waits for the previous DMA list,
 * resets it, ages the codebook cache and starts
 * a new frame. If the play position has moved it latches the voice positions
 * and builds subframes (hw_subframe_process, 192 frames each, at most the
 * number a frame holds) from the last built buffer up to the play position,
 * wrapping around the ring, starts the DMA list and counts the buffers down
 * in 0x80038362. It then flushes the stream buffers, switches to the other
 * frame command buffer, waits for the previous audio task, submits the new
 * one with pp_hw_task_submit_frame() and runs pp_streamHandle(). Finally it leaves
 * the critical section.
 *
 * ROM: 0x80013DEC (780 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hw_dma_list_reset(void);
void pp_hw_task_wait(void);
void pp_hw_task_submit_frame(void);
void pp_hw_dma_wait(void);
void pp_hw_dma_list_start(void);
void pp_hw_frame_begin(void);
void pp_hw_voice_positions_latch(void);
void pp_hwIRQEnterCritical(void);
void pp_hwIRQLeaveCritical(void);
void pp_streamHandle(void);
void pp_stream_buffers_flush(void);
void pp_s3dHandle(void);
s32 pp_hw_subframe_process(u16 index, u16 count);

void pp_snd_audio_frame(void);

/* snd_audio_frame @ 0x80013DEC. The two optional hooks of the hw block (hw.pre_frame_hook, hw.frame_hook) are written only with 0, so
 * their calls are gone; hw.last_built_index is the ring index built up to, hw.ai_playing_index / hw.ai_ring_24 the AI position, hw.ai_buffer_count the ring
 * size, hw.sfd_block_count the subframes one frame holds, hw.frame_callback_drain the buffers still to play. */
void pp_snd_audio_frame(void)
{
    u16 index;
    u16 offset;
    u16 count;
    u16 target;
    u32 mask;
    pp_hwIRQEnterCritical();
    mask = __osDisableInt();
    if (hw.ai_playing_index == 0)
        target = (u16)(hw.ai_buffer_count - 1);
    else
        target = (u16)(hw.ai_playing_index - 1);
    __osRestoreInt(mask);
    if (snd_engine.initialized != 0)
        pp_s3dHandle();
    if (hw.last_built_index != 65535) {
        pp_hw_dma_wait();
        pp_hw_dma_list_reset();
        hw_codebook_cache_age();
        pp_hw_frame_begin();
        if (target != hw.last_built_index) {
            pp_hw_voice_positions_latch();
            offset = 0;
            count = 0;
            if (hw.last_built_index < target) {
                for (index = hw.last_built_index; index < target && count < hw.sfd_block_count; ) {
                    pp_hw_subframe_process(index++, offset);
                    offset = (u16)(offset + 192);
                    count++;
                }
            } else {
                for (index = hw.last_built_index; index < hw.ai_buffer_count && count < hw.sfd_block_count; ) {
                    pp_hw_subframe_process(index++, offset);
                    offset = (u16)(offset + 192);
                    count++;
                }
                for (index = 0; index < target && count < hw.sfd_block_count; ) {
                    pp_hw_subframe_process(index++, offset);
                    offset = (u16)(offset + 192);
                    count++;
                }
            }
            pp_hw_dma_list_start();
            hw.frame_callback_drain = (s16)(hw.frame_callback_drain - count);
            hw.last_built_index = index;
        }
        pp_stream_buffers_flush();
        index = (u16)(hw.sfd_buffer_index ^ 1);
        hw.sfd_used_ptr = index == 0 ? &hw.sfd_used0 : &hw.sfd_used1;
        hw.sfd_current = (AudioBlock *)nat_obj_at(NAT_SID_AudioBlock, index == 0 ? hw.sfd_buffer0 : hw.sfd_buffer1);
        pp_hw_task_wait();
        pp_hw_task_submit_frame();
        hw.sfd_buffer_index = (u8)(hw.sfd_buffer_index ^ 1);
        if (snd_engine.initialized != 0)
            pp_streamHandle();
    } else {
        hw.last_built_index = target;
    }
    pp_hwIRQLeaveCritical();
}

PPRet pp_thunk_snd_audio_frame(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_audio_frame();
    return r;
}
const PPPortInfo pp_info_snd_audio_frame = { "snd_audio_frame", 0x80013DECu, "", 'v', 32, pp_thunk_snd_audio_frame, 'g' };
