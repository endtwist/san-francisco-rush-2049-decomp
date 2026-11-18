/*
 * hw_delay_exit — MusyX hardware layer: releases the active delay, then
 * frees the delay buffer (0x800382F0) if there is one.
 *
 * ROM: 0x800110C4 (64 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_hw_delay_exit(void);

void pp_hw_delay_exit(void)
{
    {
        hw_delay_release();
        if (LD(g_hw.delay_buffer) != 0)
            {
                pp_call_v(LD(g_hw.free_fn), "i", "indirect", 1, pp_ai(LD(g_hw.delay_buffer)));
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
