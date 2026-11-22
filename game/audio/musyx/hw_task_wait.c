/*
 * hw_task_wait — MusyX hardware layer: waits for the audio task.
 *
 * If a task is pending (hw.task_pending), yields the thread and clears the flag.
 * The wait callback of the original (word 0x80038004 of the hook table) waits
 * for the scheduler's reply to the RSP task; the host mixer takes a task whole
 * in hw_task_submit, so there is nothing to wait for.
 *
 * ROM: 0x800118C0 (80 bytes)
 */
#include "pp_rt.h"
#include "musyx_os.h"
#include "native/types.h"

void pp_hw_task_wait(void);

void pp_hw_task_wait(void)
{
    if (hw.task_pending != 0) {
        osYieldThread();
        hw.task_pending = 0;
    }
}
