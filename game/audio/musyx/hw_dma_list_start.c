/*
 * hw_dma_list_start — MusyX hardware layer: runs the queued PI requests.
 *
 * If the list has any requests, sets the busy flag (hw.dma_busy) and hands
 * the list, its count and the completion queue (hw_dma_queue) to the DMA
 * callback (dma_list_start, via musyx_hooks.h).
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
