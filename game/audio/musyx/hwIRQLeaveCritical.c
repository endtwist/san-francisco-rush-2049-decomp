/*
 * hwIRQLeaveCritical — MusyX hardware layer: leaves the audio frame critical
 * section.
 *
 * Sends the engine lock token back to the message queue at 0x80038368.
 *
 * ROM: 0x80014650 (44 bytes)
 */
#include "pp_rt.h"
#include "musyx_os.h"
#include "native/types.h"

void pp_hwIRQLeaveCritical(void)
{
    osSendMesg(&hw_lock_queue, NULL, OS_MESG_NOBLOCK);
}

PPRet pp_thunk_hwIRQLeaveCritical(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_hwIRQLeaveCritical();
    return r;
}
const PPPortInfo pp_info_hwIRQLeaveCritical = { "hwIRQLeaveCritical", 0x80014650u, "", 'v', 32, pp_thunk_hwIRQLeaveCritical, 'o' };
