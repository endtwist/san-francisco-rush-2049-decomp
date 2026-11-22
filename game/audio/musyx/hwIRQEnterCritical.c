/*
 * hwIRQEnterCritical — MusyX hardware layer: enters the audio frame critical
 * section.
 *
 * Blocks until it receives the engine lock token from the message queue at
 * 0x80038368. Unlike pp_hwDisableIrq() it does not nest and does not use the
 * counter.
 *
 * ROM: 0x80014624 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_hwDisableIrq(void);

void pp_hwIRQEnterCritical(void);

void pp_hwIRQEnterCritical(void)
{
    rom_osRecvMesg(0x80038368u, 0, 1);
}

PPRet pp_thunk_hwIRQEnterCritical(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwIRQEnterCritical();
    return r;
}
const PPPortInfo pp_info_hwIRQEnterCritical = { "hwIRQEnterCritical", 0x80014624u, "", 'v', 32, pp_thunk_hwIRQEnterCritical, 'g' };
