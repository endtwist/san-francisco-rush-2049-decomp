/*
 * boot_adapters — the registry entries the boot path still has callers for, and the install of the boot tables.
 *
 * The boot spine (boot_spine.c) is native C: its threads start by function pointer, its queues are objects, its units call each
 * other directly; none of its functions has a registry entry any more. What remains here are the entries of functions that code
 * outside the spine still calls by ROM address (the registry macro sites of other units, boot_run's start of the entry, the
 * scheduler and viewport entries of the kernel lane) with the conversion of their arguments to the typed interface:
 *
 *   entry               0x80000400  boot_run starts the machine on it (kernel lane)
 *   scheduler           0x80000450 ... 0x80000FE8, 0x80001D60  boot_sched.c's typed functions (kernel lane)
 *   inflate_decompress  0x800026C0  callers in the sound, resource and track units
 *   viScheduleTick / viAddTicks 0x800014F0 / 0x8000153C  the deadline of the VI timer
 *   voice_manager_start 0x800C8B8C  boot_gfx.c's graphics start-up
 *   res_request         0x80097798  the resource request of the loading units
 *   viewport_setup, title_pos_calc and the frontend's two players-screen helpers (their own files)
 *
 * boot_install() installs the hand tables (the boot spine's, the libultra kernel's of boot_os.c, ...) and is called by boot_run. The
 * rows of this file go away with the callers: the unit that converts the last registry call of an entry deletes its row.
 *
 * ROM: none (C helper)
 */
#include "boot.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_heap.h"

void bg_gfx_init(u32 a0, u32 a1, u32 a2, u32 a3, u32 s4, f32 f5, f32 f6, u32 s7);
s32  bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, Heap *arena);
/* the scheduler's registry entries (boot_sched.c: native, typed OSSched / OSScTask) */
PPRet bs_thunk_create(const PPArg *a), bs_thunk_main(const PPArg *a), bs_thunk_main_cmd(const PPArg *a), bs_thunk_retrace(const PPArg *a), bs_thunk_rsp(const PPArg *a),
      bs_thunk_rdp(const PPArg *a), bs_thunk_ready(const PPArg *a), bs_thunk_complete(const PPArg *a), bs_thunk_append(const PPArg *a), bs_thunk_exec(const PPArg *a),
      bs_thunk_yield(const PPArg *a), bs_thunk_schedule(const PPArg *a), bs_thunk_vi_tick(const PPArg *a);
void bv_deadline_set(f32 secs);
void bv_deadline_add(f32 secs);

#define RET0 PPRet r; memset(&r, 0, sizeof r)
#define I(k) (a[k].v.i)
static PPRet t_entry(const PPArg *a)      { RET0; (void)a; bsp_entry(); return r; }
static PPRet t_inflate(const PPArg *a)    { RET0; r.i = (u32)bsp_inflate(I(0), nat_ptr(I(1)), I(2)); return r; }
static PPRet t_gfx_init(const PPArg *a)   { RET0; bg_gfx_init(I(0), I(1), I(2), I(3), I(4), a[5].v.f, a[6].v.f, I(7)); return r; }
static PPRet t_res_req(const PPArg *a)    { RET0; r.i = (u32)bsp_resource_request(I(0), I(1), I(2), I(3), I(4) ? nat_heap_at(I(4)) : NULL); return r; }
static PPRet t_dset(const PPArg *a)       { RET0; bv_deadline_set(a[0].v.f); return r; }
static PPRet t_dadd(const PPArg *a)       { RET0; bv_deadline_add(a[0].v.f); return r; }

