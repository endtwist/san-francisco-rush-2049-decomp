/*
 * hwExit — MusyX hardware layer: shuts the audio hardware side down.
 *
 * If the engine is running (flag snd_engine.initialized), removes the frame callback,
 * waits for the audio task and the pending DMA list, then frees the delay
 * buffer, the codebook and sample caches and the voice array.
 *
 * ROM: 0x800144F0 (96 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
void pp_hw_voices_free(void);
void pp_hw_sample_cache_free(void);
void pp_hw_codebook_cache_free(void);
void pp_hw_dma_exit(void);
void pp_hw_delay_exit(void);
void pp_hw_task_wait(void);
void pp_hw_frame_callback_remove(void);

void pp_hwExit(void);

void pp_hwExit(void)
{
    if (snd_engine.initialized != 0) {
        pp_hw_frame_callback_remove();
        pp_hw_task_wait();
        pp_hw_delay_exit();
        pp_hw_dma_exit();
        pp_hw_codebook_cache_free();
        pp_hw_sample_cache_free();
        pp_hw_voices_free();
    }
}
