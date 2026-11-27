/*
 * hw_dma_init — MusyX hardware layer: sets up the PI DMA request list and
 * the caches behind it.
 *
 * Works out how many requests a frame can need from the voice count, the
 * rate and the frame length (the hw.ai_ring_24 flag changes the frame length),
 * allocates the PI request records (twice that count), creates the DMA
 * completion queue (hw_dma_queue) and clears the busy flag (hw.dma_busy). Then
 * initialises the codebook cache with one node per request and the sample
 * cache from a per-mode line count times the voice count.
 *
 * ROM: 0x800114C0 (904 bytes)
 * The allocation is resource_alloc_init (the service hook: musyx_hooks.h).
 */
#include <string.h>
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "musyx.h"
void nat_queue_zero(struct OSMesgQueue *mq);   /* native/nat_platform.c: a reset's record to zero */


OSMesgQueue hw_dma_queue;
static OSMesg hw_dma_done[1];
/* the entry's .bss clear on a reset (boot/boot_spine.c bsp_entry): the completion queue (original's 0x800382B0) and its slot (0x800382C8) to zero */
void hw_dma_bss_clear(void)
{
    nat_queue_zero(&hw_dma_queue);
    memset(hw_dma_done, 0, sizeof hw_dma_done);
}

void hw_dma_init(u16 count, u32 frequency, u8 mode)
{
    u32 size;
    if (hw.ai_ring_24 == 0) {
        hw.dma_slot_count = (u16)(count * (pp_f2i_u16((((f32)frequency / 5.0e1f) * dma_scale_50hz) / 192.0f) + 1));
    } else {
        hw.dma_slot_count = (u16)(count * (pp_f2i_u16((((f32)frequency / 25.0f) * dma_scale_25hz) / 192.0f) + 1));
    }
    size = 784; /* the original clamps to at least 192 here, which 784 never needs */
    size = pp_f2i_u32((f32)(hw.dma_slot_count * size) * dma_size_scale);
    size = (((size + 63) >> 6) * 40 + 15) & 65520;
    dma_work_size = size;
    pi_requests = MX_ALLOC_RECORDS(PiRequest, hw.dma_slot_count * 2, 12u);   /* the request list: the records of its heap block (the root pi_requests names it) */
    osCreateMesgQueue(&hw_dma_queue, hw_dma_done, 1);
    hw.dma_busy = 0;
    hw_codebook_cache_init((s32)hw.dma_slot_count);
    MX_CHECK(mode, sample_cache_lines_per_voice);
    hw_sample_cache_init((u16)(sample_cache_lines_per_voice[mode] * count));
}
