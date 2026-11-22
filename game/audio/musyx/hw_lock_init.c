/*
 * hw_lock_init — MusyX hardware layer: creates the engine lock.
 *
 * Makes a one-message queue at 0x80038368 and posts its single token, so the
 * first pp_hwDisableIrq() or pp_hwIRQEnterCritical() can take it.
 *
 * ROM: 0x80014550 (68 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_hwDisableIrq(void);
void pp_hwIRQEnterCritical(void);

void pp_hw_lock_init(void);

void pp_hw_lock_init(void)
{
    rom_osCreateMesgQueue(0x80038368u, 0x80038380u, 1);
    rom_osSendMesg(0x80038368u, 0, 0);
}

PPRet pp_thunk_hw_lock_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_lock_init();
    return r;
}
const PPPortInfo pp_info_hw_lock_init = { "hw_lock_init", 0x80014550u, "", 'v', 32, pp_thunk_hw_lock_init, 'g' };
