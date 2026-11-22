/*
 * hw_delay_release — MusyX hardware layer: if a delay is active
 * (0x800382E8), waits for the audio task, frees the delay through the free
 * callback and clears the pointer.
 *
 * ROM: 0x80011074 (80 bytes)
 * dc-direct: 0x8010FCC0=render/heap_free_locked_tail.c   (the service hook: musyx_hooks.h)
 */
#include "pp_rt.h"
#include "musyx_hooks.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"
void pp_hw_task_wait(void);

void pp_hw_delay_release(void);
void pp_hw_task_wait(void);

void pp_hw_delay_release(void)
{
    if (hw.delay_loop != 0) {
        pp_hw_task_wait();
        mx_free(MX_ADDR(hw.delay_loop));
        hw.delay_loop = 0;
    }
}

PPRet pp_thunk_hw_delay_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_delay_release();
    return r;
}
const PPPortInfo pp_info_hw_delay_release = { "hw_delay_release", 0x80011074u, "", 'v', 32, pp_thunk_hw_delay_release, 'g' };
