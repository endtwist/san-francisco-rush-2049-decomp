/*
 * boot_adapters — the registry entries of the boot units that code outside them reaches by ROM address, and the install of the boot tables.
 *
 * The boot spine (boot_spine.c), the scheduler (boot_sched.c), the VI timer (boot_vi.c) and the graphics start-up (boot_gfx.c) are native C:
 * threads start by function pointer, queues are objects, the units call each other by name with typed arguments. The ROM entries of
 * their functions (the entry, the scheduler routines, vi_mode_tick, inflate_decompress, viScheduleTick / viAddTicks, voice_manager_start,
 * res_request) have no caller by address any more: the function each stood for is the one named in its own file (bsp_entry, bs_*,
 * bv_deadline_set / bv_deadline_add, voice_manager_start, bsp_inflate, bsp_resource_request), called directly. What stays registered are the
 * entries whose functions code of the other units still reaches by address and the diffcheck rows record: viewport_setup and
 * title_pos_calc (their own files) and the front end's two players-screen helpers (boot_players.c).
 *
 * boot_install() installs the hand tables (this file's, the libultra kernel's of boot_os.c, the inflate decoder's, ...) and is called by boot_run.
 *
 * ROM: none (C helper)
 */
#include "boot.h"

void boot_install(void)
{
    static int done;
    if (done) return;
    done = 1;
    pp_rt_init();                       /* production: installs the merged hand table first */
    boot_overlay_install();
    boot_online_install();              /* NEW, opt-in: nothing unless the online option is on */
}
