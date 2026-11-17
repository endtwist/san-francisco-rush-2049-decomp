/*
 * hw_delay_release — MusyX hardware layer: if a delay is active
 * (0x800382E8), waits for the audio task, frees the delay through the free
 * callback and clears the pointer.
 *
 * ROM: 0x80011074 (80 bytes)
 */
#include "pp_rt.h"

void pp_hw_delay_release(void);

void pp_hw_delay_release(void)
{
    {
        if (pp_ld_u32(0x800382E8u) != 0)
            {
                pp_call_v(0x800118C0u, "", "hw_task_wait", 0);
                pp_call_v(pp_ld_u32(0x8003801Cu), "i", "indirect", 1, pp_ai(pp_ld_u32(0x800382E8u)));
                pp_st_u32(0x800382E8u, 0);
            }
    }
}

PPRet pp_thunk_hw_delay_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_delay_release();
    return r;
}
const PPPortInfo pp_info_hw_delay_release = { "hw_delay_release", 0x80011074u, "", 'v', 32, pp_thunk_hw_delay_release, 'g' };
