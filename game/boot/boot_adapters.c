/* game/boot/boot_adapters.c — dispatch entries of the boot lane (docs/072).
 *
 * Two tables:
 *   hand_boot_register()  game code hand ports (spine, scheduler, decompressor
 *                         lock, resource endpoints, game_loop): ROM-equivalent
 *                         functions, valid in any build.
 *   boot_os_entries[]     (boot_os.c) libultra thread / message / VI / PI / SI /
 *                         SP entries with REAL blocking and preemption: only
 *                         meaningful while boot_run() drives the machine, so
 *                         they are installed by boot_install() at boot, never
 *                         globally (the oracle and the app keep the host shims).
 */
#include "boot.h"

void bsp_entry(void);
void bsp_boot_main(u32 a0);
void bsp_idle(u32 arg);
void bsp_set_fpcsr(u32 v);
u32  bsp_vi_mode_index(void);
void bsp_main(u32 arg);
void bsp_game(u32 arg);
void bsp_lock_init(void);
s32  bsp_lock_take(s32 block);
void bsp_lock_give(void);
s32  bsp_lzss(u32 rom, u32 dst);
s32  bsp_inflate(u32 rom, u32 dst, u32 alloc);
s32  bsp_inflate_rom(u32 rom, u32 dst, u32 alloc);
s32  bsp_lzss_decode(u32 rom, u32 dst);
s32  bsp_game_loop(void);
void bsp_loader_thread(u32 arg);
s32  bsp_pad_read(void);
void bsp_sim_thread(u32 arg);
void bv_mode_build(void);
void bv_viewport_setup(u32 tv, u32 mode, s32 w, s32 h);
void bg_gfx_init(u32 a0, u32 a1, u32 a2, u32 a3, u32 s4, f32 f5, f32 f6, u32 s7);
s32  bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, u32 arena);
void bsp_vi_tick_start(void);
void bv_time_enable(void);
void bv_time_disable(void);
void bv_empty(void);
void bv_deadline_set(f32 secs);
void bv_deadline_add(f32 secs);
void bs_create_scheduler(u32 sc, u32 stack, s32 pri, u32 mode, u32 fields);
void bs_main(u32 sc);
void bs_main_cmd(u32 sc);
void bs_on_retrace(u32 sc);
void bs_handle_rsp(u32 sc);
void bs_handle_rdp(u32 sc);
u32  bs_task_ready(u32 sc, u32 t);
s32  bs_task_complete(u32 sc, u32 t);
void bs_append_list(u32 sc, u32 t);
void bs_exec(u32 sc, u32 sp, u32 dp);
void bs_yield(u32 sc);
s32  bs_schedule(u32 sc, u32 spp, u32 dpp, s32 av);
void bs_vi_mode_tick(void);

