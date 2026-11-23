/*
 * hw_dma_list_start — MusyX hardware layer: runs the queued PI requests.
 *
 * If the list has any requests, sets the busy flag (0x800382CC) and hands
 * the list, its count and the completion queue (0x800382B0) to the DMA
 * callback at 0x80038010.
 *
 * ROM: 0x80011D24 (80 bytes)
 * dc-direct: 0x8010FD1C=memory/dma_list_start.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_os.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"

void pp_hw_dma_list_start(void);

void pp_hw_dma_list_start(void)
{
    if (pi_request_count != 0) {
        hw.dma_busy = 1;
        pp_dma_list_start(pi_requests, (s32)pi_request_count, &hw_dma_queue);
    }
}

PPRet pp_thunk_hw_dma_list_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_dma_list_start();
    return r;
}
const PPPortInfo pp_info_hw_dma_list_start = { "hw_dma_list_start", 0x80011D24u, "", 'v', 32, pp_thunk_hw_dma_list_start, 'g' };
