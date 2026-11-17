/*
 * hw_delay_exit — MusyX hardware layer: releases the active delay, then
 * frees the delay buffer (0x800382F0) if there is one.
 *
 * ROM: 0x800110C4 (64 bytes)
 */
#include "pp_rt.h"

void pp_hw_delay_exit(void);

void pp_hw_delay_exit(void)
{
    {
        pp_call_v(0x80011074u, "", "hw_delay_release", 0);
        if (pp_ld_u32(0x800382F0u) != 0)
            {
                pp_call_v(pp_ld_u32(0x8003801Cu), "i", "indirect", 1, pp_ai(pp_ld_u32(0x800382F0u)));
            }
    }
}

PPRet pp_thunk_hw_delay_exit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_delay_exit();
    return r;
}
const PPPortInfo pp_info_hw_delay_exit = { "hw_delay_exit", 0x800110C4u, "", 'v', 32, pp_thunk_hw_delay_exit, 'g' };
