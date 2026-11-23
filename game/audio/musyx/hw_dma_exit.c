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
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "native/nat.h"

extern u32 hw_dma_block;                    /* hw_dma_init.c */

void pp_hw_dma_exit(void);

void pp_hw_dma_exit(void)
{
    while (hw.dma_busy != 0) {
        pp_spin();   /* the audio thread clears the flag on its exit */
    }
    mx_free_word(hw_dma_block);
    free(pi_requests);
    pi_requests = NULL;
}
