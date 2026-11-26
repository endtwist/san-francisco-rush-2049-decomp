/*
 * snd_set_hooks — MusyX: installs the host's service functions.
 *
 * Copies the table `callbacks` (eight function address words, snd_service_hooks of the data segment) to
 * snd_hook_0. The hardware layer calls them for: submitting the audio task
 * (snd_hook_0), waiting for it (04), registering and removing the frame
 * callback (08, 0C), running a DMA list (10), translating a sample address
 * (14), allocating memory (18) and freeing it (1C).
 *
 * ROM: 0x80020598 (76 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void pp_snd_set_hooks(const u32 *callbacks)
{
    snd_hook_0 = callbacks[0];
    snd_hook_1 = callbacks[1];
    hw.frame_callback_install_fn = callbacks[2];
    hw.frame_callback_remove_fn = callbacks[3];
    hw.dma_request_fn = callbacks[4];
    hw.addr_translate_fn = callbacks[5];
    hw.alloc_fn = callbacks[6];
    hw.free_fn = callbacks[7];
}
