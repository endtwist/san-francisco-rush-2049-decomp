/* game/boot/test/oracle_boot.c — ROM-vs-C differential oracle for the boot
 * lane's hand ports. Method and case format as the race lane's
 * game/race/test/oracle_hand.c (this file is that driver with the boot
 * target table): REF = the ROM function in mipsi on a real (optionally
 * perturbed) emulator state; CAND = the C hand port on the same state with
 * every callee run as ROM code in mipsi (pp_prefer_ports = 0); all 8 MB of
 * RDRAM + the return value compared; VALIDATED needs ROM writes (or a varying
 * return of a pure function); ROM branch-outcome coverage per function.
 *
 * Case lines:  NAME DUMP [poke=ADDR:SIZE:HEX,..] [args=HEX,..] [stub=ADDR[:V0],..]
 *   args: o32 words a0..a3 then stack words sp+16..; a word written f:HEX
 *         is a float argument (REF: f12 / f14 for the first two FP-class
 *         args, as o32 passes floats when the first argument is a float).
 * Usage: oracle_boot CASEFILE [-f NAME,..] [-v] [-x] [-c covreport]
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/dc_iface.h"
#include "runtime/pp_rt.h"
#include "runtime/pp_registry.h"
#include "native/nat_bits.h"
#include "runtime/test/mipsi.h"
#include <setjmp.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>
#include <execinfo.h>
#include "../../core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
/* zlib's reader, declared here: the boot headers define the game's own z_stream_s, which <zlib.h> would redefine */
typedef void *gzFile;
gzFile gzopen(const char *path, const char *mode);
int gzread(gzFile f, void *buf, unsigned len);
int gzclose(gzFile f);
#include <stdio.h>
/* the time limit of one C run: a thread body whose C has no stop (the ROM side halts at stop=ADDR:N in mipsi) is a C fault after it */
#define CAND_SECONDS 5
#include <stdlib.h>
#include <string.h>

/* the hand ports are not registered here: pp_prefer_ports = 0, every callee
 * is ROM code. Empty generated registry for pp_registry.c. */
const PPPortInfo *const pp_registry[] = { 0 };
const int pp_registry_count = 0;
extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];

typedef struct {
    const char *name; u32 addr; u32 size; u32 (*run)(const u32 *a);
    const char *ipa;              /* callee IPA maps "ADDR=MAP;..." */
    int retcmp;                   /* compare v0 (1) or the f32 in f0 (2) */
    const char *argregs;          /* implicit interface of the target itself (front-end statics,
                                   * references/boot-and-threads.md): where REF gets args[i], comma list of
                                   * registers (s0, s1, s3, fp, a1, ...) or sp+N (the caller's
                                   * outgoing word at the callee's entry sp + N); NULL: o32 */
    /* stats */
    int pass, fail, invalid, writes, skipped; long changed;
    u32 ret0; int nret, rvary;    /* return-value evidence */
    u8 *cov;
} Target;

/* the boot hand ports under test (game/boot) */
void bs_on_retrace(void *sc);
void bs_handle_rsp(void *sc);
void bs_handle_rdp(void *sc);
void bs_main_cmd(void *sc);
void *bs_task_ready(void *sc, void *t);
s32  bs_task_complete(void *sc, void *t);
void bs_append_list(void *sc, void *t);
void bs_exec(void *sc, void *rsp, void *rdp);
void bs_yield(void *sc);
s32  bs_schedule(void *sc, void **rsp, void **rdp, s32 available);
void bs_vi_mode_tick(void);
void bs_create_scheduler(void *sc, void *stack, s32 pri, u32 mode, u32 fields);
u32  bsp_vi_mode_index(void);
s32  bsp_lzss(u32 rom, void *dst);
/* batch 13: the audio lane's hand port of osAiSetNextBuffer 0x8000BE70, the production
 * code at that address, tested here on the boot states (compiled into this unit; the mutation run of
 * game/boot/test/audio_adapters.c builds with -DBOOT_ORACLE_NO_AUDIO and links the mutant instead) */
s32  audio_ai_set_next_buffer(u32 vaddr, u32 len);
#ifndef BOOT_ORACLE_NO_AUDIO
#include "audio_adapters.c"
#endif
s32  bsp_inflate(u32 rom, void *dst, u32 alloc);
s32  bsp_game_loop(void);
s32  bsp_pad_read(void);
s32  bsp_resource_request(u32 id, u32 reload, u32 async, u32 kind, void *arena);
void bsp_vi_tick_start(void);
void bv_mode_build(void);
void pp_viewport_setup(u32 tv, u32 mode, s32 w, s32 h);   /* viewport_setup.c */
void bv_time_enable(void);
void bv_time_disable(void);
void bv_deadline_set(f32 secs);
void bv_deadline_add(f32 secs);
void voice_manager_start(u32 a0, u32 a1, u32 a2, u32 a3, u32 s4, f32 f5, f32 f6, u32 s7);
void bl_pack_request(u32 cmd);
void bl_pack_read(void);
void bl_timer_interrupt(void);
void bl_si_create_access(void);
void bl_si_get_access(void);
void bl_si_rel_access(void);
void fe_startup_screen(void);
s32  fe_startup_text(void *blit);
void fe_pak_check_screen(void);
s32  fe_pak_check_text(void *blit);
void fe_after_title_screen(void);
s32  fe_after_title_text(void *blit);
s32  fe_menu_row_enabled(s32 row);
s32  fe_menu_sequence(void);
void fe_menu_screen(void);
void title_pos_calc(s32 idx, const f32 *node, const f32 *gfx, f32 *cam, s16 *xy);   /* boot/title_pos_calc.c */
void fe_menu_enter(void);
void fe_menu_update(void);
void fe_menu_draw_3d(void);
s32  fe_menu_draw(void *element);
s32  pp_sign_extend_call(s32 id, void *object, s32 index, u32 flags);   /* game/math/sign_extend_call.c: scene_node_create with the index sign-extended */
void fe_players_screen(void);
void fe_players_setup(void);
void fe_players_pad_status(void);
void fe_players_row_flags(s32 p);
void fe_players_set_substate(s32 p, s32 k);
void fe_players_entry_init(s32 p);
void fe_players_choose(s32 p);
s32  fe_players_car_taken(const void *obj, s32 p);
s32  fe_players_other_in_car(s32 p);
s32  fe_players_other_in_name(s32 p);
void fe_players_leave(void);
void fe_players_name_entry(s32 p);
void fe_players_car_select(s32 p);
void fe_mainui_close(void);
void fe_mainui_clear(s32 q);
void fe_mode_screen(void);
void fe_mode_setup(void);
void fe_mode_animate(void);
s32  fe_mode_enabled(s32 item);

/* batch 15: the thread bodies / boot spine, run up to a stop (stop=ADDR:N, below) */
void bsp_entry(void);
void bs_main(void *sc);

/* final pass lane A: the DEFLATE decoder (boot_inflate.c) */

u32 orc_spine(int which, u32 arg);
enum { ORC_LOCK_TAKE, ORC_LOCK_GIVE, ORC_LOCK_INIT, ORC_BOOT_MAIN, ORC_IDLE, ORC_MAIN, ORC_GAME, ORC_LOADER, ORC_SIM };

/* the C side runs on the native state of the image (harness/state_native.c): dc_native_import before the call, dc_native_export after it,
 * so the 8 MB compared are what the native code left in the model's bytes. The replay engine's hooks the state module calls: no recorded
 * case here (as inflate_check.c) */
int (*boot_os_si_read_hook)(u8 *block);
const DcPtrRoot dc_ptr_roots[1];
const unsigned dc_nptr_roots = 0;
void dc_assume_word(u32 n64, u32 v) { (void)n64; (void)v; }
void dc_assume_entry_word(u32 n64, u32 v) { (void)n64; (void)v; }
int dc_seed_word(u32 n64, u32 v) { (void)n64; (void)v; return 0; }
int dc_case_exit_word(u32 n64, u32 *val) { (void)n64; (void)val; return 0; }
const u32 *dc_real_callee_words(u32 *n, u32 lo, u32 hi) { (void)lo; (void)hi; *n = 0; return NULL; }
const u32 *dc_si_recorded_read(u32 *n, u32 lo, u32 hi) { (void)lo; (void)hi; *n = 0; return NULL; }
int dc_si_answer(u8 *block) { (void)block; return 0; }
u32 dc_case_running_function(void) { return 0; }   /* no diffcheck case runs here: no function under test */

/* the platform objects of the image (the kernel's queues, threads and locks, the PIF block, the VI clock, the pak file systems: state_native.c
 * dc_native_prepare) made from every nonzero word of the case's image, as the replay makes them from the words a recorded call touched */
void dc_sched_objects_from_image(const u8 *rdram);   /* state_native.c: the scheduler's clients and tasks of the image */
void dc_vi_objects_from_image(const u8 *rdram);      /* state_native.c: designed VI mode records of the image as OSViMode objects */
void dc_designed_objects_from_image(const u8 *rdram); /* state_native.c: designed records behind pointer globals as the model's objects */
void dc_timers_from_image(const u8 *rdram);          /* state_native.c: the timer list of the image as the platform's records */
void *dc_timer_object(const u8 *rdram, u32 n64);     /* the timer record of a word (a call's argument) */
void dc_timers_snap(void);
static u32 *g_prep_w; static u32 g_prep_n;
static void native_prepare(void)
{
    if (!g_prep_w) g_prep_w = malloc((size_t)(GC_RDRAM_SIZE / 4) * 12u);
    g_prep_n = 0;
    for (u32 p = 0; p < GC_RDRAM_SIZE; p += 4) {
        u32 v = (u32)mipsi_mem[p] << 24 | (u32)mipsi_mem[p + 1] << 16 | (u32)mipsi_mem[p + 2] << 8 | mipsi_mem[p + 3];
        if (!v) continue;
        g_prep_w[3 * g_prep_n] = p; g_prep_w[3 * g_prep_n + 1] = v; g_prep_w[3 * g_prep_n + 2] = v;
        g_prep_n++;
    }
    dc_native_prepare(g_prep_w, g_prep_n, NULL);
}

void *nat_map_host(u32 n64);
#define HOST(w) ((w) ? nat_map_host(w) : NULL)
static u32 N64(const void *p) { return p ? nat_map_n64(p) : 0u; }   /* a native pointer result as the N64 address the ROM returns (a function: the call is made once) */