#define RET0 PPRet r; memset(&r, 0, sizeof r)
#define I(k) (a[k].v.i)
static PPRet t_entry(const PPArg *a)      { RET0; (void)a; bsp_entry(); return r; }
static PPRet t_boot_main(const PPArg *a)  { RET0; bsp_boot_main(I(0)); return r; }
static PPRet t_idle(const PPArg *a)       { RET0; bsp_idle(I(0)); return r; }
static PPRet t_fpcsr(const PPArg *a)      { RET0; bsp_set_fpcsr(I(0)); return r; }
static PPRet t_vimode(const PPArg *a)     { RET0; (void)a; r.i = bsp_vi_mode_index(); return r; }
static PPRet t_main(const PPArg *a)       { RET0; bsp_main(I(0)); return r; }
static PPRet t_game(const PPArg *a)       { RET0; bsp_game(I(0)); return r; }
static PPRet t_lock_init(const PPArg *a)  { RET0; (void)a; bsp_lock_init(); return r; }
static PPRet t_lock_take(const PPArg *a)  { RET0; r.i = (u32)bsp_lock_take((s32)I(0)); return r; }
static PPRet t_lock_give(const PPArg *a)  { RET0; (void)a; bsp_lock_give(); return r; }
static PPRet t_lzss(const PPArg *a)       { RET0; r.i = (u32)bsp_lzss(I(0), I(1)); return r; }
static PPRet t_inflate(const PPArg *a)    { RET0; r.i = (u32)bsp_inflate(I(0), I(1), I(2)); return r; }
static PPRet t_inflate_rom(const PPArg *a){ RET0; r.i = (u32)bsp_inflate_rom(I(0), I(1), I(2)); return r; }
static PPRet t_lzss_dec(const PPArg *a)   { RET0; r.i = (u32)bsp_lzss_decode(I(0), I(1)); return r; }
static PPRet t_game_loop(const PPArg *a)  { RET0; (void)a; r.i = (u32)bsp_game_loop(); return r; }
static PPRet t_loader(const PPArg *a)    { RET0; bsp_loader_thread(I(0)); return r; }
static PPRet t_padread(const PPArg *a)   { RET0; (void)a; r.i = (u32)bsp_pad_read(); return r; }
static PPRet t_sim(const PPArg *a)       { RET0; bsp_sim_thread(I(0)); return r; }
static PPRet t_vimode_build(const PPArg *a) { RET0; (void)a; bv_mode_build(); return r; }
static PPRet t_viewport(const PPArg *a)  { RET0; bv_viewport_setup(I(0), I(1), (s32)I(2), (s32)I(3)); return r; }
static PPRet t_gfx_init(const PPArg *a)  { RET0; bg_gfx_init(I(0), I(1), I(2), I(3), I(4), a[5].v.f, a[6].v.f, I(7)); return r; }
static PPRet t_res_req(const PPArg *a)   { RET0; r.i = (u32)bsp_resource_request(I(0), I(1), I(2), I(3), I(4)); return r; }
static PPRet t_tick_start(const PPArg *a){ RET0; (void)a; bsp_vi_tick_start(); return r; }
static PPRet t_ten(const PPArg *a)  { RET0; (void)a; bv_time_enable(); return r; }
static PPRet t_tdis(const PPArg *a) { RET0; (void)a; bv_time_disable(); return r; }
static PPRet t_empty(const PPArg *a){ RET0; (void)a; bv_empty(); return r; }
static PPRet t_dset(const PPArg *a) { RET0; bv_deadline_set(a[0].v.f); return r; }
static PPRet t_dadd(const PPArg *a) { RET0; bv_deadline_add(a[0].v.f); return r; }
static PPRet t_sc_create(const PPArg *a)  { RET0; bs_create_scheduler(I(0), I(1), (s32)I(2), I(3), I(4)); return r; }
static PPRet t_sc_main(const PPArg *a)    { RET0; bs_main(I(0)); return r; }
static PPRet t_sc_cmd(const PPArg *a)     { RET0; bs_main_cmd(I(0)); return r; }
static PPRet t_sc_retrace(const PPArg *a) { RET0; bs_on_retrace(I(0)); return r; }
static PPRet t_sc_rsp(const PPArg *a)     { RET0; bs_handle_rsp(I(0)); return r; }
static PPRet t_sc_rdp(const PPArg *a)     { RET0; bs_handle_rdp(I(0)); return r; }
static PPRet t_sc_ready(const PPArg *a)   { RET0; r.i = bs_task_ready(I(0), I(1)); return r; }
static PPRet t_sc_done(const PPArg *a)    { RET0; r.i = (u32)bs_task_complete(I(0), I(1)); return r; }
static PPRet t_sc_append(const PPArg *a)  { RET0; bs_append_list(I(0), I(1)); return r; }
static PPRet t_sc_exec(const PPArg *a)    { RET0; bs_exec(I(0), I(1), I(2)); return r; }
static PPRet t_sc_yield(const PPArg *a)   { RET0; bs_yield(I(0)); return r; }
static PPRet t_sc_sched(const PPArg *a)   { RET0; r.i = (u32)bs_schedule(I(0), I(1), I(2), (s32)I(3)); return r; }
static PPRet t_vi_tick(const PPArg *a)    { RET0; (void)a; bs_vi_mode_tick(); return r; }

