/*
 * hw_dma_wait — MusyX hardware layer: waits for the PI request list to
 * finish.
 *
 * If the busy flag (hw.dma_busy) is set, blocks on the completion queue
 * (hw_dma_queue), clears the flag and yields the thread.
 *
 * ROM: 0x80011CD8 (76 bytes)
 */
#include "pp_rt.h"
#include "musyx_os.h"
#include "native/types.h"

void pp_hw_dma_wait(void);

void pp_hw_dma_wait(void)
{
    if (hw.dma_busy != 0) {
        osRecvMesg(&hw_dma_queue, NULL, OS_MESG_BLOCK);
        hw.dma_busy = 0;
        osYieldThread();
    }
}
