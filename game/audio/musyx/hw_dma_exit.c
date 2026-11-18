/*
 * hw_dma_exit — MusyX hardware layer: shuts the DMA request list down.
 *
 * Waits until the busy flag 0x800382CC is cleared by the audio thread
 * (pp_spin() lets the other threads run meanwhile), then frees the request
 * list (0x8003802C) through the free callback.
 *
 * ROM: 0x80011848 (76 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hw_dma_exit(void);

void pp_hw_dma_exit(void)
{
    {
        while (LD(g_hw.dma_busy) != 0)
            {
                pp_spin();   /* ROM: lbu / bnel self on 0x800382CC, cleared by the audio thread on its exit */
            }
        pp_call_v(LD(g_hw.free_fn), "i", "indirect", 1, pp_ai(LD(g_recs)));
    }
}

PPRet pp_thunk_hw_dma_exit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_dma_exit();
    return r;
}
const PPPortInfo pp_info_hw_dma_exit = { "hw_dma_exit", 0x80011848u, "", 'v', 32, pp_thunk_hw_dma_exit, 'g' };
