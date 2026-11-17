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

void pp_hw_dma_init(u16 count, u32 frequency, u8 mode);

void pp_hw_dma_init(u16 count, u32 frequency, u8 mode)
{
    {
        if (pp_ld_u8(0x80038290u) == 0)
            {
                pp_st_u16(0x800382A8u, (u16)(count * (pp_f2i_u16((((f32)frequency / 5.0e1f) * pp_ld_f32(0x8002D8C0u)) / 192.0f) + 1)));
            }
        else
            {
                pp_st_u16(0x800382A8u, (u16)(count * (pp_f2i_u16((((f32)frequency / 25.0f) * pp_ld_f32(0x8002D8C4u)) / 192.0f) + 1)));
            }
        pp_st_u32(0x800382ACu, 784);
        if (pp_ld_u32(0x800382ACu) < 192)
            {
                pp_st_u32(0x800382ACu, 192);
            }
        pp_st_u32(0x800382ACu, pp_f2i_u32((f32)(pp_ld_u16(0x800382A8u) * pp_ld_u32(0x800382ACu)) * pp_ld_f32(0x8002D8C8u)));
        pp_st_u32(0x800382ACu, (((pp_ld_u32(0x800382ACu) + 63) >> 6) * 40 + 15) & 65520);
        pp_st_u32(0x8003802Cu, pp_call_i(pp_ld_u32(0x80038018u), "ii", "indirect", 2, pp_ai((u32)(pp_ld_u16(0x800382A8u) * 2) * 12u), pp_ai(0)));
        pp_call_v(0x80006A00u, "iii", "func_80006A00", 3, pp_ai(0x800382B0u), pp_ai(0x800382C8u), pp_ai(1));
        pp_st_u8(0x800382CCu, 0);
        pp_call_v(0x80011F60u, "i", "hw_codebook_cache_init", 1, pp_ai((u32)(s32)pp_ld_u16(0x800382A8u)));
        pp_call_v(0x800123A8u, "i", "hw_sample_cache_init", 1, pp_ai((u16)(pp_ld_u16(0x8002C5D0u + mode * 2u) * count)));
    }
}

PPRet pp_thunk_hw_dma_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_dma_init((u16)a[0].v.i, a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_hw_dma_init = { "hw_dma_init", 0x800114C0u, "iii", 'v', 32, pp_thunk_hw_dma_init, 'g' };
