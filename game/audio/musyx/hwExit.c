/*
 * hwExit — MusyX hardware layer: shuts the audio hardware side down.
 *
 * If the engine is running (flag snd_engine.initialized), removes the frame callback,
 * waits for the audio task and the pending DMA list, then frees the delay
 * buffer, the codebook and sample caches and the voice array.
 *
 * ROM: 0x800144F0 (96 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void hwExit(void)
{
    if (snd_engine.initialized != 0) {
        hw_frame_callback_remove();
        hw_task_wait();
        hw_delay_exit();
        hw_dma_exit();
        hw_codebook_cache_free();
        hw_sample_cache_free();
        hw_voices_free();
    }
}
