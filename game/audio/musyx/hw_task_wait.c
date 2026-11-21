/*
 * hw_task_wait — MusyX hardware layer: waits for the audio task.
 *
 * If a task is pending (0x800382CD), yields the thread and clears the flag.
 * The wait callback of the original (word 0x80038004 of the hook table) waits
 * for the scheduler's reply to the RSP task; the host mixer takes a task whole
 * in hw_task_submit, so there is nothing to wait for.
 *
 * ROM: 0x800118C0 (80 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"

void pp_hw_task_wait(void);

void pp_hw_task_wait(void)
{
    if (hw.task_pending != 0) {
        osYieldThread();
        hw.task_pending = 0;
    }
}

PPRet pp_thunk_hw_task_wait(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_task_wait();
    return r;
}
const PPPortInfo pp_info_hw_task_wait = { "hw_task_wait", 0x800118C0u, "", 'v', 32, pp_thunk_hw_task_wait, 'g' };
