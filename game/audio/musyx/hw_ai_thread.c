/*
 * hw_ai_thread — MusyX hardware layer: the audio interface (DAC) thread.
 *
 * Allocates a ring of 16 buffers of 768 bytes (24 if hw.ai_ring_24 is set,
 * halved when the rate is 22050 Hz or lower), clears it and queues the first
 * with osAiSetNextBuffer. It then loops on the AI event queue: event 1
 * queues the next ring buffer, event 255 ends the thread; events are ignored
 * while the pause flag hw.ai_paused is set.
 *
 * ROM: 0x80010A40 (552 bytes)
 *
 * dc-keep: 80038220-80038223
 * (the word of the event byte: its other three bytes have no member, and the queue callee of the seeds overwrites the whole word)
 * dc-direct: 0x8010FC80=memory/resource_alloc_init.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_queues.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_hw_ai_thread(void *argument);

/* The ring of AI buffers: hw.ai_buffer_count (16 or 24, halved at 22050 Hz or lower) buffers of 768 bytes in one allocation, ai_buffers[i].ptr
 * their addresses. The clear and the cache write-back of the ring stay calls (as the invalidate does in hw_codebook_cache_init): the platform
 * layer makes them no-ops. The message of the AI queue is the address of a byte, the event: 1 queue the next buffer, 255 end the thread. */
void pp_hw_ai_thread(void *argument)
{
    s32 i;
    u32 stop;
    OSMesg message = NULL;
    const u8 *event;
    (void)argument;
    if (hw.ai_ring_24 != 0) {
        hw.ai_buffer_count = 24;
    } else {
        hw.ai_buffer_count = 16;
    }
    if (hw.ai_sample_rate <= 22050) {
        hw.ai_buffer_count = (u16)(hw.ai_buffer_count >> 1);
    }
    MX_CHECK_COUNT(hw.ai_buffer_count, ai_buffers);
    ai_buffers[0].ptr = mx_alloc((u32)(hw.ai_buffer_count * 768), 128);
    for (i = 1; i < hw.ai_buffer_count; i++) {
        ai_buffers[i].ptr = ai_buffers[i - 1].ptr + 768 * 1u;
    }
    memset(nat_map_host(ai_buffers[0].ptr), 0, (size_t)(hw.ai_buffer_count * 768));
    osWritebackDCache(nat_map_host(ai_buffers[0].ptr), hw.ai_buffer_count * 768);
    hw.ai_playing_index = 0;
    osAiSetNextBuffer(nat_map_host(ai_buffers[0].ptr), 768);
    stop = 0;
    do {
        osRecvMesg(nat_queue(NAT_Q_AI_EVENT), &message, OS_MESG_BLOCK);
        if (hw.ai_paused == 0) {
            event = (const u8 *)message;
            switch ((s32)*event) {
            case 1:
                hw.ai_playing_index = (u8)pp_rem_s32(hw.ai_playing_index + 1, hw.ai_buffer_count);
                MX_CHECK(hw.ai_playing_index, ai_buffers);
                osAiSetNextBuffer(nat_map_host(ai_buffers[hw.ai_playing_index].ptr), 768);
                break;
            case 255:
                stop = 1;
                break;
            }
        }
    } while (stop == 0);
}

PPRet pp_thunk_hw_ai_thread(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_ai_thread(NULL);   /* the thread argument is 0 and unused */
    return r;
}
const PPPortInfo pp_info_hw_ai_thread = { "hw_ai_thread", 0x80010A40u, "i", 'v', 32, pp_thunk_hw_ai_thread, 'g' };
