/*
 * boot_adapters — the boot start-up of the runtime state (boot_install).
 *
 * The boot spine (boot_spine.c), the scheduler (boot_sched.c), the VI timer (boot_vi.c) and the graphics start-up (boot_gfx.c) are native C:
 * threads start by function pointer, queues are objects, the units call each other by name with typed arguments. Nothing is registered by ROM
 * address: the production library has no call registry. boot_install() sets up the runtime state (pp_rt_init: the threads' shadow stacks) and
 * the opt-in ONLINE screens; boot_run calls it.
 *
 * ROM: none (C helper)
 */
#include "boot.h"

void boot_install(void)
{
    static int done;
    if (done) return;
    done = 1;
    pp_rt_init();
    boot_online_install();              /* NEW, opt-in: nothing unless the online option is on */
}
