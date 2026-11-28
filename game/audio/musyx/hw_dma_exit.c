/*
 * hw_dma_exit — MusyX hardware layer: shuts the DMA request list down.
 *
 * Waits until the busy flag (hw.dma_busy) is cleared by the audio thread
 * (pp_spin() lets the other threads run meanwhile), then frees the request
 * list through the free hook.
 *
 * ROM: 0x80011848 (76 bytes)
 * Native: the free hook is heap_free_locked_tail (musyx_hooks.h).
 */
#include <stdlib.h>
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/layout.h"
#include "musyx.h"



void hw_dma_exit(void)
{
    while (hw.dma_busy != 0) {
        pp_spin();   /* the audio thread clears the flag on its exit */
    }
    pi_requests = (PiRequest *)mx_free_records(pi_requests);   /* the original leaves the word naming the freed list */
}