void *dc_sched_task_object(const u8 *rdram, u32 n64);   /* state_native.c: a scheduler task of the image as the model's object */
#define TASK(w) dc_sched_task_object(mipsi_mem, (w))
static f32 F(u32 w) { f32 f; memcpy(&f, &w, 4); return f; }
#define R(nm, call) static u32 run_##nm(const u32 *a) { (void)a; call; }
R(on_retrace,    bs_on_retrace(HOST(a[0])); return 0)
R(handle_rsp,    bs_handle_rsp(HOST(a[0])); return 0)
R(handle_rdp,    bs_handle_rdp(HOST(a[0])); return 0)
R(main_cmd,      bs_main_cmd(HOST(a[0])); return 0)
R(task_ready,    return N64(bs_task_ready(HOST(a[0]), TASK(a[1]))))
R(task_complete, return (u32)bs_task_complete(HOST(a[0]), TASK(a[1])))
R(append_list,   bs_append_list(HOST(a[0]), TASK(a[1])); return 0)
R(exec,          bs_exec(HOST(a[0]), TASK(a[1]), TASK(a[2])); return 0)
R(yield,         bs_yield(HOST(a[0])); return 0)
/* words (bytes) the C run leaves in the image besides the native state's (written over the exported image, before the compare) */
static u32 g_post_at[4], g_post_val[4]; static int g_npost;
static u32 g_postb_at[64]; static u8 g_postb_val[64]; static int g_npostb;
typedef struct { u16 type; u8 status, errnum; } OSContStatusO;                  /* boot_libultra.h's records (nat_platform.h OSContStatus, OSContPad) */
typedef struct { u16 button; s8 stick_x, stick_y; u8 errnum; } OSContPadO;
static u32 get32(u32 p);
static u32 run_title_pos(const u32 *a);   /* below put32 / get32 */
/* __scSchedule's out-parameters are the caller's two task words (a[1], a[2]): host cells holding their tasks, written back as the tasks' addresses */
static u32 run_schedule(const u32 *a)
{
    void *rsp = TASK(get32(a[1] & 0x1FFFFFFFu)), *rdp = TASK(get32(a[2] & 0x1FFFFFFFu));
    s32 r = bs_schedule(HOST(a[0]), &rsp, &rdp, (s32)a[3]);
    g_post_at[0] = a[1] & 0x1FFFFFFFu; g_post_val[0] = N64(rsp);
    g_post_at[1] = a[2] & 0x1FFFFFFFu; g_post_val[1] = N64(rdp);
    g_npost = 2;
    return (u32)r;
}
R(vi_mode_tick,  bs_vi_mode_tick(); return 0)
R(create_sched,  bs_create_scheduler(HOST(a[0]), HOST(a[1]), (s32)a[2], a[3], a[4]); return 0)
R(vi_mode_index, return bsp_vi_mode_index())
R(game_loop,     return (u32)bsp_game_loop())
R(pad_read,      return (u32)bsp_pad_read())
R(res_request,   return (u32)bsp_resource_request(a[0], a[1], a[2], a[3], HOST(a[4])))
R(tick_start,    bsp_vi_tick_start(); return 0)
R(inflate_wrap,  return (u32)bsp_inflate(a[0], HOST(a[1]), a[2]))
R(ai_next,       return (u32)audio_ai_set_next_buffer(a[0], a[1]))
R(mode_build,    bv_mode_build(); return 0)
R(viewport,      pp_viewport_setup(a[0], a[1], (s32)a[2], (s32)a[3]); return 0)
R(time_enable,   bv_time_enable(); return 0)
R(time_disable,  bv_time_disable(); return 0)
R(deadline_set,  bv_deadline_set(F(a[0])); return 0)
R(deadline_add,  bv_deadline_add(F(a[0])); return 0)
R(gfx_init,      voice_manager_start(a[0], a[1], a[2], a[3], a[4], F(a[5]), F(a[6]), a[7]); return 0)
R(pack_request,  bl_pack_request(a[0] & 0xFF); return 0)
R(pack_read,     bl_pack_read(); return 0)
R(timer_int,     bl_timer_interrupt(); return 0)
R(si_create,     bl_si_create_access(); return 0)
R(si_get,        bl_si_get_access(); return 0)
R(si_rel,        bl_si_rel_access(); return 0)
R(fe_startup,    fe_startup_screen(); return 0)
R(fe_start_text, return (u32)fe_startup_text(HOST(a[0])))
R(fe_title,      fe_pak_check_screen(); return 0)
R(fe_pak_check_text, return (u32)fe_pak_check_text(HOST(a[0])))
R(fe_after,      fe_after_title_screen(); return 0)
R(fe_after_text, return (u32)fe_after_title_text(HOST(a[0])))
R(fe_row,        return (u32)fe_menu_row_enabled((s32)a[0]))
R(fe_seq,        return (u32)fe_menu_sequence())
R(fe_menu,       fe_menu_screen(); return 0)
R(fe_menu_enter, fe_menu_enter(); return 0)
R(fe_menu_update, fe_menu_update(); return 0)
R(fe_menu_draw3d, fe_menu_draw_3d(); return 0)
R(fe_menu_screen, return (u32)fe_menu_draw(HOST(a[0])))
R(obj_create16,  return (u32)pp_sign_extend_call((s32)a[0], HOST(a[1]), (s32)a[2], a[3]))
R(fe_players,    fe_players_screen(); return 0)
R(fe_pl_setup,   fe_players_setup(); return 0)
R(fe_pl_pads,    fe_players_pad_status(); return 0)
R(fe_pl_rows,    fe_players_row_flags((s32)a[1]); return 0)
R(fe_pl_enter,   fe_players_set_substate((s32)a[0], (s32)a[1]); return 0)
R(fe_pl_entry,   fe_players_entry_init((s32)a[0]); return 0)
R(fe_pl_choose,  fe_players_choose((s32)a[0]); return 0)
R(fe_pl_taken,   return (u32)fe_players_car_taken(HOST(a[0]), (s32)a[2]))
R(fe_pl_oth3,    return (u32)fe_players_other_in_name((s32)a[1]))
R(fe_pl_oth4,    return (u32)fe_players_other_in_car((s32)a[1]))
R(fe_pl_name,    fe_players_name_entry((s32)a[0]); return 0)
R(fe_pl_car,     fe_players_car_select((s32)a[0]); return 0)
R(fe_pl_leave,   fe_players_leave(); return 0)
R(slots_rel,     fe_mainui_close(); return 0)
R(slot_rel,      fe_mainui_clear((s32)a[0]); return 0)
R(fe_mode,       fe_mode_screen(); return 0)
R(fe_mode_setup, fe_mode_setup(); return 0)
R(fe_mode_anim,  fe_mode_animate(); return 0)
R(fe_mode_en,    return (u32)fe_mode_enabled((s32)a[0]))
R(th_entry,      bsp_entry(); return 0)
R(th_sc_main,    bs_main(HOST(a[0])); return 0)

/* name, ROM address, ROM size (bytes), wrapper, IPA maps, return compare (1 v0) */
#define R_SPINE(nm, which) static u32 run_##nm(const u32 *a) { return orc_spine(which, a[0]); }
R_SPINE(lock_take, ORC_LOCK_TAKE)
R_SPINE(lock_give, ORC_LOCK_GIVE)
R_SPINE(lock_init, ORC_LOCK_INIT)
R_SPINE(th_boot_main, ORC_BOOT_MAIN)
R_SPINE(th_idle, ORC_IDLE)
R_SPINE(th_main, ORC_MAIN)
R_SPINE(th_game, ORC_GAME)
R_SPINE(th_loader, ORC_LOADER)
R_SPINE(th_sim, ORC_SIM)
/* the targets whose C is a registered port run through it */
void bl_cont_get_init(u8 *bitpattern, void *status);
u64  bl_insert_timer(void *t);
s32  bl_set_timer(void *t, u64 countdown, u64 interval, void *mq, u32 msg);
/* the controller records of osContGetReadData / __osContGetInitData are host records natively (boot_libultra.h, no model rows): the caller's records
 * are host copies of the image's (the ROM layout: big-endian u16, then the bytes), written back to it after the export */
static void post_byte(u32 phys, u8 v) { if (g_npostb < (int)(sizeof g_postb_at / sizeof g_postb_at[0])) { g_postb_at[g_npostb] = phys; g_postb_val[g_npostb++] = v; } }
static u32 run_get_init(const u32 *a)
{
    u8 bits = mipsi_mem[a[0] & 0x1FFFFFFFu];
    OSContStatusO st[4];
    for (u32 i = 0; i < 4; i++) {
        const u8 *b = mipsi_mem + (a[1] & 0x1FFFFFFFu) + 4 * i;
        st[i].type = (u16)(b[0] << 8 | b[1]); st[i].status = b[2]; st[i].errnum = b[3];
    }
    bl_cont_get_init(&bits, st);
    post_byte(a[0] & 0x1FFFFFFFu, bits);
    for (u32 i = 0; i < 4; i++) {
        u32 o = (a[1] & 0x1FFFFFFFu) + 4 * i;
        post_byte(o, (u8)(st[i].type >> 8)); post_byte(o + 1, (u8)st[i].type); post_byte(o + 2, st[i].status); post_byte(o + 3, st[i].errnum);
    }
    return 0;
}
/* a timer argument is the timer record of its word (state_native.c dc_timer_object), made before the call (orc_prepare_args) so the export compares its
 * fields with the image's */
static void *g_timer_arg;
R(insert_timer,  return (u32)(bl_insert_timer(g_timer_arg) >> 32))
R(set_timer,     return (u32)bl_set_timer(g_timer_arg, (u64)a[2] << 32 | a[3], (u64)a[4] << 32 | a[5], HOST(a[6]), a[7]))
R(lzss_wrap,     return (u32)bsp_lzss(a[0], HOST(a[1])))
void    osContGetReadData(void *pad);
s32     osContStartReadData(void *mq);
s32     osContStartQuery(void *mq);
void    osContGetQuery(void *status);
static u32 run_get_read(const u32 *a)
{
    OSContPadO pad[4];
    for (u32 i = 0; i < 4; i++) {
        const u8 *b = mipsi_mem + (a[0] & 0x1FFFFFFFu) + 6 * i;
        pad[i].button = (u16)(b[0] << 8 | b[1]); pad[i].stick_x = (s8)b[2]; pad[i].stick_y = (s8)b[3]; pad[i].errnum = b[4];
    }
    osContGetReadData(pad);
    for (u32 i = 0; i < 4; i++) {
        u32 o = (a[0] & 0x1FFFFFFFu) + 6 * i;
        post_byte(o, (u8)(pad[i].button >> 8)); post_byte(o + 1, (u8)pad[i].button); post_byte(o + 2, (u8)pad[i].stick_x); post_byte(o + 3, (u8)pad[i].stick_y);
        post_byte(o + 4, pad[i].errnum);
    }
    return 0;
}
R(start_read,    return (u32)osContStartReadData(HOST(a[0])))
R(start_query,   return (u32)osContStartQuery(HOST(a[0])))
R(get_query,     osContGetQuery(HOST(a[0])); return 0)

