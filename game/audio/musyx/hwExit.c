/*
 * hwExit — MusyX hardware layer: shuts the audio hardware side down.
 *
 * If the engine is running (flag 0x8002C630), removes the frame callback,
 * waits for the audio task and the pending DMA list, then frees the delay
 * buffer, the codebook and sample caches and the voice array.
 *
 * ROM: 0x800144F0 (96 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_hwExit(void);

void pp_hwExit(void)
{
    {
        if (LD(snd_engine.initialized) != 0)
            {
                hw_frame_callback_remove();
                hw_task_wait();
                hw_delay_exit();
                hw_dma_exit();
                hw_codebook_cache_free();
                hw_sample_cache_free();
                hw_voices_free();
            }
    }
}

PPRet pp_thunk_hwExit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwExit();
    return r;
}
const PPPortInfo pp_info_hwExit = { "hwExit", 0x800144F0u, "", 'v', 32, pp_thunk_hwExit, 'g' };
