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

void pp_hw_dma_exit(void);

void pp_hw_dma_exit(void)
{
    {
        while (pp_ld_u8(0x800382CCu) != 0)
            {
                pp_spin();   /* ROM: lbu / bnel self on 0x800382CC, cleared by the audio thread on its exit (docs/119) */
            }
        pp_call_v(pp_ld_u32(0x8003801Cu), "i", "indirect", 1, pp_ai(pp_ld_u32(0x8003802Cu)));
    }
}

PPRet pp_thunk_hw_dma_exit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_dma_exit();
    return r;
}
const PPPortInfo pp_info_hw_dma_exit = { "hw_dma_exit", 0x80011848u, "", 'v', 32, pp_thunk_hw_dma_exit, 'g' };