static Target T[] = {
    { "on_retrace",    0x80000880u, 0xD0u,  run_on_retrace,    NULL, 0 },
    { "handle_rsp",    0x80000950u, 0x17Cu, run_handle_rsp,    NULL, 0 },
    { "handle_rdp",    0x80000ACCu, 0xD8u,  run_handle_rdp,    NULL, 0 },
    { "main_cmd",      0x80000780u, 0x100u, run_main_cmd,      NULL, 0 },
    { "task_ready",    0x80000BA4u, 0xB0u,  run_task_ready,    NULL, 1 },
    { "task_complete", 0x80000C54u, 0x118u, run_task_complete, NULL, 1 },
    { "append_list",   0x80000D6Cu, 0xB4u,  run_append_list,   NULL, 0 },
    { "exec",          0x80000E20u, 0x168u, run_exec,          NULL, 0 },
    { "yield",         0x80000F88u, 0x60u,  run_yield,         NULL, 0 },
    { "schedule",      0x80000FE8u, 0x368u, run_schedule,      NULL, 1 },
    { "vi_mode_tick",  0x80001D60u, 0x9Cu,  run_vi_mode_tick,  NULL, 0 },
    { "create_sched",  0x80000450u, 0x184u, run_create_sched,  NULL, 0 },
    { "vi_mode_index", 0x80001DFCu, 0x5Cu,  run_vi_mode_index, NULL, 1 },
    { "game_loop",     0x800FD464u, 0x2C0u, run_game_loop,     NULL, 1 },
    { "lock_take",     0x80002598u, 0x94u,  run_lock_take,     NULL, 1 },
    { "lock_give",     0x8000262Cu, 0x34u,  run_lock_give,     NULL, 0 },
    { "lock_init",     0x80002540u, 0x58u,  run_lock_init,     NULL, 0 },
    { "pad_read",      0x800E73D8u, 0x254u, run_pad_read,      NULL, 1 },
    { "res_request",   0x80097798u, 0x208u, run_res_request,   "80097164=fp", 1 },
    { "tick_start",    0x80001350u, 0x70u,  run_tick_start,    NULL, 0 },
    { "lzss_wrap",     0x80002660u, 0x60u,  run_lzss_wrap,     NULL, 1 },   /* batch 13 */
    { "inflate_wrap",  0x800026C0u, 0x60u,  run_inflate_wrap,  NULL, 1 },
    { "ai_next",       0x8000BE70u, 0x90u,  run_ai_next,       NULL, 1 },   /* batch 13 */
    { "mode_build",    0x800015F0u, 0x554u, run_mode_build,    NULL, 0 },
    { "viewport",      0x80001B44u, 0x21Cu, run_viewport,      NULL, 0 },
    { "time_enable",   0x800013C0u, 0x14u,  run_time_enable,   NULL, 0 },
    { "time_disable",  0x800013DCu, 0x10u,  run_time_disable,  NULL, 0 },
    { "deadline_set",  0x800014F0u, 0x44u,  run_deadline_set,  NULL, 0 },
    { "deadline_add",  0x8000153Cu, 0x34u,  run_deadline_add,  NULL, 0 },
    { "gfx_init",      0x800C8B8Cu, 0x418u, run_gfx_init,      NULL, 0 },
    { "pack_request",  0x80009658u, 0xD8u,  run_pack_request,  NULL, 0 },
    { "pack_read",     0x800098E0u, 0xD0u,  run_pack_read,     NULL, 0 },
    { "get_init",      0x800095ACu, 0xACu,  run_get_init,      NULL, 0 },
    { "get_read",      0x80009854u, 0x8Cu,  run_get_read,      NULL, 0 },
    { "insert_timer",  0x8000C308u, 0x188u, run_insert_timer,  NULL, 1 },
    { "set_timer",     0x8000E3D0u, 0xE0u,  run_set_timer,     NULL, 1 },
    { "timer_int",     0x8000C11Cu, 0x178u, run_timer_int,     NULL, 0 },
    { "si_create",     0x8000E560u, 0x50u,  run_si_create,     NULL, 0 },
    { "si_get",        0x8000E5B0u, 0x44u,  run_si_get,        NULL, 0 },
    { "si_rel",        0x8000E5F4u, 0x2Cu,  run_si_rel,        NULL, 0 },
    { "start_read",    0x800097D0u, 0x84u,  run_start_read,    NULL, 1 },
    { "start_query",   0x80009730u, 0x7Cu,  run_start_query,   NULL, 1 },
    { "get_query",     0x800097ACu, 0x24u,  run_get_query,     NULL, 0 },
    { "fe_startup",    0x8039A2A0u, 0x1A0u, run_fe_startup,    NULL, 0 },
    { "fe_start_text", 0x803A6A28u, 0x128u, run_fe_start_text, NULL, 1 },
    { "fe_title",      0x8038A400u, 0x22Cu, run_fe_title,      NULL, 0 },
    { "fe_pak_check_text", 0x803AF744u, 0x23Cu, run_fe_pak_check_text, NULL, 1 },
    { "fe_after",      0x8038F454u, 0x1F4u, run_fe_after,      NULL, 0 },
    { "fe_after_text", 0x803AE51Cu, 0x110u, run_fe_after_text, NULL, 1 },
    { "fe_row",        0x8038F744u, 0x58u,  run_fe_row,        NULL, 1 },
    { "fe_seq",        0x8038F648u, 0xECu,  run_fe_seq,        NULL, 1 },
    { "fe_menu",       0x80390418u, 0x610u, run_fe_menu,       NULL, 0 },
    { "fe_menu_enter", 0x8038FFD8u, 0x440u, run_fe_menu_enter, NULL, 0 },
    { "fe_menu_update", 0x8038F79Cu, 0x7F4u, run_fe_menu_update, NULL, 0 },
    { "fe_menu_draw3d", 0x803ADDA8u, 0x418u, run_fe_menu_draw3d, NULL, 0 },
    { "fe_menu_screen", 0x803AE1C0u, 0x35Cu, run_fe_menu_screen, NULL, 1 },
    { "title_pos",     0x800A6244u, 0x1C0u, run_title_pos,     NULL, 0 },
    { "obj_create16",  0x8008E398u, 0x28u,  run_obj_create16,  NULL, 1 },
    /* players screen (boot_players.c): implicit interfaces as IPA maps */
    { "fe_players",    0x8039842Cu, 0x70Cu, run_fe_players,
      "80396FA0=s0;80394B00=s0,s1;803968C0=s3;80395E8C=s0;80394DD8=sp+0", 0 },
    { "fe_pl_setup",   0x80397FFCu, 0x430u, run_fe_pl_setup,   "80394B00=s0,s1;80397AD8=sp+0", 0 },
    { "fe_pl_pads",    0x80394834u, 0x190u, run_fe_pl_pads,    NULL, 0 },
    { "fe_pl_rows",    0x80394564u, 0x2D0u, run_fe_pl_rows,    NULL, 0 },
    { "fe_pl_enter",   0x80394B00u, 0x2D8u, run_fe_pl_enter,   NULL, 0, "s0,s1" },
    { "fe_pl_entry",   0x80397AD8u, 0x51Cu, run_fe_pl_entry,   NULL, 0, "sp+0" },
    { "fe_pl_choose",  0x80396FA0u, 0xB38u, run_fe_pl_choose,  NULL, 0, "s0" },
    { "fe_pl_taken",   0x80395E24u, 0x68u,  run_fe_pl_taken,   NULL, 1 },
    { "fe_pl_oth3",    0x80396F44u, 0x5Cu,  run_fe_pl_oth3,    NULL, 1 },
    { "fe_pl_oth4",    0x80396EE8u, 0x5Cu,  run_fe_pl_oth4,    NULL, 1 },
    { "fe_pl_name",    0x803968C0u, 0x618u, run_fe_pl_name,    "80394B00=s0,s1", 0, "s3" },   /* batch 15 final lane F, references/front-end-screens.md */
    { "fe_pl_car",     0x80395E8Cu, 0xA2Cu, run_fe_pl_car,     "80394B00=s0,s1", 0, "s0" },   /* batch 15 final lane F, references/front-end-screens.md */
    { "fe_pl_leave",   0x803949CCu, 0x134u, run_fe_pl_leave,   NULL, 0 },
    { "slots_rel",     0x800D7DC4u, 0xC4u,  run_slots_rel,     "800D7D40=s4", 0 },
    { "slot_rel",      0x800D7D40u, 0x84u,  run_slot_rel,      NULL, 0, "s4" },
    { "fe_mode",       0x80399D10u, 0x53Cu, run_fe_mode,       NULL, 0 },
    { "fe_mode_setup", 0x803998C0u, 0x450u, run_fe_mode_setup, NULL, 0 },
    { "fe_mode_anim",  0x803993ECu, 0x4CCu, run_fe_mode_anim,  NULL, 0 },
    { "fe_mode_en",    0x80399394u, 0x58u,  run_fe_mode_en,    NULL, 1 },
    /* batch 15: thread bodies and the boot spine; they never return (or only when a thread
     * start returns), so their cases end at a stop=ADDR:N (both sides halt at the N-th arrival at ADDR) */
    { "th_entry",      0x80000400u, 0x38u,  run_th_entry,      NULL, 0 },
    { "th_boot_main",  0x800020F0u, 0xB4u,  run_th_boot_main,  NULL, 0 },
    { "th_idle",       0x800021A4u, 0x94u,  run_th_idle,       NULL, 0 },
    { "th_main",       0x80002238u, 0x2C4u, run_th_main,       NULL, 0 },
    { "th_game",       0x800024FCu, 0x44u,  run_th_game,       NULL, 0 },
    { "th_loader",     0x800AC75Cu, 0xC4u,  run_th_loader,     "80097164=fp", 0 },
    { "th_sim",        0x800E7808u, 0x10Cu, run_th_sim,        NULL, 0 },
    { "th_sc_main",    0x8000063Cu, 0x144u, run_th_sc_main,    NULL, 0 },
};
#define NT (int)(sizeof T / sizeof T[0])
static u8 *g_snap, *g_ref;
static int g_child;   /* the forked C run of a case */
static int g_verbose, g_failfast;

/* -f takes a comma-separated list of target names */
static int selected(const char *only, const char *n)
{
    if (!only) return 1;
    size_t l = strlen(n);
    for (const char *q = only; (q = strstr(q, n)); q += l)
        if ((q == only || q[-1] == ',') && (q[l] == 0 || q[l] == ',')) return 1;
    return 0;
}

static Target *find(const char *n)
{
    for (int i = 0; i < NT; i++) if (!strcmp(T[i].name, n)) return &T[i];
    return NULL;
}

static void expand(const char *in, char *out, size_t n)
{
    const char *d = getenv("DUMPS");
    if (!d) d = "dumps";
    const char *p = strstr(in, "${DUMPS}");
    if (p) snprintf(out, n, "%.*s%s%s", (int)(p - in), in, d, p + 8);
    else snprintf(out, n, "%s", in);
}

static int apply_pokes(const char *spec)
{
    char buf[4096]; snprintf(buf, sizeof buf, "%s", spec);
    for (char *t = strtok(buf, ","); t; t = strtok(NULL, ",")) {
        unsigned a, s; unsigned long long v;
        if (sscanf(t, "%x:%u:%llx", &a, &s, &v) != 3) { fprintf(stderr, "bad poke %s\n", t); return -1; }
        u32 p = a & 0x1FFFFFFFu;
        for (unsigned b = 0; b < s; b++) mipsi_mem[p + b] = (u8)(v >> (8 * (s - 1 - b)));
    }
    return 0;
}

/* load=ADDR:FILE[;ADDR:FILE..] (final pass lane A, references/audio-musyx.md): copy a file's bytes into RDRAM at ADDR on both sides
 * (designed DEFLATE streams; relative names are read from $BOOT_LOAD_DIR, ${DUMPS} is expanded). The files are
 * generated at test time (test/gen_cases_inflate.py), never committed. */
static void expand(const char *in, char *out, size_t n);
static int apply_loads(const char *spec)
{
    char buf[4096]; snprintf(buf, sizeof buf, "%s", spec);
    for (char *t = strtok(buf, ";"); t; t = strtok(NULL, ";")) {
        unsigned a; char fn[1024], path[1100];
        if (sscanf(t, "%x:%1023s", &a, fn) != 2) { fprintf(stderr, "bad load %s\n", t); return -1; }
        const char *ld = getenv("BOOT_LOAD_DIR");
        if (fn[0] != '/' && fn[0] != '$' && ld) snprintf(path, sizeof path, "%s/%s", ld, fn); else expand(fn, path, sizeof path);
        FILE *f = fopen(path, "rb");
        if (!f) { printf("SKIP load %s: missing\n", path); return -1; }
        u32 p = a & 0x1FFFFFFFu; int c;
        while ((c = fgetc(f)) != EOF && p < GC_RDRAM_SIZE) mipsi_mem[p++] = (u8)c;
        fclose(f);
    }
    return 0;
}
static const char *g_loads;

/* pre=ENTRY:ADDR[:N] (final pass lane A, references/audio-musyx.md): a ROM-made entry state. Before the comparison the ROM function
 * ENTRY (args= are ITS arguments) runs in mipsi on the loaded state until the N-th arrival at ADDR (default 1);
 * that RDRAM + scratch (the stack frames above) is the snapshot, and the target is called with the registers a0..a3
 * and the stack words sp+16..sp+28 found there, at that sp, on both sides. Like an emulator entry capture, but of a
 * function reached inside a designed run (e.g. inflate_codes with the tables huft_build just built). Stubs are
 * active during the pre-run. */
static const char *g_pre; static u32 g_presp; static int g_pre_n, g_pre_cnt, g_pre_hit;
static int pre_hook(MipsCpu *c, u32 addr, void *user)
{
    (void)c; (void)addr; (void)user;
    if (++g_pre_cnt < g_pre_n) return 0;
    g_pre_hit = 1;
    return 2;
}

static u32 g_args[12]; static int g_nargs, g_isf[12];

