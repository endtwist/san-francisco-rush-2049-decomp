/*
 * boot_adapters — the registry entries of the boot units that code outside them reaches by ROM address, and the install of the boot tables.
 *
 * The boot spine (boot_spine.c), the scheduler (boot_sched.c), the VI timer (boot_vi.c) and the graphics start-up (boot_gfx.c) are native C:
 * threads start by function pointer, queues are objects, the units call each other by name with typed arguments. The ROM entries of
 * their functions (the entry, the scheduler routines, vi_mode_tick, inflate_decompress, viScheduleTick / viAddTicks, voice_manager_start,
 * res_request) have no caller by address any more: the function each stood for is the one named in its own file (bsp_entry, bs_*,
 * bv_deadline_set / bv_deadline_add, bg_gfx_init, bsp_inflate, bsp_resource_request), called directly. What stays registered are the
 * entries whose functions code of the other units still reaches by address and the diffcheck rows record: viewport_setup and
 * title_pos_calc (their own files) and the front end's two players-screen helpers (boot_players.c).
 *
 * boot_install() installs the hand tables (this file's, the libultra kernel's of boot_os.c, the inflate decoder's, ...) and is called by boot_run.
 *
 * ROM: none (C helper)
 */
#include "boot.h"

extern const PPPortInfo pp_info_title_pos_calc;   /* title_pos_calc.c: native */
extern const PPPortInfo pp_info_viewport_setup;   /* viewport_setup.c: native */
extern const PPPortInfo fe_800D7DC4, fe_800D7D40;   /* boot_players.c: main-image helpers of the players screen */

static const PPPortInfo *const g_boot_hand[] = {
    &pp_info_viewport_setup, &pp_info_title_pos_calc, &fe_800D7DC4, &fe_800D7D40, NULL
};

const PPPortInfo *const *hand_boot_register(void) { return g_boot_hand; }

extern const PPPortInfo *const boot_os_entries[];
extern const PPPortInfo *const boot_inflate_entries[];   /* boot_inflate.c: the DEFLATE decoder */

void boot_install(void)
{
    static int done;
    if (done) return;
    done = 1;
    pp_rt_init();                       /* production: installs the merged hand table first */
    pp_hand_add_list_from("game/boot/boot_adapters.c boot_install: g_boot_hand", g_boot_hand);
    pp_hand_add_list_from("game/boot/boot_inflate.c boot_inflate_entries", boot_inflate_entries);
    pp_hand_add_list_from("game/boot/boot_os.c boot_os_entries", boot_os_entries);
    boot_overlay_install();
    boot_frontend_install();
    boot_online_install();              /* NEW, opt-in: nothing unless the online option is on */
}
