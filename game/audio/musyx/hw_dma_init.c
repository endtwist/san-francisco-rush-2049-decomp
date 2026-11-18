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
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_hw_dma_init(u16 count, u32 frequency, u8 mode);

void pp_hw_dma_init(u16 count, u32 frequency, u8 mode)
{
    {
        if (LD(g_hw.ai_ring_24) == 0)
            {
                ST(g_hw.dma_slot_count, (u16)(count * (pp_f2i_u16((((f32)frequency / 5.0e1f) * pp_ld_f32(0x8002D8C0u)) / 192.0f) + 1)));
            }
        else
            {
                ST(g_hw.dma_slot_count, (u16)(count * (pp_f2i_u16((((f32)frequency / 25.0f) * pp_ld_f32(0x8002D8C4u)) / 192.0f) + 1)));
            }
        pp_st_u32(0x800382ACu, 784);
        if (pp_ld_u32(0x800382ACu) < 192)
            {
                pp_st_u32(0x800382ACu, 192);
            }
        pp_st_u32(0x800382ACu, pp_f2i_u32((f32)(LD(g_hw.dma_slot_count) * pp_ld_u32(0x800382ACu)) * pp_ld_f32(0x8002D8C8u)));
        pp_st_u32(0x800382ACu, (((pp_ld_u32(0x800382ACu) + 63) >> 6) * 40 + 15) & 65520);
        ST(g_recs, pp_call_i(LD(g_hw.alloc_fn), "ii", "indirect", 2, pp_ai((u32)(LD(g_hw.dma_slot_count) * 2) * 12u), pp_ai(0)));
        rom_osCreateMesgQueue(0x800382B0u, 0x800382C8u, 1);
        ST(g_hw.dma_busy, 0);
        hw_codebook_cache_init((s32)LD(g_hw.dma_slot_count));
        hw_sample_cache_init((u16)(pp_ld_u16(0x8002C5D0u + mode * 2u) * count));
    }
}

PPRet pp_thunk_hw_dma_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_dma_init((u16)a[0].v.i, a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_hw_dma_init = { "hw_dma_init", 0x800114C0u, "iii", 'v', 32, pp_thunk_hw_dma_init, 'g' };
