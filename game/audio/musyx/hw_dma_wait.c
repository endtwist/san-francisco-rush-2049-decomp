/*
 * hw_dma_wait — MusyX hardware layer: waits for the PI request list to
 * finish.
 *
 * If the busy flag (0x800382CC) is set, blocks on the completion queue
 * (0x800382B0), clears the flag and yields the thread.
 *
 * ROM: 0x80011CD8 (76 bytes)
 */
#include "pp_rt.h"

void pp_hw_dma_wait(void);

void pp_hw_dma_wait(void)
{
    {
        if (pp_ld_u8(0x800382CCu) != 0)
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x800382B0u), pp_ai(0), pp_ai(1));
                pp_st_u8(0x800382CCu, 0);
                pp_call_v(0x80010110u, "", "osYieldThread", 0);
            }
    }
}

PPRet pp_thunk_hw_dma_wait(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_dma_wait();
    return r;
}
const PPPortInfo pp_info_hw_dma_wait = { "hw_dma_wait", 0x80011CD8u, "", 'v', 32, pp_thunk_hw_dma_wait, 'g' };
