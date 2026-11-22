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
#include "musyx_os.h"
#include "native/types.h"

void pp_hwDisableIrq(void);

void pp_hwDisableIrq(void)
{
    if (hw_8002C5DC.engine_lock_depth == 0) {
        osRecvMesg(&hw_lock_queue, NULL, OS_MESG_BLOCK);
    }
    hw_8002C5DC.engine_lock_depth = hw_8002C5DC.engine_lock_depth + 1;
}

PPRet pp_thunk_hwDisableIrq(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwDisableIrq();
    return r;
}
const PPPortInfo pp_info_hwDisableIrq = { "hwDisableIrq", 0x80014594u, "", 'v', 32, pp_thunk_hwDisableIrq, 'g' };
