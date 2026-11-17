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

void pp_hwExit(void);

void pp_hwExit(void)
{
    {
        if (pp_ld_u8(0x8002C630u) != 0)
            {
                pp_call_v(0x80014140u, "", "hw_frame_callback_remove", 0);
                pp_call_v(0x800118C0u, "", "hw_task_wait", 0);
                pp_call_v(0x800110C4u, "", "hw_delay_exit", 0);
                pp_call_v(0x80011848u, "", "hw_dma_exit", 0);
                pp_call_v(0x800121BCu, "", "hw_codebook_cache_free", 0);
                pp_call_v(0x8001261Cu, "", "hw_sample_cache_free", 0);
                pp_call_v(0x8001144Cu, "", "hw_voices_free", 0);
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
