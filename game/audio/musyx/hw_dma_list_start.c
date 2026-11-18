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
#include "state.h"

void pp_hw_dma_list_start(void);

void pp_hw_dma_list_start(void)
{
    {
        if (LD(nrec) != 0)
            {
                ST(g_hw.dma_busy, 1);
                pp_call_v(LD(g_hw.dma_request_fn), "iii", "indirect", 3, pp_ai(LD(g_recs)), pp_ai(LD(nrec)), pp_ai(0x800382B0u));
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