/* stub=ADDR[:V0][,...]: the ROM callee at ADDR is replaced by the
 * same stub on BOTH sides (REF runs it in mipsi; CAND reaches it through
 * pp_call -> mipsi): it returns at once with v0 = V0. Used for callees that
 * mipsi cannot run (libultra message queues -> eret) so the function under
 * test is still compared; the callee itself is not under test. */
#define MAXSTUB 40
static u32 g_stub_wa[MAXSTUB], g_stub_wv[MAXSTUB]; static int g_stub_ws[MAXSTUB];
/* ADDR:V0|V1|..|Vn (final pass lane A, references/audio-musyx.md): the k-th call of the stub returns Vk, the last value repeats.
 * The same sequence on both sides (counters reset before REF and before CAND): models a message that another
 * thread posts after k polls of a non-blocking osRecvMesg, so a spin-wait's retry arm is compared. */
#define MAXSEQ 8
static u32 g_stub_seq[MAXSTUB][MAXSEQ]; static int g_stub_nseq[MAXSTUB], g_stub_seqi[MAXSTUB];
static u32 g_stub_v0[MAXSTUB], g_stub_addr[MAXSTUB]; static int g_nstub, g_stub_nargs[MAXSTUB], g_stub_f12[MAXSTUB], g_stub_f14[MAXSTUB], g_stub_noa0[MAXSTUB], g_stub_sregs[MAXSTUB];
/* every stubbed call is logged into RDRAM (0x807FC000.., count at
 * 0x807FBFFC; a page that is zero in every archived dump) on both sides:
 * callee, a0..a3, f12, the first two stack words. The 8 MB compare then
 * also compares the call sequence and arguments of the function under test
 * (its observable behaviour when its only effects are calls). */
#define CALLLOG 0x007FC000u
static void put32(u32 p, u32 v) { mipsi_mem[p] = (u8)(v >> 24); mipsi_mem[p + 1] = (u8)(v >> 16); mipsi_mem[p + 2] = (u8)(v >> 8); mipsi_mem[p + 3] = (u8)v; }
static u32 get32(u32 p) { return (u32)mipsi_mem[p] << 24 | (u32)mipsi_mem[p + 1] << 16 | (u32)mipsi_mem[p + 2] << 8 | mipsi_mem[p + 3]; }
/* title_pos_calc takes host floats: the point (3) and the gfx state (3x3 matrix, position: 12) are read from the image as the ROM reads them (a
 * model record the image was imported from, or the designed scratch words), and the camera point and the two s16 screen coordinates are stored
 * back as the ROM stores them, after the export (g_post: the scratch words of the case, no model record) */
static u32 run_title_pos(const u32 *a)
{
    f32 node[3], gfx[12], cam[3];
    s16 xy[2];
    for (int i = 0; i < 3; i++) node[i] = nat_bits_f32(get32((a[1] & 0x1FFFFFFFu) + 4u * (u32)i));
    for (int i = 0; i < 12; i++) gfx[i] = nat_bits_f32(get32((a[2] & 0x1FFFFFFFu) + 4u * (u32)i));
    title_pos_calc((s32)a[0], node, gfx, a[3] ? cam : NULL, xy);
    g_npost = 0;
    if (a[3])
        for (int i = 0; i < 3; i++) { g_post_at[g_npost] = (a[3] & 0x1FFFFFFFu) + 4u * (u32)i; g_post_val[g_npost++] = nat_f32_bits(cam[i]); }
    g_post_at[g_npost] = a[4] & 0x1FFFFFFFu; g_post_val[g_npost++] = (u32)(u16)xy[0] << 16 | (u16)xy[1];
    return 0;
}
/* The ROM calls the native port leaves out by design: the platform has no counterpart and nothing reads the result (each one is named where it
 * is dropped). The ROM side's stub still returns its V0 and stores its @PADDR, but logs no record of these calls, so the call log compares
 * the calls both sides make. */
static const struct { u32 callee; const char *why; } ORC_DROPPED[] = {
    { 0x800071D0u, "osSetIntMask: the mask pairs around viTickStart (boot_spine.c) and the VI mode build (boot_vi.c)" },
    { 0x80007CA0u, "osWritebackDCache of the built VI mode (boot_vi.c: the native record has no cache)" },
    { 0x80007E80u, "osInitialize (boot_spine.c: no native hardware to initialise)" },
    { 0x800081D0u, "osPiReadIo: the 16-word cartridge header read of boot_main (boot_spine.c)" },
    { 0x80008210u, "osCreatePiManager (boot_spine.c: the PI DMA is a loader call)" },
    { 0x800049F0u, "__setfpcsr: the FCSR write (boot_spine.c: the host FPU)" },
    { 0x80008590u, "bzero: the .bss clears at the entry and after the game code image (boot_spine.c: the native state starts cleared)" },
    { 0x80008460u, "osInvalICache after the game code image (boot_spine.c: the image is host code, the host has no such cache)" },
    { 0x800084E0u, "osInvalDCache after the game code image (the same)" },
};
static int orc_dropped(u32 callee)
{
    for (unsigned i = 0; i < sizeof ORC_DROPPED / sizeof ORC_DROPPED[0]; i++) if (ORC_DROPPED[i].callee == callee) return 1;
    return 0;
}
static int stub_hook(MipsCpu *c, u32 addr, void *user)
{
    u32 n = get32(CALLLOG - 4);
    if (n < 0x1FF && !orc_dropped(addr)) {
        int k = (int)(intptr_t)user, na = g_stub_nargs[k];
        u32 e = CALLLOG + n * 32u, sp = (u32)c->r[29] & 0x1FFFFFFFu;
        put32(e, addr);
        for (int i = g_stub_noa0[k]; i < na && i < 4; i++) put32(e + 4 + 4 * (u32)i, (u32)c->r[4 + i]);
        if (g_stub_f12[k]) put32(e + 20, c->f[12]);
        for (int i = 4; i < na && i < 6; i++) put32(e + 24 + 4 * (u32)(i - 4), sp + 24 <= 0x840000u ? get32(sp + 16 + 4 * (u32)(i - 4)) : 0);
        if (g_stub_f14[k]) put32(e + 28, c->f[14]);   /* flag g: f14 (second float argument) in the last slot */
        put32(CALLLOG - 4, n + 1);
        /* front-end statics: their implicit interface in a
         * second entry, ADDR|1 then s0 (flag a), s1 (b), s3 (c), the caller's
         * outgoing word sp+0 (k); only the flagged ones (the others are
         * whatever the caller's registers held, not an argument) */
        int sr = g_stub_sregs[k];
        if (sr && n + 1 < 0x1FF) {
            u32 e2 = e + 32;
            put32(e2, addr | 1u);
            if (sr & 1) put32(e2 + 4, (u32)c->r[16]);
            if (sr & 2) put32(e2 + 8, (u32)c->r[17]);
            if (sr & 4) put32(e2 + 12, (u32)c->r[19]);
            if (sr & 8) put32(e2 + 16, sp + 4 <= 0x840000u ? get32(sp) : 0);
            if (sr & 16) put32(e2 + 20, (u32)c->r[30]);   /* p: fp (batch 15: the resource loader 0x80097164's input) */
            put32(CALLLOG - 4, n + 2);
        }
    }
    {
        int k = (int)(intptr_t)user;
        if (g_stub_wa[k])
            for (int i = 0; i < g_stub_ws[k]; i++) mipsi_mem[g_stub_wa[k] + (u32)i] = (u8)(g_stub_wv[k] >> (8 * (g_stub_ws[k] - 1 - i)));
    }
    {
        int k = (int)(intptr_t)user;
        u32 v = g_stub_v0[k];
        if (g_stub_nseq[k] > 1) { int i = g_stub_seqi[k]; v = g_stub_seq[k][i < g_stub_nseq[k] ? i : g_stub_nseq[k] - 1]; g_stub_seqi[k]++; }
        c->r[2] = (u64)(s64)(s32)v;
    }
    c->r[3] = 0;   /* v1 too: a stubbed 64-bit return (osGetTime) is V0:0 on both sides */
    return 1;
}
static void set_stubs(const char *spec)
{
    for (int i = 0; i < g_nstub; i++) mipsi_del_hook(g_stub_addr[i]);
    g_nstub = 0;
    if (!spec) return;
    char b[512]; snprintf(b, sizeof b, "%s", spec);
    for (char *q = strtok(b, ","); q && g_nstub < MAXSTUB; q = strtok(NULL, ",")) {
        /* @PADDR.SIZE=VAL (batch 15): the stub also stores VAL (SIZE bytes) at PADDR when called,
         * the same on both sides (a callee's documented side effect the function under test then reads) */
        char *at = strchr(q, '@');
        g_stub_wa[g_nstub] = 0;
        if (at) {
            *at = 0;
            unsigned wa, ws, wv;
            if (sscanf(at + 1, "%x.%u=%x", &wa, &ws, &wv) == 3) { g_stub_wa[g_nstub] = wa & 0x1FFFFFFFu; g_stub_ws[g_nstub] = (int)ws; g_stub_wv[g_nstub] = wv; }
        }
        u32 a = (u32)strtoul(q, NULL, 16) | 0x80000000u;
        char *c = strchr(q, ':');
        if (c && strchr(q, '/') && strchr(q, '/') < c) c = NULL;
        g_stub_addr[g_nstub] = a; g_stub_v0[g_nstub] = c ? (u32)strtoul(c + 1, NULL, 16) : 0;
        g_stub_nseq[g_nstub] = 0;
        if (c) {
            char *e = c;
            do { g_stub_seq[g_nstub][g_stub_nseq[g_nstub]++] = (u32)strtoul(e + 1, &e, 16); } while (*e == '|' && g_stub_nseq[g_nstub] < MAXSEQ);
        }
        /* ADDR[:V0][/N][f][g][x]: log N argument words (a0.., then sp+16, sp+20; x: from a1), f12 (f) and f14 (g) */
        char *sl = strchr(q, '/');
        g_stub_nargs[g_nstub] = sl ? (int)strtoul(sl + 1, NULL, 10) : 0;
        g_stub_f12[g_nstub] = sl && strchr(sl, 'f') != NULL;
        g_stub_f14[g_nstub] = sl && strchr(sl, 'g') != NULL;
        g_stub_noa0[g_nstub] = sl && strchr(sl, 'x') != NULL;   /* x: a0 is not an argument (float first): not logged */
        /* a / b / c / k: also log s0 / s1 / s3 / the caller's word sp+0 (implicit interfaces) */
        g_stub_sregs[g_nstub] = !sl ? 0 : (strchr(sl, 'a') ? 1 : 0) | (strchr(sl, 'b') ? 2 : 0) | (strchr(sl, 'c') ? 4 : 0) | (strchr(sl, 'k') ? 8 : 0) | (strchr(sl, 'p') ? 16 : 0);
        mipsi_set_hook(a, stub_hook, (void *)(intptr_t)g_nstub);
        g_nstub++;
    }
}

/* stop=ADDR[:N] (batch 15): bounded comparison of a function that never returns (a thread
 * body's endless loop, or code that only ends in a blocking call). Each side halts at the N-th arrival at
 * ADDR (default 1), before ADDR runs: the halt is logged into the call log like a stubbed call (ADDR | 2,
 * then K argument registers a0.. for stop=ADDR:N/K; K defaults to the stub's count when ADDR is also
 * stubbed, else 0) and the 8 MB are compared at that point; the return value is not compared. Arrivals before the
 * N-th run ADDR normally (its stub, when it also has one). REF: the hook returns 2 (mipsi halts, fault 2);
 * CAND: the C port's pp_call into ADDR halts the same way and pp_call's fault longjmp ends the C run. A run
 * that ends without reaching the stop, or faults otherwise, is a FAIL / INVALID as usual. */
