/*
 * hw_task_wait — MusyX hardware layer: waits for the audio task.
 *
 * If a task is pending (hw.task_pending), calls the wait hook (snd_hook_1, which the sound hook table always sets to sync_acquire_menu: it
 * receives the reply of the task from the audio reply queue), yields the thread and clears the flag.
 *
 * ROM: 0x800118C0 (80 bytes)
 */
#include "musyx_os.h"
#include "native/types.h"
#include "musyx.h"

void pp_sync_acquire_menu(void);


void pp_hw_task_wait(void)
{
    if (hw.task_pending != 0) {
        pp_sync_acquire_menu();
        osYieldThread();
        hw.task_pending = 0;
    }
}
