/*
 * hwIRQLeaveCritical — MusyX hardware layer: leaves the audio frame critical
 * section.
 *
 * Sends the engine lock token back to the message queue at 0x80038368.
 *
 * ROM: 0x80014650 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"

void pp_hwIRQLeaveCritical(void)
{
    /* func_800075E0(0x80038368, 0, 0) — libultra osRecvMesg-style call on the audio queue */
    rom_osSendMesg(0x80038368u, 0, 0);
}

PPRet pp_thunk_hwIRQLeaveCritical(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_hwIRQLeaveCritical();
    return r;
}
const PPPortInfo pp_info_hwIRQLeaveCritical = { "hwIRQLeaveCritical", 0x80014650u, "", 'v', 32, pp_thunk_hwIRQLeaveCritical, 'o' };