static u32 g_stop_addr; static int g_stop_n, g_stop_cnt, g_stop_hit, g_stop_stub = -1, g_stop_nargs;
static int stop_hook(MipsCpu *c, u32 addr, void *user)
{
    (void)user;
    if (++g_stop_cnt < g_stop_n)
        return g_stop_stub >= 0 ? stub_hook(c, addr, (void *)(intptr_t)g_stop_stub) : 0;
    u32 n = get32(CALLLOG - 4);
    if (n < 0x1FF) {
        u32 e = CALLLOG + n * 32u;
        put32(e, addr | 2u);
        for (int i = 0; i < g_stop_nargs && i < 4; i++) put32(e + 4 + 4 * (u32)i, (u32)c->r[4 + i]);
        put32(CALLLOG - 4, n + 1);
    }
    g_stop_hit = 1;
    return 2;
}
static void set_stop(const char *spec)
{
    if (g_stop_addr) {
        mipsi_del_hook(g_stop_addr);
        if (g_stop_stub >= 0) mipsi_set_hook(g_stop_addr, stub_hook, (void *)(intptr_t)g_stop_stub);
    }
    g_stop_addr = 0; g_stop_n = 0; g_stop_stub = -1;
    if (!spec) return;
    g_stop_addr = (u32)strtoul(spec, NULL, 16) | 0x80000000u;
    const char *c = strchr(spec, ':');
    g_stop_n = c ? atoi(c + 1) : 1;
    const char *sl = strchr(spec, '/');
    g_stop_nargs = sl ? atoi(sl + 1) : 0;
    for (int i = 0; i < g_nstub; i++) if (g_stub_addr[i] == g_stop_addr) { g_stop_stub = i; if (!sl) g_stop_nargs = g_stub_nargs[i]; }
    mipsi_set_hook(g_stop_addr, stop_hook, NULL);
}

/* The C side of the stubs (game/boot/test/gen_oracle_stubs.py). The native C calls its callees directly, not through mipsi, so the sources
 * under test are compiled from copies in which every call of a symbol of a stub / stop address goes to orc_stub_<symbol> (orc_stubs_gen.c):
 * it fills an OrcCall with the argument words as the ROM's stub logs them (a0..a3 then sp+16, sp+20; a pointer as its N64 address, a float as
 * its bits; the implicit interface s0 / s1 / s3 / s4 / the caller's sp+0 / fp of a front-end static) and calls orc_stub_enter. When the case
 * stubs that address, orc_stub_enter does what stub_hook does on the ROM side (the call log record(s), the @PADDR store through the native
 * state, V0 or the next value of the sequence) and returns 1; at the N-th arrival at a stop=ADDR:N it logs the stop record and ends the C run
 * (longjmp), as stop_hook halts mipsi; otherwise it returns 0 and the stub runs the real callee. The log is kept in g_clog (the call log
 * page of the case's snapshot, then the C run's records) and written over the exported image, so the 8 MB compare compares it with the ROM's. */
typedef struct { u32 addr, nw; u32 w[8]; u32 f12, f14; u32 s0, s1, s3, s4, sp0, fp; } OrcCall;
#define CLOG_BYTES (4u + 0x200u * 32u)
static u8 g_clog[CLOG_BYTES];   /* phys CALLLOG - 4 .. : the count, then the records */
static u32 clog_get(u32 p) { p -= CALLLOG - 4; return (u32)g_clog[p] << 24 | (u32)g_clog[p + 1] << 16 | (u32)g_clog[p + 2] << 8 | g_clog[p + 3]; }
static void clog_put(u32 p, u32 v) { p -= CALLLOG - 4; g_clog[p] = (u8)(v >> 24); g_clog[p + 1] = (u8)(v >> 16); g_clog[p + 2] = (u8)(v >> 8); g_clog[p + 3] = (u8)v; }
static u32 g_orc_unplaced;   /* pointer arguments the map could not place (logged as 0) */
u32 orc_n64(const void *p)
{
    if (!p) return 0;
    nat_map_peek(1);
    u32 n = nat_map_n64(p);
    nat_map_peek(0);
    if (!n) g_orc_unplaced++;
    return n;
}
/* A pointer argument that points at a local of the C run (a cell of the function under test's stack frame, OSMesg *msg): the ROM's call passes its
 * own stack cell there, an address in the ROM function's frame below the case's entry sp. The cells of the cases, by target, callee and argument,
 * as offsets from the entry sp (the ROM's frame layout). */
static const struct { const char *target; u32 callee; int arg; u32 a0; s32 off; } ORC_STACK_ARGS[] = {   /* a0: the call's first word (0: any) */
    { "main_cmd", 0x80007270u, 1, 0, -0x4 },                /* osRecvMesg's message cell: __scMainCmd's */
    { "lock_take", 0x80007270u, 1, 0x8002F190u, -0x4 },     /* the decompressor lock's take (natively the message is discarded: NULL) */
    { "si_get", 0x80007270u, 1, 0x80037C98u, -0x4 },        /* __osSiGetAccess (NULL natively) */
    { "start_read", 0x80007270u, 1, 0x80037C98u, -0x24 },   /* osContStartReadData: the SI access take of its __osSiGetAccess (inlined natively) */
    { "start_query", 0x80007270u, 1, 0x80037C98u, -0x24 },  /* osContStartQuery: the same */
    { "res_request", 0x80007270u, 1, 0x80035440u, -0x2C },  /* bsp_resource_request: the loader lock's take */
    { "th_sc_main", 0x80007270u, 1, 0x8002E928u, -0x4 },     /* __scMain's message cell (the interrupt queue) */
    { "pad_read", 0x80007270u, 1, 0x801497D0u, -0x2C },      /* bsp_pad_read: the Controller Pak lock's take */
    { "fe_menu_draw3d", 0x800B71A0u, 0, 0, -0x34 },          /* the main menu's text buffer: text_center_x */
    { "fe_menu_draw3d", 0x800B71D4u, 2, 0, -0x34 },          /* text_draw */
    { "fe_menu_draw3d", 0x800B4360u, 0, 0, -0x34 },          /* text_sprintf */
    { "fe_menu_enter", 0x8008E06C, 1, 0, -0xC },              /* scene_node_color_set's colour word: the main menu style (fe_menu_enter's cell) */
    { "fe_pl_entry", 0x800B24EC, 1, 0, -0xA },                /* MBOX_FindTexture_Err's id cell (natively in bind_text) */
    { "fe_pl_entry", 0x8008E06C, 1, 0, -0x4 },                /* the panel's colour word */
    { "fe_mode_setup", 0x800B24EC, 1, 0, -0x12 },             /* MBOX_FindTexture_Err's id cell */
    { "fe_mode_anim", 0x800B24EC, 1, 0, -0x2A },
    { "fe_menu_update", 0x800B24EC, 1, 0, -0x22 },            /* MBOX_FindTexture_Err's id cell (natively in bind_text) */              /* MBOX_FindTexture_Err's id cell (natively in bind_text) */
    { "fe_mode_setup", 0x8008E06C, 1, 0, -0xC },              /* the mode screen's colour word */
    { "fe_menu_enter", 0x800B24EC, 1, 0, -0x12 },             /* MBOX_FindTexture_Err's id cell (natively in bind_text) */
    { "fe_menu_screen@fe_menu_draw_3d", 0x800B71A0u, 0, 0, -0xF4 },   /* fe_menu_draw_3d's buffer below fe_menu_draw's frame */
    { "fe_menu_screen@fe_menu_draw_3d", 0x800B71D4u, 2, 0, -0xF4 },
    { "fe_menu_screen@fe_menu_draw_3d", 0x800B4360u, 0, 0, -0xF4 },
    { "fe_menu_screen", 0x800B71A0u, 0, 0, -0x34 },
    { "fe_menu_screen", 0x800B71D4u, 2, 0, -0x34 },
    { "fe_menu_screen", 0x800B4360u, 0, 0, -0x34 },
    { "pad_read", 0x80007270u, 1, 0x80035458u, -0x4 },       /* its SI event message cell */
    { "th_main", 0x800005D4u, 1, 0x8002E8E8u, -0x20 },       /* the main thread's scheduler client (natively a static record) */
    { "th_main", 0x80007270u, 1, 0x8002ECF8u, -0x24 },       /* its message cell (the frame request queue) */
    { "th_sim", 0x800005D4u, 1, 0x8002E8E8u, -0x8 },         /* the simulation thread's scheduler client */
    { "th_sim", 0x80007270u, 1, 0x8017A498u, -0xC },         /* its message cell */
    { "th_loader", 0x80007270u, 1, 0x80156BB0u, -0x4 },      /* the loader thread's message cell (NULL natively) */
};
/* Pointer arguments the native call passes as NULL where the ROM passes a fixed buffer of its own (callee, argument, the call's first word -> the ROM's word):
 * the native threads run on host stacks (osCreateThread's and osCreateScheduler's stack top is NULL natively), and the game code image places itself at its
 * link address (boot_spine.c inflate_rom_to). */
static const struct { u32 callee; int arg; u32 a0, word; } ORC_NULL_ARGS[] = {
    { 0x80006F30u, 4, 0x80034BA0u, 0x8002F7F0u },   /* osCreateThread: the idle thread's stack top (boot_main) */
    { 0x80006F30u, 4, 0x80034D50u, 0x80030AB0u },   /* the main thread's (the idle thread) */
    { 0x80006F30u, 4, 0x80034690u, 0x80030150u },   /* the loader thread's (the main thread) */
    { 0x80006F30u, 4, 0x80034840u, 0x800326D0u },   /* the simulation thread's (the main thread) */
    { 0x80006F30u, 4, 0x800344E0u, 0x80031D70u },   /* the game thread's (the main thread) */
    { 0x80006F30u, 4, 0x80034F00u, 0x800339F0u },   /* the sound command thread's (voice_manager_start; state_native.c dc_kthreads) */
    { 0x80000450u, 1, 0x8002E8E8u, 0x800344E0u },   /* osCreateScheduler: the scheduler thread's stack top (the main thread; state_native.c DC_SCHED_STACK) */
    { 0x80006814u, 1, 0x00B0CB10u, 0x80086A50u },   /* inflate_rom: the game code image's link address (the main thread) */
};
static const char *g_cur_target; static uintptr_t g_cstack_hi; static u32 g_entry_sp;
const char *orc_caller;   /* the C function whose call reached the stub (orc_stubs_gen.c sets it): an entry "@function" matches it, any target */
/* "TARGET", or "TARGET@CALLER": the case's target, and the C function whose call it is */
static int orc_target_match(const char *e)
{
    const char *at = strchr(e, '@');
    size_t tl = at ? (size_t)(at - e) : strlen(e);
    if (strlen(g_cur_target) != tl || strncmp(e, g_cur_target, tl)) return 0;
    return !at || (orc_caller && !strcmp(at + 1, orc_caller));
}
static int orc_stack_arg(u32 callee, int arg, u32 w0, u32 *n64)
{
    for (unsigned i = 0; i < sizeof ORC_STACK_ARGS / sizeof ORC_STACK_ARGS[0]; i++)
        if (ORC_STACK_ARGS[i].callee == callee && ORC_STACK_ARGS[i].arg == arg && (!ORC_STACK_ARGS[i].a0 || ORC_STACK_ARGS[i].a0 == w0)
            && g_cur_target && orc_target_match(ORC_STACK_ARGS[i].target)) {
            *n64 = g_entry_sp + (u32)ORC_STACK_ARGS[i].off;
            return 1;
        }
    return 0;
}
typedef struct { const void *fn; unsigned addr; } OrcFnWord;
extern const OrcFnWord *const orc_fn_tables[];   /* orc_stubs_gen.c: the functions of the sources with a ROM address */
u32 dc_platform_n64(const void *p);              /* state_native.c: a platform object's original address (a queue, a thread record), else 0 */
u32 dc_kqueue_buf(u32 n64);                      /* state_native.c: the original's slot buffer of a queue of its table */
static u32 orc_map(const void *p)
{
    uintptr_t q = (uintptr_t)p;
    u32 n;
    if (q <= 0xFFFFFFFFu) return (u32)q;            /* NULL, or a scalar in a pointer argument (an OSMesg that is a number), as the state module's message words */
    for (const OrcFnWord *const *t = orc_fn_tables; *t; t++)
        for (const OrcFnWord *f = *t; f->fn; f++) if (f->fn == p) return f->addr;
    if ((n = dc_platform_n64(p)) != 0) return n;
    if ((uintptr_t)p >= (uintptr_t)__builtin_frame_address(0) && (uintptr_t)p < g_cstack_hi) return 0;   /* a local of the C run: no address */
    nat_map_peek(1);
    n = nat_map_n64(p);
    nat_map_peek(0);
    return n;
}
u32 orc_arg_n64(const void *p, u32 callee, int arg, u32 w0)
{
    u32 n = orc_map(p);
    if (n) return n;
    /* no address: the C's own cell, a static native record (a scheduler client) or NULL where the ROM passes a cell of its frame (a lock's take discards
     * the message natively) */
    if (orc_stack_arg(callee, arg, w0, &n)) return n;
    if (!p)
        for (unsigned i = 0; i < sizeof ORC_NULL_ARGS / sizeof ORC_NULL_ARGS[0]; i++)
            if (ORC_NULL_ARGS[i].callee == callee && ORC_NULL_ARGS[i].arg == arg && ORC_NULL_ARGS[i].a0 == w0) return ORC_NULL_ARGS[i].word;
    if (p && callee == 0x80006A00u && arg == 1 && (n = dc_kqueue_buf(w0)) != 0) return n;   /* osCreateMesgQueue: the queue's slot buffer */
    if (p) g_orc_unplaced++;
    return 0;
}
/* The native locks (game/native/nat_locks.c, the ids of native/nat_lock_ids.h): the ROM's take is osRecvMesg(queue, &cell, OS_MESG_BLOCK), its give
 * osSendMesg(queue, 0, OS_MESG_NOBLOCK), and the Controller Pak lock's creation osCreateMesgQueue(queue, slot, 1) then its give. The stubs the sources'
 * calls go to (gen_oracle_stubs.py CUSTOM) log those calls on the lock's queue and run the real lock otherwise. */
