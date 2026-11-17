/*
 * hwDisableIrq — MusyX hardware layer: takes the engine lock (nestable).
 *
 * Despite the name it does not touch interrupts: the first level receives
 * the single token from the message queue at 0x80038368 (created by
 * hw_lock_init), blocking until it is free; deeper levels only bump the
 * nesting counter at 0x8002C5DC.
 *
 * ROM: 0x80014594 (72 bytes)
 */
#include "pp_rt.h"

void pp_hwDisableIrq(void);

void pp_hwDisableIrq(void)
{
    {
        if (pp_ld_s32(0x8002C5DCu) == 0)
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80038368u), pp_ai(0), pp_ai(1));
            }
        pp_st_s32(0x8002C5DCu, pp_ld_s32(0x8002C5DCu) + 1);
    }
}

PPRet pp_thunk_hwDisableIrq(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwDisableIrq();
    return r;
}
const PPPortInfo pp_info_hwDisableIrq = { "hwDisableIrq", 0x80014594u, "", 'v', 32, pp_thunk_hwDisableIrq, 'g' };
