/*
 * hw_dma_init — MusyX hardware layer: sets up the PI DMA request list and
 * the caches behind it.
 *
 * Works out how many requests a frame can need from the voice count, the
 * rate and the frame length (the 0x80038290 flag changes the frame length),
 * allocates the 12-byte request records (twice that count), creates the DMA
 * completion queue (0x800382B0) and clears the busy flag (0x800382CC). Then
 * initialises the codebook cache with one node per request and the sample
 * cache from a per-mode line count times the voice count.
 *
 * ROM: 0x800114C0 (904 bytes)
 * dc-direct: 0x8010FC80=memory/resource_alloc_init.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_os.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hw_codebook_cache_init(s32 count);
void pp_hw_sample_cache_init(u16 count);

void pp_hw_dma_init(u16 count, u32 frequency, u8 mode);

OSMesgQueue hw_dma_queue;
static OSMesg hw_dma_done[1];

void pp_hw_dma_init(u16 count, u32 frequency, u8 mode)
{
    u32 size;
    if (hw.ai_ring_24 == 0) {
        hw.dma_slot_count = (u16)(count * (pp_f2i_u16((((f32)frequency / 5.0e1f) * unk_8002D8C0) / 192.0f) + 1));
    } else {
        hw.dma_slot_count = (u16)(count * (pp_f2i_u16((((f32)frequency / 25.0f) * unk_8002D8C4) / 192.0f) + 1));
    }
    size = 784; /* the original clamps to at least 192 here, which 784 never needs */
    size = pp_f2i_u32((f32)(hw.dma_slot_count * size) * unk_8002D8C8);
    size = (((size + 63) >> 6) * 40 + 15) & 65520;
    unk_800382AC = size;
    recs = nat_map_host(mx_alloc((u32)(hw.dma_slot_count * 2) * 12u, 0));
    osCreateMesgQueue(&hw_dma_queue, hw_dma_done, 1);
    hw.dma_busy = 0;
    pp_hw_codebook_cache_init((s32)hw.dma_slot_count);
    MX_CHECK(mode, arr_8002C5D0);
    pp_hw_sample_cache_init((u16)(arr_8002C5D0[mode] * count));
}

PPRet pp_thunk_hw_dma_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_dma_init((u16)a[0].v.i, a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_hw_dma_init = { "hw_dma_init", 0x800114C0u, "iii", 'v', 32, pp_thunk_hw_dma_init, 'g' };