#include "native/nat_lock_ids.h"
void nat_lock_take(NatLockId id);
void nat_lock_give(NatLockId id);
void nat_lock_create(NatLockId id);
void *nat_si_queue(void); void nat_si_queue_create(void); void *nat_heap_lock(void); void *nat_text_lock(void); void *nat_snd_lock(void); void *nat_input_lock(void);
int orc_stub_enter(const OrcCall *c, u32 *v0);
static void *orc_lock_queue(NatLockId id)
{
    switch (id) {
    case NAT_LOCK_SOUND: return nat_snd_lock();
    case NAT_LOCK_HEAP: return nat_heap_lock();
    case NAT_LOCK_PAK: return nat_si_queue();
    case NAT_LOCK_FONT: return nat_text_lock();
    case NAT_LOCK_INPUT: return nat_input_lock();
    default: return NULL;
    }
}
void orc_stub_nat_lock_take(NatLockId id)
{
    OrcCall c; u32 v0;
    memset(&c, 0, sizeof c); c.addr = 0x80007270u;
    c.w[0] = dc_platform_n64(orc_lock_queue(id)); c.w[1] = orc_arg_n64(NULL, c.addr, 1, c.w[0]); c.w[2] = 1;
    if (!orc_stub_enter(&c, &v0)) nat_lock_take(id);
}
void orc_stub_nat_lock_give(NatLockId id)
{
    OrcCall c; u32 v0;
    memset(&c, 0, sizeof c); c.addr = 0x800075E0u;
    c.w[0] = dc_platform_n64(orc_lock_queue(id));
    if (!orc_stub_enter(&c, &v0)) nat_lock_give(id);
}
void orc_stub_nat_lock_create(NatLockId id)
{
    OrcCall c; u32 v0;
    if (id != NAT_LOCK_PAK) { nat_lock_create(id); return; }
    memset(&c, 0, sizeof c); c.addr = 0x80006A00u;
    c.w[0] = dc_platform_n64(nat_si_queue()); c.w[1] = dc_kqueue_buf(c.w[0]); c.w[2] = 1;
    if (!orc_stub_enter(&c, &v0)) nat_si_queue_create();
    c.addr = 0x800075E0u; c.w[1] = 0; c.w[2] = 0;
    if (!orc_stub_enter(&c, &v0)) nat_lock_give(NAT_LOCK_PAK);   /* the creator's give of the one token */
}
/* text_printf natively takes its conversions as an argument list (render/rdl_text.h RdlArg: 'i' an integer, 'p' a pointer; 0 ends it); the ROM's call
 * passes them as the o32 words after the format (a3, sp+16, ..) */
typedef struct { char k; union { s32 i; const void *p; } v; } RdlArgO;
void pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArgO *args);
void orc_stub_pp_text_printf(s32 x, s32 y, const u8 *fmt, const RdlArgO *args)
{
    OrcCall c; u32 v0;
    memset(&c, 0, sizeof c); c.addr = 0x800BE9E8u;
    c.w[0] = (u32)x; c.w[1] = (u32)y; c.w[2] = orc_arg_n64(fmt, c.addr, 2, c.w[0]);
    for (u32 i = 0; args && args[i].k && 3 + i < 8; i++) c.w[3 + i] = args[i].k == 'p' ? orc_map(args[i].v.p) : (u32)args[i].v.i;
    if (!orc_stub_enter(&c, &v0)) pp_text_printf(x, y, fmt, args);
}
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArgO *args);
s32 orc_stub_pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArgO *args)   /* text_sprintf: the same argument list after the format */
{
    OrcCall c; u32 v0;
    memset(&c, 0, sizeof c); c.addr = 0x800B4360u;
    c.w[0] = orc_arg_n64(dst, c.addr, 0, 0); c.w[1] = orc_arg_n64(fmt, c.addr, 1, c.w[0]);
    for (u32 i = 0; args && args[i].k && 2 + i < 8; i++) c.w[2 + i] = args[i].k == 'p' ? orc_map(args[i].v.p) : (u32)args[i].v.i;
    if (orc_stub_enter(&c, &v0)) return (s32)v0;
    return pp_text_sprintf(dst, fmt, args);
}
/* nat_heap_alloc_records (native/nat_heap.c): the ROM's heap_alloc(heap, count * stride); a stubbed allocation's records are the model's records at the
 * word the stub returns (a designed block, 0x807F0400) */
void *nat_heap_alloc_records(void *h, s32 sid, u32 count, u32 n64_stride);
void *nat_obj_records_at(s32 sid, u32 n64, u32 count, u32 stride);
void *orc_stub_nat_heap_alloc_records(void *h, s32 sid, u32 count, u32 n64_stride)
{
    OrcCall c; u32 v0;
    memset(&c, 0, sizeof c); c.addr = 0x80097470u;
    c.w[0] = orc_map(h); c.w[1] = count * n64_stride;
    if (orc_stub_enter(&c, &v0)) return v0 >= 0x80000000u && v0 < 0x80800000u ? nat_obj_records_at(sid, v0, count, n64_stride) : NULL;
    return nat_heap_alloc_records(h, sid, count, n64_stride);
}
static void orc_log(const OrcCall *c, int k)
{
    u32 n = clog_get(CALLLOG - 4);
    if (n >= 0x1FF) return;
    int na = g_stub_nargs[k];
    u32 e = CALLLOG + n * 32u;
    clog_put(e, c->addr);
    for (int i = g_stub_noa0[k]; i < na && i < 4; i++) clog_put(e + 4 + 4 * (u32)i, c->w[i]);
    if (g_stub_f12[k]) clog_put(e + 20, c->f12);
    for (int i = 4; i < na && i < 6; i++) clog_put(e + 24 + 4 * (u32)(i - 4), c->w[i]);
    if (g_stub_f14[k]) clog_put(e + 28, c->f14);
    clog_put(CALLLOG - 4, n + 1);
    int sr = g_stub_sregs[k];
    if (sr && n + 1 < 0x1FF) {
        u32 e2 = e + 32;
        clog_put(e2, c->addr | 1u);
        if (sr & 1) clog_put(e2 + 4, c->s0);
        if (sr & 2) clog_put(e2 + 8, c->s1);
        if (sr & 4) clog_put(e2 + 12, c->s3);
        if (sr & 8) clog_put(e2 + 16, c->sp0);
        if (sr & 16) clog_put(e2 + 20, c->fp);
        clog_put(CALLLOG - 4, n + 2);
    }
}
static int orc_stub_do(const OrcCall *c, int k, u32 *v0)
{
    orc_log(c, k);
    if (g_stub_wa[k])
        for (int i = 0; i < g_stub_ws[k]; i++) {   /* byte by byte, through the word of the native state that holds it */
            u32 a = 0x80000000u | (g_stub_wa[k] + (u32)i), sh = 8u * (3u - (a & 3u));
            u32 w = nat_peek_u32(a & ~3u);
            nat_poke_u32(a & ~3u, (w & ~(0xFFu << sh)) | (u32)(u8)(g_stub_wv[k] >> (8 * (g_stub_ws[k] - 1 - i))) << sh);
        }
    u32 v = g_stub_v0[k];
    if (g_stub_nseq[k] > 1) { int i = g_stub_seqi[k]; v = g_stub_seq[k][i < g_stub_nseq[k] ? i : g_stub_nseq[k] - 1]; g_stub_seqi[k]++; }
    *v0 = v;
    return 1;
}
static int g_orc_live;   /* the function under test is running (the state module's set-up calls before it are not the case's calls) */
int orc_stub_enter(const OrcCall *c, u32 *v0)
{
    if (!g_child || !g_orc_live) return 0;
    if (g_stop_addr && c->addr == g_stop_addr) {
        if (++g_stop_cnt < g_stop_n) return g_stop_stub >= 0 ? orc_stub_do(c, g_stop_stub, v0) : 0;
        u32 n = clog_get(CALLLOG - 4);
        if (n < 0x1FF) {
            u32 e = CALLLOG + n * 32u;
            clog_put(e, c->addr | 2u);
            for (int i = 0; i < g_stop_nargs && i < 4; i++) clog_put(e + 4 + 4 * (u32)i, c->w[i]);
            clog_put(CALLLOG - 4, n + 1);
        }
        g_stop_hit = 1;
        snprintf(pp_fault_msg, sizeof pp_fault_msg, "stop at %08X", c->addr);
        longjmp(*pp_fault_jmp, 1);
    }
    for (int k = 0; k < g_nstub; k++)
        if (g_stub_addr[k] == c->addr) return orc_stub_do(c, k, v0);
    return 0;
}