#define E(nm, ad, sg, rt, fn) static const PPPortInfo hb_##nm = { #nm, ad, sg, rt, 32, fn, 'h' };
E(boot_entry,          0x80000400u, "",      'v', t_entry)
E(osCreateScheduler,   0x80000450u, "iiiii", 'v', bs_thunk_create)
E(scMain,              0x8000063Cu, "i",     'v', bs_thunk_main)
E(sched_main_cmd,      0x80000780u, "i",     'v', bs_thunk_main_cmd)
E(sched_on_retrace,    0x80000880u, "i",     'v', bs_thunk_retrace)
E(scHandleRSP,         0x80000950u, "i",     'v', bs_thunk_rsp)
E(scHandleRDP,         0x80000ACCu, "i",     'v', bs_thunk_rdp)
E(scTaskReady,         0x80000BA4u, "ii",    'i', bs_thunk_ready)
E(__scTaskComplete,    0x80000C54u, "ii",    'i', bs_thunk_complete)
E(scAppendList,        0x80000D6Cu, "ii",    'v', bs_thunk_append)
E(sched_start_task,    0x80000E20u, "iii",   'v', bs_thunk_exec)
E(__scYield,           0x80000F88u, "i",     'v', bs_thunk_yield)
E(__scSchedule,        0x80000FE8u, "iiii",  'i', bs_thunk_schedule)
E(vi_mode_tick,        0x80001D60u, "",      'v', bs_thunk_vi_tick)
E(inflate_decompress,  0x800026C0u, "iii",   'i', t_inflate)
E(voice_manager_start, 0x800C8B8Cu, "iiiiiffi", 'v', t_gfx_init)
E(res_request,         0x80097798u, "iiiii", 'i', t_res_req)
E(viScheduleTick,      0x800014F0u, "f",     'v', t_dset)
E(viDeadlineAdd,       0x8000153Cu, "f",     'v', t_dadd)
#undef E

extern const PPPortInfo pp_info_title_pos_calc;   /* title_pos_calc.c: native */
extern const PPPortInfo pp_info_viewport_setup;   /* viewport_setup.c: native */
extern const PPPortInfo fe_800D7DC4, fe_800D7D40;   /* boot_players.c: main-image helpers of the players screen */

static const PPPortInfo *const g_boot_hand[] = {
    &hb_boot_entry, &hb_osCreateScheduler, &hb_scMain, &hb_sched_main_cmd, &hb_sched_on_retrace,
    &hb_scHandleRSP, &hb_scHandleRDP, &hb_scTaskReady, &hb___scTaskComplete, &hb_scAppendList,
    &hb_sched_start_task, &hb___scYield, &hb___scSchedule, &hb_vi_mode_tick, &hb_inflate_decompress,
    &pp_info_viewport_setup, &hb_voice_manager_start, &hb_res_request, &hb_viScheduleTick, &hb_viDeadlineAdd,
    &pp_info_title_pos_calc, &fe_800D7DC4, &fe_800D7D40, NULL
};

const PPPortInfo *const *hand_boot_register(void) { return g_boot_hand; }

extern const PPPortInfo *const boot_os_entries[];
extern const PPPortInfo *const boot_libultra_entries[];
extern const PPPortInfo *const boot_inflate_entries[];   /* boot_inflate.c: the DEFLATE decoder */

void boot_install(void)
{
    static int done;
    if (done) return;
    done = 1;
    pp_rt_init();                       /* production: installs the merged hand table first */
    pp_hand_add_list_from("game/boot/boot_adapters.c boot_install: g_boot_hand", g_boot_hand);
    pp_hand_add_list_from("game/boot/boot_inflate.c boot_inflate_entries", boot_inflate_entries);
    pp_hand_add_list_from("game/boot/boot_libultra.c boot_libultra_entries", boot_libultra_entries);
    pp_hand_add_list_from("game/boot/boot_os.c boot_os_entries", boot_os_entries);
    pp_hand_add_list_from("game/boot/boot_pfs.c boot_pfs_entries", boot_pfs_entries());   /* Controller Pak / Rumble Pak libultra (boot_pfs.c) */
    boot_overlay_install();
    boot_frontend_install();
    boot_online_install();              /* NEW, opt-in: nothing unless the online option is on */
}
