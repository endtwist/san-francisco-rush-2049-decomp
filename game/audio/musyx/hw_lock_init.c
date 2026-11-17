/*
 * hw_lock_init — MusyX hardware layer: creates the engine lock.
 *
 * Makes a one-message queue at 0x80038368 and posts its single token, so the
 * first hwDisableIrq() or hwIRQEnterCritical() can take it.
 *
 * ROM: 0x80014550 (68 bytes)
 */
#include "pp_rt.h"

void pp_hw_lock_init(void);

void pp_hw_lock_init(void)
{
    {
        pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai(0x80038368u), pp_ai(0x80038380u), pp_ai(1));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80038368u), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_hw_lock_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_lock_init();
    return r;
}
const PPPortInfo pp_info_hw_lock_init = { "hw_lock_init", 0x80014550u, "", 'v', 32, pp_thunk_hw_lock_init, 'g' };