static void orc_prepare_args(const Target *t)
{
    g_timer_arg = NULL;
    if (!strcmp(t->name, "insert_timer") || !strcmp(t->name, "set_timer")) g_timer_arg = dc_timer_object(mipsi_mem, g_args[0]);
}
static void case_run(Target *t, const char *dump, const char *pokes, int lineno)
{
    char path[1024]; expand(dump, path, sizeof path);
    memset(mipsi_mem, 0, PP_MEM_SIZE);
    if (strlen(path) > 3 && !strcmp(path + strlen(path) - 3, ".gz")) {
        /* gzip'd emulator dump (game/frontend/fixtures): unpack once next to the oracle binary */
        static char cache[1100];
        const char *b = strrchr(path, '/');
        snprintf(cache, sizeof cache, "%s/%s", getenv("BOOT_ORACLE_CACHE") ? getenv("BOOT_ORACLE_CACHE") : "/tmp", b ? b + 1 : path);
        cache[strlen(cache) - 3] = 0;
        FILE *cf = fopen(cache, "rb");
        if (!cf) {
            gzFile z = gzopen(path, "rb");
            if (z) {
                u8 *buf = malloc(GC_RDRAM_SIZE);
                int got = gzread(z, buf, GC_RDRAM_SIZE);
                gzclose(z);
                FILE *o = fopen(cache, "wb");
                if (o && got == (int)GC_RDRAM_SIZE) fwrite(buf, 1, GC_RDRAM_SIZE, o);
                if (o) fclose(o);
                free(buf);
            }
        } else fclose(cf);
        snprintf(path, sizeof path, "%s", cache);
    }
    if (gc_rdram_load_dump(path) != (long)GC_RDRAM_SIZE) { printf("SKIP %s line %d: %s missing\n", t->name, lineno, path); return; }
    if (pokes && apply_pokes(pokes)) return;
    if (g_loads && apply_loads(g_loads)) return;
    g_presp = 0;
    if (g_pre) {
        unsigned ent, at; int n = 1;
        if (sscanf(g_pre, "%x:%x:%d", &ent, &at, &n) < 2) { printf("FAIL bad pre= line %d\n", lineno); t->fail++; return; }
        ent |= 0x80000000u; at |= 0x80000000u;
        MipsCpu c0; mipsi_init(&c0);
        u32 sp0 = PP_STACK_TOP_N64 - 0x800;
        c0.r[29] = (u64)(s64)(s32)sp0;
        for (int i = 0; i < g_nargs && i < 4; i++) c0.r[4 + i] = (u64)(s64)(s32)g_args[i];
        for (int i = 4; i < g_nargs; i++) put32((sp0 & 0x1FFFFFFFu) + 16 + 4 * (u32)(i - 4), g_args[i]);
        g_pre_n = n; g_pre_cnt = 0; g_pre_hit = 0;
        mipsi_set_hook(at, pre_hook, NULL);
        mipsi_call(&c0, ent, 400000000ull);
        mipsi_del_hook(at);
        for (int i = 0; i < g_nstub; i++) if (g_stub_addr[i] == at) mipsi_set_hook(at, stub_hook, (void *)(intptr_t)i);
        if (!g_pre_hit) { t->invalid++; printf("INVALID %s line %d: pre-run did not reach %08X (%s)\n", t->name, lineno, at, c0.fault_msg); return; }
        g_presp = (u32)c0.r[29];
        for (int i = 0; i < 4; i++) g_args[i] = (u32)c0.r[4 + i];
        for (int i = 4; i < 8; i++) g_args[i] = get32((g_presp & 0x1FFFFFFFu) + 16 + 4 * (u32)(i - 4));
        g_nargs = 8; memset(g_isf, 0, sizeof g_isf);
        memset(g_stub_seqi, 0, sizeof g_stub_seqi);
    }
    memcpy(g_snap, mipsi_mem, PP_MEM_SIZE);

    /* REF */
    MipsCpu c; mipsi_init(&c);
    u32 sp = g_presp ? g_presp : PP_STACK_TOP_N64 - 0x800;
    c.r[29] = (u64)(s64)(s32)sp;
    for (int i = 0; i < g_nargs; i++) {
        if (i == 0 && g_isf[0]) c.f[12] = g_args[0];
        else if (i == 1 && g_isf[0] && g_isf[1]) c.f[14] = g_args[1];
        if (i < 4) c.r[4 + i] = (u64)(s64)(s32)g_args[i];
        else { u32 o = (sp & 0x1FFFFFFFu) + 16 + 4 * (u32)(i - 4);
               mipsi_mem[o] = (u8)(g_args[i] >> 24); mipsi_mem[o + 1] = (u8)(g_args[i] >> 16);
               mipsi_mem[o + 2] = (u8)(g_args[i] >> 8); mipsi_mem[o + 3] = (u8)g_args[i]; }
    }
    if (t->argregs) {
        static const char *RN[32] = { "zero","at","v0","v1","a0","a1","a2","a3","t0","t1","t2","t3","t4","t5","t6","t7",
                                      "s0","s1","s2","s3","s4","s5","s6","s7","t8","t9","k0","k1","gp","sp","fp","ra" };
        for (int r = 4; r < 8; r++) c.r[r] = 0;
        char m[200]; snprintf(m, sizeof m, "%s", t->argregs);
        int i = 0;
        for (char *tok = strtok(m, ","); tok && i < g_nargs; tok = strtok(NULL, ","), i++) {
            if (!strncmp(tok, "sp+", 3)) { put32((sp & 0x1FFFFFFFu) + (u32)strtoul(tok + 3, 0, 0), g_args[i]); continue; }
            for (int r = 0; r < 32; r++) if (!strcmp(tok, RN[r])) c.r[r] = (u64)(s64)(s32)g_args[i];
        }
    }
    mipsi_cov = t->cov; mipsi_cov_lo = t->addr; mipsi_cov_n = t->size;  /* bytes */
    g_stop_cnt = 0; g_stop_hit = 0; memset(g_stub_seqi, 0, sizeof g_stub_seqi);
    int rr = mipsi_call(&c, t->addr, 400000000ull);
    mipsi_cov = NULL; mipsi_cov_n = 0;
    int ref_stopped = g_stop_hit;
    if (rr && ref_stopped && c.fault == 2) rr = 0;        /* halted at the stop (stop=ADDR:N) */
    if (rr) { t->invalid++; printf("INVALID %s line %d: REF fault %s\n", t->name, lineno, c.fault_msg); return; }
    memcpy(g_ref, mipsi_mem, PP_MEM_SIZE);
    u32 ref_v0 = t->retcmp == 2 ? c.f[0] : (u32)c.r[2];   /* retcmp 2: f32 result in f0 */
    long changed = 0;
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++) changed += g_ref[i] != g_snap[i];

    /* CAND: in a forked child (a fault or the time limit inside the native kernel leaves its locks and threads as they were; the next case starts
     * from the parent's state). The child prints the case's lines and exits 0 when it passed */
    fflush(stdout);
    pid_t pid = getenv("ORC_NOFORK") ? 0 : fork();   /* ORC_NOFORK=1 (a debugger on one case): the C run in this process, which ends after it */
    if (pid > 0) {
        int st = 0;
        waitpid(pid, &st, 0);
        if (WIFEXITED(st) && WEXITSTATUS(st) == 0) {
            t->pass++; t->changed += changed; if (changed) t->writes++;
            if (t->retcmp) { if (t->nret++ && ref_v0 != t->ret0) t->rvary = 1; if (t->nret == 1) t->ret0 = ref_v0; }
        } else {
            t->fail++;
            if (!WIFEXITED(st)) printf("FAIL %s line %d (%s): the C run ended with signal %d\n", t->name, lineno, dump, WTERMSIG(st));
        }
        return;
    }
    g_child = 1;
    memcpy(mipsi_mem, g_snap, PP_MEM_SIZE);
    pp_sp_set_n64(g_presp ? g_presp : PP_STACK_TOP_N64 - 0x800);
    jmp_buf jb; pp_fault_jmp = &jb;
    int cf = 0;
    volatile u32 c_v0 = 0;
    g_stop_cnt = 0; g_stop_hit = 0; memset(g_stub_seqi, 0, sizeof g_stub_seqi);
    memcpy(g_clog, g_snap + CALLLOG - 4, CLOG_BYTES); g_npost = 0; g_npostb = 0;      /* the call log of the C run starts as the snapshot's (a pre= run logs too) */
    g_cur_target = t->name; g_entry_sp = g_presp ? g_presp : PP_STACK_TOP_N64 - 0x800; g_cstack_hi = (uintptr_t)__builtin_frame_address(0);
    if (setjmp(jb) == 0) {
        alarm(CAND_SECONDS);
        /* the native state of the image (a fault while it is made is a C fault of the case too) */
        dc_native_import(mipsi_mem, pp_scratch);
        native_prepare();
        dc_sched_objects_from_image(mipsi_mem);
        dc_vi_objects_from_image(mipsi_mem);
        dc_designed_objects_from_image(mipsi_mem);
        dc_timers_from_image(mipsi_mem);
        orc_prepare_args(t);
        dc_timers_snap();
        g_orc_live = 1;
        c_v0 = t->run(g_args);
    } else cf = 1;
    g_orc_live = 0;
    alarm(0);
    int cand_stopped = g_stop_hit;
    if (cf && cand_stopped) cf = 0;                         /* the C run halted at the stop */
    if (!cf) {
        jmp_buf jx; pp_fault_jmp = &jx;                     /* a fault of the export is a C fault of the case */
        if (setjmp(jx) == 0) dc_native_export(mipsi_mem, pp_scratch); else cf = 1;
    }
    pp_fault_jmp = NULL;
    memcpy(mipsi_mem + CALLLOG - 4, g_clog, CLOG_BYTES);
    if (!cf) for (int i = 0; i < g_npost; i++) put32(g_post_at[i], g_post_val[i]);
    if (!cf) for (int i = 0; i < g_npostb; i++) mipsi_mem[g_postb_at[i]] = g_postb_val[i];
    if (g_verbose && g_orc_unplaced) printf("  note %s line %d: %u pointer arguments of stubbed calls had no N64 address (logged 0)\n", t->name, lineno, g_orc_unplaced);
    long nd = 0; u32 first = 0;
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++) if (mipsi_mem[i] != g_ref[i]) { if (!nd) first = i; nd++; }
    if (ref_stopped != cand_stopped && !nd) nd = 1;       /* one side reached the stop, the other did not */
    int rvd = !cf && !ref_stopped && g_nargs >= 0 && t->retcmp && c_v0 != ref_v0;
    if (!cf && nd == 0 && !rvd) {
        t->pass++; t->changed += changed; if (changed) t->writes++;
        if (t->retcmp) { if (t->nret++ && ref_v0 != t->ret0) t->rvary = 1; if (t->nret == 1) t->ret0 = ref_v0; }
        if (g_verbose) printf("  ok   %s line %d: ROM changed %ld bytes, %llu ROM insns\n", t->name, lineno, changed, c.icount);
        fflush(stdout); _exit(0);
    } else {
        t->fail++;
        if (rvd) printf("FAIL %s line %d: return value ref 0x%08X c 0x%08X\n", t->name, lineno, ref_v0, c_v0);
        if (!nd && !cf) { fflush(stdout); _exit(1); }
        printf("FAIL %s line %d (%s%s%s): %s%ld bytes differ, first 0x%08X snap/ref/c %02X/%02X/%02X\n", t->name, lineno, dump,
               pokes ? " " : "", pokes ? pokes : "", cf ? "C fault: " : "", nd, 0x80000000u | first,
               g_snap[first], g_ref[first], mipsi_mem[first]);
        if (cf) printf("    %s\n", pp_fault_msg);
        if (getenv("ORC_LOG")) {   /* ORC_LOG=1: both call logs, record by record */
            u32 nr = get32(CALLLOG - 4), nc = (u32)g_ref[CALLLOG - 4] << 24 | (u32)g_ref[CALLLOG - 3] << 16 | (u32)g_ref[CALLLOG - 2] << 8 | g_ref[CALLLOG - 1];
            for (u32 r = 0; r < (nr > nc ? nr : nc) && r < 0x1FF; r++) {
                printf("    log %2u ref", r);
                for (u32 j = 0; j < 8; j++) { u32 o = CALLLOG + 32 * r + 4 * j; printf(" %08X", (u32)g_ref[o] << 24 | (u32)g_ref[o + 1] << 16 | (u32)g_ref[o + 2] << 8 | g_ref[o + 3]); }
                printf("\n           c  ");
                for (u32 j = 0; j < 8; j++) printf(" %08X", get32(CALLLOG + 32 * r + 4 * j));
                printf("\n");
            }
        }
        int shown = 0; u32 last = 0xFFFFFFFF;
        int maxshow = getenv("ORC_DIFFS") ? 1 << 30 : 12;   /* ORC_DIFFS=1: every differing word */
        for (u32 i = 0; i < GC_RDRAM_SIZE && shown < maxshow; i++)
            if (mipsi_mem[i] != g_ref[i] && (i & ~3u) != last) {
                last = i & ~3u;
                printf("    %08X snap %02X%02X%02X%02X ref %02X%02X%02X%02X c %02X%02X%02X%02X\n", 0x80000000u | last,
                       g_snap[last], g_snap[last + 1], g_snap[last + 2], g_snap[last + 3],
                       g_ref[last], g_ref[last + 1], g_ref[last + 2], g_ref[last + 3],
                       mipsi_mem[last], mipsi_mem[last + 1], mipsi_mem[last + 2], mipsi_mem[last + 3]);
                shown++;
            }
    }
    fflush(stdout);
    _exit(1);
}

