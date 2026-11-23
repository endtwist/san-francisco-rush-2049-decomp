/*
 * hw_delay_release — MusyX hardware layer: if a delay is active
 * (hw.delay_loop), waits for the audio task, frees the delay through the free
 * hook and clears the pointer.
 *
 * ROM: 0x80011074 (80 bytes)
 * Native: the free hook is heap_free_locked_tail (musyx_hooks.h).
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "musyx_native.h"
void pp_hw_task_wait(void);

void pp_hw_delay_release(void);
void pp_hw_task_wait(void);

void pp_hw_delay_release(void)
{
    if (hw.delay_loop != 0) {
        pp_hw_task_wait();
        mx_free(hw.delay_loop);
        hw.delay_loop = 0;
    }
}