#define E(nm, ad, sg, rt, fn) static const PPPortInfo hb_##nm = { #nm, ad, sg, rt, 32, fn, 'h' };
E(boot_entry,          0x80000400u, "",      'v', t_entry)
E(osCreateScheduler,   0x80000450u, "iiiii", 'v', t_sc_create)
E(scMain,              0x8000063Cu, "i",     'v', t_sc_main)
E(sched_main_cmd,           0x80000780u, "i",     'v', t_sc_cmd)
E(sched_on_retrace,    0x80000880u, "i",     'v', t_sc_retrace)
E(scHandleRSP,         0x80000950u, "i",     'v', t_sc_rsp)
E(scHandleRDP,         0x80000ACCu, "i",     'v', t_sc_rdp)
E(scTaskReady,         0x80000BA4u, "ii",    'i', t_sc_ready)
E(__scTaskComplete,   0x80000C54u, "ii",    'i', t_sc_done)
E(scAppendList,        0x80000D6Cu, "ii",    'v', t_sc_append)
E(sched_start_task,    0x80000E20u, "iii",   'v', t_sc_exec)
E(__scYield,             0x80000F88u, "i",     'v', t_sc_yield)
E(__scSchedule,          0x80000FE8u, "iiii",  'i', t_sc_sched)
E(vi_mode_tick,        0x80001D60u, "",      'v', t_vi_tick)
E(vi_mode_index,       0x80001DFCu, "",      'i', t_vimode)
E(boot_main,           0x800020F0u, "i",     'v', t_boot_main)
E(idle_thread,         0x800021A4u, "i",     'v', t_idle)
E(main_thread_entry,   0x80002238u, "i",     'v', t_main)
E(game_thread,         0x800024FCu, "i",     'v', t_game)
E(decomp_lock_init,    0x80002540u, "",      'v', t_lock_init)
E(decomp_lock_take,    0x80002598u, "i",     'i', t_lock_take)
E(decomp_lock_give,    0x8000262Cu, "",      'v', t_lock_give)
E(lzss_decompress,     0x80002660u, "ii",    'i', t_lzss)
E(inflate_decompress,  0x800026C0u, "iii",   'i', t_inflate)
E(set_fpcsr,           0x800049F0u, "i",     'v', t_fpcsr)
E(lzss_decode,         0x80004AFCu, "ii",    'i', t_lzss_dec)
E(inflate_rom,         0x80006814u, "iii",   'i', t_inflate_rom)
E(loader_thread_main,       0x800AC75Cu, "i",     'v', t_loader)
E(pad_read,            0x800E73D8u, "",      'i', t_padread)
E(sim_thread,          0x800E7808u, "i",     'v', t_sim)
E(vi_mode_build,       0x800015F0u, "",      'v', t_vimode_build)
E(viewport_setup,      0x80001B44u, "iiii",  'v', t_viewport)
E(voice_manager_start,            0x800C8B8Cu, "iiiiiffi", 'v', t_gfx_init)
E(viTickStart,         0x80001350u, "",      'v', t_tick_start)
E(res_request,    0x80097798u, "iiiii", 'i', t_res_req)
E(viTimeEnable,        0x800013C0u, "",      'v', t_ten)
E(empty_800013D4,      0x800013D4u, "",      'v', t_empty)
E(viTimeDisable,       0x800013DCu, "",      'v', t_tdis)
E(empty_800013EC,      0x800013ECu, "",      'v', t_empty)
E(empty_800014E8,      0x800014E8u, "",      'v', t_empty)
E(viScheduleTick,      0x800014F0u, "f",     'v', t_dset)
E(empty_80001534,      0x80001534u, "",      'v', t_empty)
E(viDeadlineAdd,       0x8000153Cu, "f",     'v', t_dadd)
E(empty_80001570,      0x80001570u, "",      'v', t_empty)
E(empty_800015AC,      0x800015ACu, "",      'v', t_empty)
E(empty_800015B4,      0x800015B4u, "",      'v', t_empty)
E(empty_800015DC,      0x800015DCu, "",      'v', t_empty)
E(empty_800015E4,      0x800015E4u, "",      'v', t_empty)
E(game_loop,           0x800FD464u, "",      'i', t_game_loop)
#undef E

extern const PPPortInfo fe_800A6244;   /* boot_menu.c: main-image helper on the menu path (0x8008E398: the
                                        * registry override game/math/sign_extend_call.c, docs/127) */
extern const PPPortInfo fe_800D7DC4, fe_800D7D40;   /* boot_players.c: main-image helpers of the players screen */

static const PPPortInfo *const g_boot_hand[] = {
    &hb_boot_entry, &hb_osCreateScheduler, &hb_scMain, &hb_sched_main_cmd, &hb_sched_on_retrace,
    &hb_scHandleRSP, &hb_scHandleRDP, &hb_scTaskReady, &hb___scTaskComplete, &hb_scAppendList,
    &hb_sched_start_task, &hb___scYield, &hb___scSchedule, &hb_vi_mode_tick, &hb_vi_mode_index,
    &hb_boot_main, &hb_idle_thread, &hb_main_thread_entry, &hb_game_thread, &hb_decomp_lock_init,
    &hb_decomp_lock_take, &hb_decomp_lock_give, &hb_lzss_decompress, &hb_inflate_decompress,
    &hb_set_fpcsr, &hb_lzss_decode, &hb_inflate_rom, &hb_loader_thread_main, &hb_pad_read, &hb_sim_thread, &hb_vi_mode_build, &hb_viewport_setup, &hb_voice_manager_start, &hb_viTickStart, &hb_res_request, &hb_viTimeEnable, &hb_empty_800013D4, &hb_viTimeDisable, &hb_empty_800013EC,
    &hb_empty_800014E8, &hb_viScheduleTick, &hb_empty_80001534, &hb_viDeadlineAdd, &hb_empty_80001570,
    &hb_empty_800015AC, &hb_empty_800015B4, &hb_empty_800015DC, &hb_empty_800015E4, &hb_game_loop, &fe_800A6244, &fe_800D7DC4, &fe_800D7D40, NULL
};

const PPPortInfo *const *hand_boot_register(void) { return g_boot_hand; }

extern const PPPortInfo *const boot_os_entries[];
extern const PPPortInfo *const boot_libultra_entries[];
extern const PPPortInfo *const boot_inflate_entries[];   /* boot_inflate.c: the DEFLATE decoder (docs/119) */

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
    pp_hand_add_list_from("game/boot/boot_pfs.c boot_pfs_entries", boot_pfs_entries());   /* Controller Pak / Rumble Pak libultra (boot_pfs.c, docs/111) */
    boot_overlay_install();
    boot_frontend_install();
    boot_online_install();              /* NEW, opt-in (docs/103): nothing unless the online option is on */
}