/* no store outside the stack and no call in [addr, addr+size) */
static int pure_rom(const Target *t)
{
    for (u32 o = t->addr & 0x1FFFFFFFu, e = o + t->size; o < e; o += 4) {
        u32 w = (u32)g_snap[o] << 24 | (u32)g_snap[o + 1] << 16 | (u32)g_snap[o + 2] << 8 | g_snap[o + 3];
        u32 op = w >> 26, base = (w >> 21) & 31;
        if ((op >= 0x28 && op <= 0x2F) || op == 0x38 || op == 0x39 || op == 0x3C || op == 0x3D || op == 0x3F)
            if (base != 29) return 0;                                   /* store, not sp-relative */
        if (op == 3 || (op == 0 && (w & 0x3F) == 9)) return 0;          /* jal / jalr */
        if (op == 2) { u32 tg = 0x80000000u | (o & 0xF0000000u) | ((w & 0x03FFFFFFu) << 2);
                       if (tg < t->addr || tg >= t->addr + t->size) return 0; }   /* j out */
    }
    return 1;
}

/* conditional branches in [addr, addr+size): opcode classes of MIPS III */
static int is_cond_branch(u32 w)
{
    u32 op = w >> 26, rt = (w >> 16) & 31;
    if (op == 1) return rt <= 3 || (rt >= 16 && rt <= 19);          /* bltz/bgez(l)(al) */
    if (op == 4 && ((w >> 21) & 31) == 0 && rt == 0) return 0;      /* b (beq $0,$0) */
    if (op >= 4 && op <= 7) return 1;                                /* beq bne blez bgtz */
    if (op >= 20 && op <= 23) return 1;                              /* beql bnel blezl bgtzl */
    if (op == 17 && ((w >> 21) & 31) == 8) return 1;                 /* bc1f/t(l) */
    return 0;
}

static void coverage(Target *t, FILE *rep)
{
    int nb = 0, seen = 0, exec = 0, n = (int)(t->size / 4);
    for (int i = 0; i < n; i++) {
        if (t->cov[i] & 1) exec++;
        u32 o = (t->addr & 0x1FFFFFFFu) + 4 * (u32)i;
        u32 w = (u32)g_snap[o] << 24 | (u32)g_snap[o + 1] << 16 | (u32)g_snap[o + 2] << 8 | g_snap[o + 3];
        if (!is_cond_branch(w)) continue;
        nb++;
        int tk = (t->cov[i] & 2) != 0, nt = (t->cov[i] & 4) != 0;
        seen += tk + nt;
        if (rep && !(tk && nt))
            fprintf(rep, "%s 0x%08X %s\n", t->name, t->addr + 4 * (u32)i,
                    !(t->cov[i] & 1) ? "unexec" : !tk ? "never-taken" : "never-fallthrough");
    }
    printf("COVER %-10s 0x%08X branches %d outcomes %d/%d = %.1f%%  insns %d/%d\n", t->name, t->addr, nb, seen, 2 * nb,
           nb ? 100.0 * seen / (2 * nb) : 100.0, exec, n);
}

/* a host fault of the C side (native code that reads through a pointer the state module did not make an object of) is a C fault of
 * the case, as a pp_fault is: the run goes on with the next case */
static void host_fault(int sig, siginfo_t *si, void *uc)
{
    (void)uc;
    if (!pp_fault_jmp) { signal(sig, SIG_DFL); return; }
    if (sig == SIGALRM) snprintf(pp_fault_msg, sizeof pp_fault_msg, "time limit (%d s)", CAND_SECONDS);
    else snprintf(pp_fault_msg, sizeof pp_fault_msg, "host signal %d at %p", sig, si->si_addr);
    if (getenv("ORC_BT")) { void *f[24]; int n = backtrace(f, 24); backtrace_symbols_fd(f, n, 1); }   /* ORC_BT=1: the C fault's stack */
    longjmp(*pp_fault_jmp, 1);
}

/* test/oracle_skips.tsv: TARGET <tab> DUMP (file name) <tab> ARGS (the args= list, - none) <tab> POKES (the poke= list, - none) <tab> PROOF. A row names one
 * designed case whose input no caller or writer of the game can give; the proof column says why (every caller / writer and its value range, file:line). */
static char g_skip_rows[256][5][4096]; static int g_nskip;
static void orc_skips_load(const char *cases)
{
    char p[1100]; const char *sl = strrchr(cases, '/');
    snprintf(p, sizeof p, "%.*soracle_skips.tsv", sl ? (int)(sl - cases + 1) : 0, cases);
    FILE *f = fopen(p, "r");
    if (!f) return;
    static char line[16384];
    while (fgets(line, sizeof line, f) && g_nskip < 256) {
        if (line[0] == '#' || line[0] == '\n') continue;
        line[strcspn(line, "\n")] = 0;
        char *q = line; int k = 0;
        for (char *tab; k < 5; k++) {
            tab = k < 4 ? strchr(q, '\t') : NULL;
            if (tab) *tab = 0;
            snprintf(g_skip_rows[g_nskip][k], sizeof g_skip_rows[0][0], "%s", q);
            if (!tab) { k++; break; }
            q = tab + 1;
        }
        if (k == 5) g_nskip++;
    }
    fclose(f);
}
static const char *orc_skipped(const char *name, const char *dump, const char *args, const char *pokes)
{
    const char *db = strrchr(dump, '/'); db = db ? db + 1 : dump;
    for (int i = 0; i < g_nskip; i++)
        if (!strcmp(g_skip_rows[i][0], name) && !strcmp(g_skip_rows[i][1], db) && !strcmp(g_skip_rows[i][2], args ? args : "-")
            && !strcmp(g_skip_rows[i][3], pokes ? pokes : "-")) return g_skip_rows[i][4];
    return NULL;
}

int main(int argc, char **argv)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = host_fault;
    sa.sa_flags = SA_SIGINFO | SA_NODEFER;
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGALRM, &sa, NULL);
    setvbuf(stdout, NULL, _IOLBF, 0);
    const char *cases = NULL, *only = NULL, *covrep = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) g_verbose = 1;
        else if (!strcmp(argv[i], "-x")) g_failfast = 1;   /* exit 1 at the first FAIL (mutation runs) */
        else if (!strcmp(argv[i], "-f") && i + 1 < argc) only = argv[++i];
        else if (!strcmp(argv[i], "-c") && i + 1 < argc) covrep = argv[++i];
        else cases = argv[i];
    }
    if (!cases) { fprintf(stderr, "usage: oracle_hand CASEFILE [-f NAME] [-v] [-c covreport]\n"); return 2; }
    g_snap = malloc(PP_MEM_SIZE); g_ref = malloc(PP_MEM_SIZE);
    mipsi_mem = calloc(1, PP_MEM_SIZE);
    gc_rdram = mipsi_mem;
    pp_scratch = mipsi_mem + GC_RDRAM_SIZE;
    pp_sp = PP_STACK_TOP;
    pp_prefer_ports = 0;
    for (int i = 0; i < NT; i++) {
        T[i].cov = calloc(T[i].size / 4, 1);
        char m[256]; snprintf(m, sizeof m, "%s", T[i].ipa ? T[i].ipa : "");
        for (char *s = strtok(m, ";"); s; s = strtok(NULL, ";")) {
            unsigned a; char map[200];
            if (sscanf(s, "%x=%199s", &a, map) == 2) pp_set_ipa_map(0x80000000u | a, map);
        }
    }
    orc_skips_load(cases);
    FILE *f = fopen(cases, "r");
    if (!f) { perror(cases); return 2; }
    char line[8192]; int ln = 0, unknown = 0;
    while (fgets(line, sizeof line, f)) {
        ln++;
        char *h = strchr(line, '#'); if (h) *h = 0;
        char name[64], dump[1024], extra[4096] = "", extra2[1024] = "", extra3[1024] = "", extra4[1024] = "", extra5[1024] = "", extra6[1024] = "";
        int k = sscanf(line, "%63s %1023s %4095s %1023s %1023s %1023s %1023s %1023s", name, dump, extra, extra2, extra3, extra4, extra5, extra6);
        if (k < 2) continue;
        if (!selected(only, name)) continue;
        Target *t = find(name);
        if (!t) { printf("FAIL unknown target %s line %d\n", name, ln); unknown++; continue; }
        const char *pk = NULL, *ag = NULL, *sb = NULL, *sp = NULL;
        const char *ex[6] = { extra, extra2, extra3, extra4, extra5, extra6 };   /* 6 option tokens */
        for (int e = 0; e < 6 && e < k - 2; e++) {
            if (!strncmp(ex[e], "poke=", 5)) pk = ex[e] + 5;
            if (!strncmp(ex[e], "args=", 5)) ag = ex[e] + 5;
            if (!strncmp(ex[e], "stub=", 5)) sb = ex[e] + 5;
            if (!strncmp(ex[e], "stop=", 5)) sp = ex[e] + 5;
        }
        g_loads = NULL; g_pre = NULL;
        for (int e = 0; e < 6 && e < k - 2; e++) if (!strncmp(ex[e], "pre=", 4)) g_pre = ex[e] + 4;
        for (int e = 0; e < 6 && e < k - 2; e++) if (!strncmp(ex[e], "load=", 5)) g_loads = ex[e] + 5;
        set_stubs(sb);
        set_stop(sp);
        g_nargs = 0; memset(g_isf, 0, sizeof g_isf);
        if (ag) { char ab[1024]; snprintf(ab, sizeof ab, "%s", ag);
                  for (char *q = strtok(ab, ","); q && g_nargs < 12; q = strtok(NULL, ","))
                      { int isf = !strncmp(q, "f:", 2); g_isf[g_nargs] = isf; g_args[g_nargs] = (u32)strtoul(q + (isf ? 2 : 0), NULL, 16); g_nargs++; } }
        {   /* a designed case the skip table proves unreachable (test/oracle_skips.tsv: the writers or call sites and their value range) */
            const char *why = orc_skipped(name, dump, ag, pk);
            if (why) { t->skipped++; printf("SKIP %s line %d: %s\n", name, ln, why); set_stop(NULL); set_stubs(NULL); continue; }
        }
        case_run(t, dump, pk, ln);
        set_stop(NULL);
        set_stubs(NULL);
        if (g_failfast && t->fail) { printf("FAIL (fail-fast) at line %d\n", ln); return 1; }
    }
    fclose(f);
    FILE *rep = covrep ? fopen(covrep, "w") : NULL;
    int bad = unknown > 0;   /* a case naming a target this oracle does not run validates nothing: the run fails */
    for (int i = 0; i < NT; i++) {
        Target *t = &T[i];
        if (!selected(only, t->name)) continue;
        /* : no ROM writes still counts when the return value
         * varies across differentials and the ROM code has no non-stack store
         * and no call (a pure function) */
        const char *ev = t->fail ? "FAIL" : !t->pass ? "UNTESTED" : t->writes || (t->rvary && pure_rom(t)) ? "VALIDATED" : "VACUOUS";
        printf("%-9s %-10s 0x%08X  %d/%d differentials identical, %d invalid, %d skipped (oracle_skips.tsv), ROM wrote bytes in %d (sum %ld)\n", ev,
               t->name, t->addr, t->pass, t->pass + t->fail, t->invalid, t->skipped, t->writes, t->changed);
        coverage(t, rep);
        if (t->fail) bad = 1;
    }
    if (rep) fclose(rep);
    return bad;
}
