/*
 * dma_list_next — starts the next request of the current DMA list.
 *
 * The list descriptor lives at 0x80153F10: byte +0 active flag, u16 +2 request
 * count, u16 +4 index of the next request, +8 pointer to the request array
 * (12-byte entries: size at +0, cartridge address at +4, RAM address at +8),
 * +12 completion queue. If requests remain, it advances the index and starts
 * a PI read (osPiStartDma, priority 1, message block 0x80161438) for that
 * entry, completing into the queue at 0x80153E68, and returns 1. When the list
 * is exhausted it returns 0 without starting anything.
 *
 * ROM: 0x8008ABE4 (144 bytes)
 */
#include "pp_rt.h"

s32 pp_dma_list_next(void);

/* dma_list_next @ 0x8008ABE4 */
s32 pp_dma_list_next(void)
{
    {
        if (pp_ld_u16(0x80153F10u + 4 /*.next*/) < pp_ld_u16(0x80153F10u + 2 /*.count*/))
            {
                pp_st_u16(0x80153F10u + 4 /*.next*/, (u16)(pp_ld_u16(0x80153F10u + 4 /*.next*/) + 1));
                (s32)pp_call_i(0x80008630u, "iiiiiii", "osPiStartDma", 7, pp_ai(0x80161438u), pp_ai(1), pp_ai(0), pp_ai(pp_ld_u32(pp_ld_u32(0x80153F10u + 8 /*.reqs*/) + (u32)(pp_ld_u16(0x80153F10u + 4 /*.next*/) - 1) * 12u + 4 /*.devAddr*/)), pp_ai(pp_ld_u32(pp_ld_u32(0x80153F10u + 8 /*.reqs*/) + (u32)(pp_ld_u16(0x80153F10u + 4 /*.next*/) - 1) * 12u + 8 /*.vAddr*/)), pp_ai(pp_ld_u32(pp_ld_u32(0x80153F10u + 8 /*.reqs*/) + (u32)(pp_ld_u16(0x80153F10u + 4 /*.next*/) - 1) * 12u + 0 /*.size*/)), pp_ai(0x80153E68u));
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_dma_list_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_dma_list_next();
    return r;
}
const PPPortInfo pp_info_dma_list_next = { "dma_list_next", 0x8008ABE4u, "", 'i', 32, pp_thunk_dma_list_next, 'g' };
