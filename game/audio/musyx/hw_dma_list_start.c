/*
 * hw_dma_list_start — MusyX hardware layer: runs the queued PI requests.
 *
 * If the list has any requests, sets the busy flag (0x800382CC) and hands
 * the list, its count and the completion queue (0x800382B0) to the DMA
 * callback at 0x80038010.
 *
 * ROM: 0x80011D24 (80 bytes)
 */
#include "pp_rt.h"

void pp_hw_dma_list_start(void);

void pp_hw_dma_list_start(void)
{
    {
        if (pp_ld_u16(0x80038028u) != 0)
            {
                pp_st_u8(0x800382CCu, 1);
                pp_call_v(pp_ld_u32(0x80038010u), "iii", "indirect", 3, pp_ai(pp_ld_u32(0x8003802Cu)), pp_ai(pp_ld_u16(0x80038028u)), pp_ai(0x800382B0u));
            }
    }
}

PPRet pp_thunk_hw_dma_list_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_dma_list_start();
    return r;
}
const PPPortInfo pp_info_hw_dma_list_start = { "hw_dma_list_start", 0x80011D24u, "", 'v', 32, pp_thunk_hw_dma_list_start, 'g' };
