/* GameCoreBridge/gcb.c — host glue between the Swift app and gamecore
 *. NOT ROM code: every game rule this file triggers is a gamecore
 * function (hand port, wave-1 port or wave-2 port) running on the RDRAM
 * mirror. What this file decides itself (frame order, which cars to step,
 * snapshot loading) is labelled HOST below. */
#include "gcb.h"
#include "pp_rt.h"
#include "core.h"
#include "native/nat.h"      /* the switch: nat_export (mirror_copy) */
#include "input/pad_host.h"   /* nat_pad_host_read */
#include "native/nat_bridge.h"  /* the race and car state as plain values */
#include "race/race.h"
void race_frame_update(void);   /* game/race/race_frame.c 0x800FA9B4 */
void pp_pad_process(void);      /* game/input/pad_process.c */
void process_inputs(void);      /* game/input/process_inputs.c */
void pp_frame_submit_and_poll_inputs(void);   /* game/modes/frame_submit_and_poll_inputs.c */
void UpdateActiveObjects(void);               /* game/objects/UpdateActiveObjects.c */
void PhysicsObjectList_Update(void);          /* game/physics/PhysicsObjectList_Update.c */
#define HUD_A_RACE_TIME 0x801543CCu   /* f32 seconds: the race clock (game/hud/hud.h held the constant; the header went with the superseded validation ports) */
#define RACE_ROAD 0x801407F0u         /* u16 count, ptr nodes (s16 xyz): the road description (race/race.h held the constant) */
#include "render/rdl_live.h"
#include "audio/audio_thread.h"   /* gc_sound_cmd_attach (gcb_init), gc_audio_vi_tick */
/* game/render/render_adapters.c: host decision for the scenery-mask
 * call site 0x8009EBC0 (NULL = the ROM call; set to librender's
 * rdl_host_scenery_cull_rom so a wide view may force scenery on). */
extern int (*rdl_scenery_cull_hook)(int vp, const float eye[3], int rom_force_all);
int rdl_host_scenery_cull_rom(int vp, const float eye[3], int rom_force_all);
/* game/render/rdl_hud.c: hand ports of the two vararg text functions
 * (0x800B4360 sprintf, 0x800BE9E8 text printf; ROM-vs-C validated by
 * tools/render/rdl_frame_oracle). Not in the auto-discovered lane table: the
 * ported gate cannot pass varargs. Installed here. */
const PPPortInfo *const *rdl_hud_vararg_ports(void);
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <zlib.h>

/* ---- dispatch table -------------------------------------------------------
 * Since the merge pass libgamecore_ported.a carries the ONE merged
 * registry (wave 1 + wave 2 PASS sets; KFAIL/FAIL/UNTESTED rows left out by
 * tools/port/merge.py) and every hand adapter lane (pp_hand_install). This
 * file only adds its own adapters below on top (hand table, searched first). */

float nat_rom_sinf(float x);   /* game/native/nat_host.c */
float nat_rom_cosf(float x);
/* libultra __sinf/__cosf: game/native/nat_host.c nat_rom_sinf/nat_rom_cosf,
 * ROM-oracle bit-exact on 75,023 inputs. */
static PPRet h_sinf(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.f = nat_rom_sinf(a[0].v.f); return r; }
static PPRet h_cosf(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.f = nat_rom_cosf(a[0].v.f); return r; }
static const PPPortInfo hi_sinf = { "sinf", 0x80008730u, "f", 'f', 32, h_sinf, 'h' };
static const PPPortInfo hi_cosf = { "cosf", 0x800088F0u, "f", 'f', 32, h_cosf, 'h' };

/* HOST watchdog: 0x800B9338 (route next-point, wave-1 PASS) is the step of
 * the AI look-ahead loop in 0x800E4B58; on a route state the oracle never
 * saw, a zero-length segment makes that loop spin forever. Count calls per
 * car update and fault out (-> fault guard) past a budget no real frame
 * needs (the ROM walks < 100 points per call). */
static long g_route_calls;
static PPRet h_route_next(const PPArg *a)
{
    if (++g_route_calls > 20000) pp_fault("watchdog: route look-ahead loop (0x800B9338) > 20000 steps", 0x800B9338u);
    const PPPortInfo *p = pp_lookup_generated(0x800B9338u);
    return p->fn(a);
}
static const PPPortInfo hi_route = { "route_next(watchdog)", 0x800B9338u, "ii", 'i', 16, h_route_next, 'h' };

/* The four sound STUBs of P5 (0x800E0050 engine-sound sync, 0x80091E5C
 * client_sync, 0x80091F34, 0x80091CA4) are gone ( P6.4): their
 * "handle 0x2" faults were the sound-command thread sound_cmd_thread never
 * running in this path (the 128-block command pool ran dry, references/audio-musyx.md /
 * game/audio/audio_thread.c). gcb_init attaches the audio lane's
 * sound-command thread model (gc_sound_cmd_attach) and the audio side runs
 * gc_audio_vi_tick; the production ports run with 0 faults. */

static const PPPortInfo hi_car_update, hi_car_controls, hi_sim_step, hi_sp_task;
static const PPPortInfo *g_car_update_port;
static int g_table_n, g_hand_lanes;

int gcb_init(void)
{
    static int done;
    if (done) return 0;
    done = 1;
    pp_rt_init();
    /* 1. gamecore hand ports: ported/hand built-ins (game/race) + every
     *    discovered lane hand/<key>_adapters.c (race, battle, ...), with the
     *    race hooks pointed at pp_call (scripts/build_gamecore.sh links them). */
    pp_hand_install();
    g_hand_lanes = pp_hand_count();
    g_car_update_port = pp_lookup(0x800E56F8u);   /* the port the car-update guard wraps (before mine go in) */
    /* 2. (wave 2 is part of the merged registry) */
    /* 3. this file's adapters (gamecore hand ports with marshalling, the HOST
     *    guard/watchdog wrappers); they replace an entry with the same address. */
    static const PPPortInfo *const mine[] = {
        &hi_sinf, &hi_cosf, &hi_route, &hi_car_update, 0 };
    pp_hand_add_list(mine);   /* 0x800E6AF8: ported/hand built-in */
    const char *bt = getenv("RUSH_BOOT");
    int boot = bt && bt[0] == '1';
    /* snapshot path only (owner decision 2026-11-15): the app's own hand ports of 0x800AC9BC
     * (trk_grid_descend), 0x800AD4C8 (trk_edge_near) and 0x800E681C (in_car_controls). On the boot path
     * the app dispatches what the headless runner dispatches: the credited ports of the merged registry
     * (trk_grid_descend, car_controls) and of load10_adapters.c (trk_edge_near). */
    if (!boot) {
        static const PPPortInfo *const snap[] = { 0 };   /* the old hand ports of trk_edge_near / trk_grid_descend (track_collision.c) are the native units now */
        pp_hand_add_list(snap);
    }
    /* the threaded boot path has real threads and its own RSP endpoints
     * (boot_os.c osSpTaskStartGo -> gcb's sp_task hook): no 0x8000DF80 hook */
    if (!boot) pp_hand_add(&hi_sp_task);
    pp_hand_add_list(rdl_hud_vararg_ports());   /* HUD numbers: "%d" etc. (generated ports drop varargs) */
    /* snapshot path (no threads): the sound-command thread sound_cmd_thread runs
     * right after every send to its queue / lock, as its priority 10 makes the
     * N64 do (game/audio gc_sound_cmd_attach: wraps 0x800075E0 / 0x80007440;
     * last, so it chains to every entry installed above). Not for boot_run. */
    if (!boot) gc_sound_cmd_attach();
    g_table_n = pp_hand_count();
    rdl_scenery_cull_hook = rdl_host_scenery_cull_rom;   /* 4:3 host view = the ROM call exactly */
    pp_use_hand = 1;
    pp_prefer_ports = 1;
    return 0;
}
int gcb_hand_lane_entries(void) { return g_hand_lanes; }

int gcb_registry_size(void) { return pp_registry_count + g_table_n; }
long gcb_port_calls(void) { return pp_port_calls; }
long gcb_unported_calls(void) { return pp_unported_calls; }

static void capture_keep(void);
static uint32_t g_cap_task, g_last_gfx_task;
static u8 *g_capture;   /* the start image as loaded (big-endian): the frame source before the first live frame */

/* ---- code guard and whole-mirror copies (RUSH_GUARD_CODE=1, references/rom-and-resources.md/084)
 * HOST. With the guard on, every whole page of a loaded code range (text / ucode,
 * zero-filled: code is not shipped) is PROT_NONE in the mirror (game/core
 * gc_guard_*), and the guard stops the process on any read of it. gcb itself copies
 * or hashes the whole mirror (start-image transfer from the fork child, the
 * captured frame, HLE snapshots, the mirror hash, saved snapshots): those copies
 * must not read the guarded pages. The guarded spans are taken from the kernel
 * (the protection of the mirror's own mapping), so spans the guard released
 * (memory reused) are never missed; their bytes are copied as zero, which is what
 * they hold (pp_zero at load, and a store would have released the span). */
#include <errno.h>
#ifndef _WIN32
#include <mach/mach.h>
#include <mach/mach_vm.h>
#endif
#define GCB_GUARD_SPANS 64
typedef struct { u32 lo, hi; } GuardSpan;   /* physical offsets in the mirror, page-aligned */
/* the PROT_NONE spans of the mirror (none when the guard is off); -1 if the
 * kernel query fails while the guard holds pages */
#ifdef _WIN32
/* Windows: the code guard is off (game/core gc_guard_enabled() == 0): no spans */
static int guard_spans(GuardSpan *out, int max) { (void)out; (void)max; return 0; }
#else
static int guard_spans(GuardSpan *out, int max)
{
    if (!gc_guard_enabled() || gc_guard_protected_bytes() <= 0 || !gc_rdram) return 0;
    mach_vm_address_t base = (mach_vm_address_t)(uintptr_t)gc_rdram, end = base + GC_RDRAM_SIZE, a = base;
    int n = 0;
    while (a < end) {
        mach_vm_address_t ra = a; mach_vm_size_t rs = 0;
        vm_region_basic_info_data_64_t bi; mach_msg_type_number_t cnt = VM_REGION_BASIC_INFO_COUNT_64; mach_port_t obj = MACH_PORT_NULL;
        if (mach_vm_region(mach_task_self(), &ra, &rs, VM_REGION_BASIC_INFO_64, (vm_region_info_t)&bi, &cnt, &obj) != KERN_SUCCESS) return -1;
        if (ra >= end) break;
        mach_vm_address_t lo = ra < base ? base : ra, hi = ra + rs > end ? end : ra + rs;
        if (!(bi.protection & VM_PROT_READ) && hi > lo) {
            if (n > 0 && out[n - 1].hi == (u32)(lo - base)) out[n - 1].hi = (u32)(hi - base);
            else if (n < max) { out[n].lo = (u32)(lo - base); out[n].hi = (u32)(hi - base); n++; }
            else return -1;
        }
        a = ra + rs;
    }
    return n;
}
#endif /* _WIN32 */
/* a copy of the whole mirror that never reads a guarded page (those read as 0) */
static void mirror_copy(u8 *dst)
{
    GuardSpan sp[GCB_GUARD_SPANS];
    int n = guard_spans(sp, GCB_GUARD_SPANS);
    if (n < 0) { fprintf(stderr, "gcb: code guard: cannot query the mirror's page protection\n"); abort(); }
    u32 at = 0;
    for (int i = 0; i < n; i++) {
        if (sp[i].lo > at) memcpy(dst + at, gc_rdram + at, sp[i].lo - at);
        memset(dst + sp[i].lo, 0, sp[i].hi - sp[i].lo);
        at = sp[i].hi;
    }
    if (at < GC_RDRAM_SIZE) memcpy(dst + at, gc_rdram + at, GC_RDRAM_SIZE - at);
    /* the switch: the game's state is the native state, the mirror only its residue; the image the renderer, the mixer and the hashes read is the
     * residue with every member and object of the native state written over it */
    if (gc_mem_ops) nat_export(dst);
}
/* lift every guard span (before the whole mirror is overwritten from a file or an image) */
static void guard_lift_all(void) { if (gc_guard_protected_bytes() > 0) gc_guard_remove_overlapping(0x80000000u, GC_RDRAM_SIZE); }
static long g_audio_tasks, g_gfx_tasks;
static long load_image(const char *path)
{
    gcb_init();
    guard_lift_all();   /* the whole mirror is replaced */
    size_t L = strlen(path);
    if (L > 3 && !strcmp(path + L - 3, ".gz")) {
        gzFile f = gzopen(path, "rb");
        if (!f) return -1;
        int n = gzread(f, gc_rdram, GC_RDRAM_SIZE);
        gzclose(f);
        /* stored already de-swapped (big-endian), see scripts/make_snapshot.sh */
        return n == (int)GC_RDRAM_SIZE ? n : -1;
    }
    return gc_rdram_load_dump(path);
}
long gcb_load_snapshot(const char *path)
{
    long n = load_image(path);
    if (n == (long)GC_RDRAM_SIZE) capture_keep();
    return n;
}

long gcb_load_snapshot_xor(const char *base, const char *x)
{
    long n = load_image(base);   /* the XOR image applies to the base bytes as stored */
    if (n != (long)GC_RDRAM_SIZE) return -1;
    gzFile f = gzopen(x, "rb");
    if (!f) return -1;
    static u8 buf[1 << 16];
    u32 off = 0; int r;
    while (off < GC_RDRAM_SIZE && (r = gzread(f, buf, sizeof buf)) > 0) {
        for (int i = 0; i < r && off < GC_RDRAM_SIZE; i++) gc_rdram[off++] ^= buf[i];
    }
    gzclose(f);
    if (off != GC_RDRAM_SIZE) return -1;
    capture_keep();
    return n;
}

/* Copy bytes [addr, addr+len) of a start-state image (.gz, big-endian, as
 * written by scripts/make_snapshots.sh) into out WITHOUT touching the live
 * mirror (menus read the game's own text tables this way). Returns len or -1. */
long gcb_snapshot_read(const char *path, uint32_t addr, void *out, long len)
{
    u32 off = addr & 0x7FFFFFu;
    if (len <= 0 || off + (u32)len > GC_RDRAM_SIZE) return -1;
    gzFile f = gzopen(path, "rb");
    if (!f) return -1;
    if (gzseek(f, (z_off_t)off, SEEK_SET) != (z_off_t)off) { gzclose(f); return -1; }
    int n = gzread(f, out, (unsigned)len);
    gzclose(f);
    return n == len ? len : -1;
}

int gcb_save_snapshot(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    u8 *c = (u8 *)malloc(GC_RDRAM_SIZE);
    if (!c) { fclose(f); return -1; }
    mirror_copy(c);
    size_t w = fwrite(c, 1, GC_RDRAM_SIZE, f);
    free(c);
    return fclose(f) == 0 && w == GC_RDRAM_SIZE ? 0 : -1;
}

/* ---- input ---------------------------------------------------------------- */
/* the controller state the host hands to osContGetReadData (the layout of OSContPad) */
typedef struct { u16 button; s8 stick_x; s8 stick_y; u8 errnum; } InContPad;
#define IN_A_REC     0x8014A118u   /* PlayerRec[], stride 0x4C */
#define IN_REC_CAR   0x00          /* u8 car index */
#define IN_CAR_STEER 0x720         /* f32 */
#define IN_CAR_BRAKE 0x728         /* f32 */
#define IN_CAR_GAS   0x72C         /* f32 */
#define IN_CAR_GEAR  0x730         /* s8: -1 reverse, 1..4 */
static InContPad g_pads[4];
void gcb_set_pad(int port, uint16_t buttons, int8_t sx, int8_t sy)
{
    if (port < 0 || port > 3) return;
    g_pads[port].button = buttons; g_pads[port].stick_x = sx; g_pads[port].stick_y = sy; g_pads[port].errnum = 0;
}

/* the pad_read stage of a host that has no controller thread: the four host pads (all present, no errors) into the game's pad records, as the
 * controller thread's pad_read makes them from osContGetReadData (game/input/pad_host_read.c) */
static void host_pad_read(void)
{
    NatHostPad host[4];
    for (int ch = 0; ch < 4; ch++) {
        host[ch].buttons = g_pads[ch].button;
        host[ch].stick_x = g_pads[ch].stick_x;
        host[ch].stick_y = g_pads[ch].stick_y;
        host[ch].present = g_pads[ch].errnum == 0;
    }
    nat_pad_host_read(host);
}

/* ---- frame ------------------------------------------------------------------ */
int gcb_num_cars(void) { return nat_bridge_num_cars(); }
int gcb_player_car(void) { return nat_bridge_player_car(); }

/* HOST fault guard (dev safety net, not game logic; references/car-physics.md: "must
 * never fire on ROM-reachable states"). A ported function that dereferences
 * a bad N64 pointer calls pp_fault(); in the validation build that is a test
 * failure, in the app it would abort the process. The guard sits at the car
 * update 0x800E56F8 (the call the ROM sim step makes per car): on a fault the
 * car's 0x808-byte struct and its 0x3B8 race record are restored to their
 * pre-call bytes (the car skips this update), the shadow stack is reset, and
 * the fault is counted and logged (first 20). */
#include <setjmp.h>
extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];
static long g_faults;
static char g_last_fault[200];
long gcb_fault_count(void) { return g_faults; }
const char *gcb_last_fault(void) { return g_last_fault; }

static int g_ai_enabled = 1;
static long g_ai_skipped;

/* 0x800E56F8 car update, called by race_sim_step (game/race, V3) with the
 * car index (local players) or car+0x7C6 (AI). Wrapper = fault guard + the
 * HOST dev switch "AI off" (H key / RUSH_AI=0): when off, updates of cars
 * whose kind (car+0x7CC) is not 2 (human) are skipped. The ROM has no such
 * switch; with AI on (default) every call goes to the port unchanged. */
static PPRet h_car_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    int i = (int)(s32)a[0].v.i;
    if (i < 0 || i >= 8 || !g_car_update_port) {
        if (g_car_update_port) return g_car_update_port->fn(a);
        pp_fault("car update 0x800E56F8: no port linked", 0x800E56F8u);
    }
    if (!g_ai_enabled && nat_bridge_car_kind(i) != 2) { g_ai_skipped++; return r; }
    static u8 save[NAT_BRIDGE_CAR_STATE_MAX];
    nat_bridge_car_state_save(i, save);
    u32 sp = pp_sp;
    jmp_buf jb, *prev = pp_fault_jmp;
    if (setjmp(jb)) {
        pp_fault_jmp = prev; pp_sp = sp;
        nat_bridge_car_state_restore(i, save);
        g_faults++;
        snprintf(g_last_fault, sizeof g_last_fault, "car %d: %s", i, pp_fault_msg);
        if (g_faults <= 20) fprintf(stderr, "GCB FAULT #%ld (car update skipped, state restored): %s\n", g_faults, g_last_fault);
        return r;
    }
    static int noguard = -1;
    if (noguard < 0) noguard = getenv("GCB_NOGUARD") != NULL;   /* debug: let faults abort with a stack */
    pp_fault_jmp = noguard ? prev : &jb;
    g_route_calls = 0;
    r = g_car_update_port->fn(a);
    pp_fault_jmp = prev;
    return r;
}
static const PPPortInfo hi_car_update = { "car_update(guard)", 0x800E56F8u, "i", 'v', 32, h_car_update, 'h' };

/* 0x800E6AF8 the sim step itself (game/race race_sim_step, V3), so a
 * ported caller that pp_calls it reaches the hand port. */
static PPRet h_sim_step(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); (void)a; race_sim_step(); return r; }
static const PPPortInfo hi_sim_step = { "race_sim_step(hand)", 0x800E6AF8u, "", 'v', 32, h_sim_step, 'h' };

static void guarded_call0(const char *name, void (*native)(void))
{
    u32 sp = pp_sp;
    jmp_buf jb, *prev = pp_fault_jmp;
    if (setjmp(jb)) {
        pp_fault_jmp = prev; pp_sp = sp; g_faults++;
        snprintf(g_last_fault, sizeof g_last_fault, "%s: %s", name, pp_fault_msg);
        if (g_faults <= 20) fprintf(stderr, "GCB FAULT #%ld: %s\n", g_faults, g_last_fault);
        return;
    }
    pp_fault_jmp = &jb;
    native();
    pp_fault_jmp = prev;
}

/* ---- live gfx-task build (references/display-lists-and-textures.md/061 P4) -------------------
 * HLE live: once per game frame (every 2nd tick, after race_frame_update) the
 * ROM's own frame build runs on the mirror through the production dispatch:
 * frame begin 0x800EDDC0 (gfx thread), prep 0x800B811C + draw 0x800A04C4(0)
 * (game thread), frame end 0x800EDACC (gfx thread) — game/render
 * rdl_live_build. Oracle: tools/render/rdl_frame_oracle, whole 8 MB identical
 * to the ROM on every race/stunt/battle/pause frame (game/render/test.sh).
 * The OSTask it fills is the HLE source 1 (live). HOST: the call sites (the two
 * ROM threads are not ported): since  P6 the begin runs where the main
 * thread runs it (inside the frame sync's blocking wait), prep + draw after
 * race_frame_update, the end right after the draw (the main thread's reaction
 * to the next frame sync's message 2750); see "game frame" below. */
static long g_ticks_run, g_ticks_since_load;
static long g_session;   /* start-image loads (interpolation never blends across them) */
long gcb_session(void) { return g_session; }
static int g_live_on = -1;          /* -1: from RUSH_HLE_LIVE (default on) */
static void live_frame_init_env(void) { const char *e = getenv("RUSH_HLE_LIVE"); g_live_on = !(e && e[0] == '0'); }
static RdlLiveFrame g_live;
static long g_live_frames, g_live_faults;
static uint32_t g_live_task, g_live_emit_a, g_live_emit_b;
/* The frame end 0x800EDACC submits the frame's OSScTask (task - 0x10) to the
 * scheduler's task queue (sc + 0x78). In this path the scheduler thread does
 * not run; the HLE renderer is the RSP/RDP that "executes" the task, so the
 * host completes it as __scTaskComplete does: the task leaves the queue and
 * its done message (sctask +0x54) goes to its queue (+0x50). Without this the
 * 8-entry queue filled with gfx tasks after 8 game frames and the audio thread
 * could no longer post its task (race music stopped after 16 tasks). Other
 * messages keep their order. HOST (platform: scheduler + RCP for gfx tasks). */
static void complete_gfx_task(u32 ostask)
{
    PP_FRAME(fp, 8);
    const u32 tq = 0x8002E8E8u + 0x78u, sct = ostask - 0x10u;
    s32 n = (s32)gc_r32(tq + 8);
    for (s32 i = 0; i < n; i++) {
        if ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(tq), pp_ai(fp), pp_ai(0)) != 0) break;
        u32 m = pp_ld_u32(fp);   /* fp: shadow stack */
        if (m == sct) {
            u32 q = gc_r32(sct + 0x50);
            if (q) pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(q), pp_ai(gc_r32(sct + 0x54)), pp_ai(0));
        } else pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(tq), pp_ai(m), pp_ai(0));
    }
}
/* ---- game frame: the three ROM threads around the frame sync ( P6, P7) ----
 * Per game frame the ROM runs, across three threads:
 *   game thread  game_loop 0x800FD464 -> frame sync 0x800C9AE0
 *                (frame_submit_and_poll_inputs): render flag 0x80035472 = 1, jam message
 *                2750 (0xABE, its own frame) into the main queue 0x8002ECF8,
 *                0x80035471 = 0, drain 0x8002ECC0, BLOCK on 0x8002ECC0 ...
 *   main thread  frame_event_dispatch 0x800EE5DC, one message per call
 *                (main_thread_msg below, statement for statement):
 *                2750: 0x80035472 = 0, frame end 0x800EDACC, frame index
 *                  0x8015F72D ^= 1, RSP queue depth 0x80114730 += 1;
 *                1 (retrace, every VI field: osCreateScheduler numFields 1):
 *                  if osViGetNextFramebuffer == osViGetCurrentFramebuffer &&
 *                  !0x80035471 && !0x80035470 && !0x80035472 && sc+0x27C
 *                  (0x8002EB64) != 0x8002EB98 (field of the last frame end) &&
 *                  0x80114730 < 2 (unsigned): 0x80151AE0 = 0, frame begin
 *                  0x800EDDC0, 0x80035470 = 1, osSendMesg(0x8002ECC0,
 *                  0x80142D90 (type 0xABF), 1); then always 0x80151AE0 += 1;
 *                2 (gfx task done): 0x801161CC ^= 1, 0x80114730 -= 1
 *                  (ROM 0x800EE774: lui t7,0x8011; lw t7,0x61CC(t7); xori; sw);
 *   game thread  ... wakes: drain, 0x80035471 = 1, 0x80035470 = 0, 0x801497F4 =
 *                gfx cursor, viUpdateTime 0x800013F4, process_inputs 0x800C997C,
 *                0x800C9528; then the state handler (race: race_frame_update),
 *                prep 0x800B811C + draw 0x800A04C4, and loops to the next frame
 *                sync, whose first half (above) lets the main thread end this
 *                frame right away.
 * gcb runs the game thread's whole frame sync as the ROM port (0x800C9AE0,
 * production dispatch) and the main thread's message handler as
 * main_thread_msg (the ROM statements; frame begin / end = the production
 * ports through rdl_live_build). HOST: the thread scheduling, i.e. WHEN each
 * runs: the blocking receive is the scheduling point (a wrapper on osRecvMesg
 * 0x80007270, installed only while 0x800C9AE0 runs, lets the main thread take
 * the queued 2750 / done messages and this field's retrace there); the main
 * thread's reaction to the NEXT frame sync's 2750 (frame end) is applied right
 * after the draw, which is when the ROM applies it (the game thread posts it
 * immediately after the draw); the port's own 2750 is then only consumed
 * (render flag 0). The game thread's CPU time is the host's one assumption: a
 * game frame takes 2 fields (every capture, references/car-physics.md), so between two
 * frame syncs 0x80035471 stays 1 and the retrace of the field in between is
 * not taken (its ROM condition says so; gcb_framesync_early() counts fields in
 * which it would have been). The frame PHASE is the ROM's: after a start image
 * (game thread parked in the wait, flags 0) the first game frame runs in the
 * first field whose retrace branch is taken (field 1 on every start image),
 * then every 2nd field. Not modelled (platform): osViSwapBuffer and the VI
 * context swap (the HLE renderer presents; the framebuffer condition reads the
 * VI contexts as the start image left them: no swap pending on any of them).
 * Live off (L, RUSH_HLE_LIVE=0, dev): the handshake runs, the frame begin /
 * draw / end do not. GCB_NO_FRAMESYNC=1 (dev): the old path without any frame
 * sync (every 2nd tick from the image), to reproduce  */
#define Q_MAIN        0x8002ECF8u
#define Q_FSYNC       0x8002ECC0u
#define A_FS_CURRENT  0x80035470u
#define A_FS_PENDING  0x80035471u
#define A_FS_RENDER   0x80035472u
#define A_FRAMEIDX    0x8015F72Du
#define A_RSPQ_DEPTH  0x80114730u
#define A_DONE_TOGGLE 0x801161CCu
#define A_MSG_ABF     0x80142D90u
#define A_RETRACES    0x80151AE0u   /* fields since the last frame begin */
#define A_SC_FIELDS   0x8002EB64u   /* sc (0x8002E8E8) + 0x27C: retrace count */
#define A_END_FIELD   0x8002EB98u   /* the frame end's copy of the retrace count */
#define A_VI_CURR     0x8002C460u   /* __osViCurr */
#define A_VI_NEXT     0x8002C464u   /* __osViNext */
static RdlLiveFrame g_live_b, g_live_d, g_live_e;   /* begin / draw / end steps of this frame */
static int g_frame_drawn;    /* a frame was begun + drawn since load (its end is owed) */
static int g_end_applied;    /* the main thread's 2750 reaction for the last frame was applied after the draw */
static long g_live_tick;     /* gcb tick of the newest live frame (interpolation time stamp) */
static long g_fs_calls, g_fs_blocks, g_fs_notaken, g_fs_early, g_mt_msgs[4];
static int g_frame_phase = -1;   /* parity of g_ticks_since_load of the game frames; -1 = not yet known */
static int live_on(void) { if (g_live_on < 0) live_frame_init_env(); return g_live_on; }
static int live_step(unsigned steps, RdlLiveFrame *o)
{
    u32 sp = pp_sp;
    int rc = rdl_live_build(steps, o);
    pp_sp = sp;
    if (rc != 0) {
        g_live_faults++;
        snprintf(g_last_fault, sizeof g_last_fault, "live gfx build: %s", o->fault_msg);
        if (g_live_faults <= 20) fprintf(stderr, "GCB LIVE FAULT #%ld: %s\n", g_live_faults, o->fault_msg);
    }
    return rc;
}
static u32 recv_nb(u32 q, u32 *msg)
{
    PP_FRAME(fp, 8);
    if ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(q), pp_ai(fp), pp_ai(0)) != 0) return 0;
    *msg = pp_ld_u32(fp);
    return 1;
}
/* host side of a frame end: report the frame to the HLE feed, and the RCP
 * "runs" its task (complete_gfx_task: done message type 2 to the main queue) */
static void frame_report(void)
{
    /* the reported frame: draw step's DL / emission range, end step's task */
    g_live = g_live_d;
    g_live.task = g_live_e.task; g_live.dl_end = g_live_e.dl_end;
    if (g_live_e.dl2_end) g_live.dl2_end = g_live_e.dl2_end;
    const RdlLiveFrame *parts[3] = { &g_live_b, &g_live_d, &g_live_e };
    g_live.stub_calls = 0; g_live.nstubs = 0;
    for (int k = 0; k < 3; k++) {
        g_live.stub_calls += parts[k]->stub_calls;
        for (int i = 0; i < parts[k]->nstubs; i++) {
            int j = 0;
            while (j < g_live.nstubs && g_live.stub_addr[j] != parts[k]->stub_addr[i]) j++;
            if (j == g_live.nstubs) { if (j >= 16) continue; g_live.stub_addr[j] = parts[k]->stub_addr[i]; g_live.stub_count[j] = 0; g_live.nstubs++; }
            g_live.stub_count[j] += parts[k]->stub_count[i];
        }
    }
    g_live_frames++;
    g_live_tick = g_ticks_run;
    g_live_task = g_live.task;
    g_live_emit_a = g_live.emit_a; g_live_emit_b = g_live.emit_b;
    g_last_gfx_task = g_live.task;   /* HLE source 1 */
    g_gfx_tasks++;
    complete_gfx_task(g_live.task);  /* RCP done -> type-2 message to the main queue */
}
/* message type 2750 (0xABE), ROM 0x800EE73C: render flag 0, frame end, frame
 * index ^= 1, RSP queue depth += 1. HOST gate: no end is owed for a frame that
 * was never begun + drawn since the start image (the image's game thread was
 * parked in the wait; its own last frame was ended before the capture), and
 * none when live building is off (dev). */
static void main_on_frame_done(int host)
{
    nat_bridge_fs_render_set(0);
    if (!g_frame_drawn) return;
    g_frame_drawn = 0;
    if (!live_on()) return;
    if (live_step(RDL_LIVE_END, &g_live_e) != 0) return;
    nat_bridge_frame_index_toggle();
    nat_bridge_rsp_depth_add(1);
    if (host) frame_report();
}
/* the retrace branch's condition, ROM 0x800EE668..0x800EE6EC */
static int retrace_branch_taken(void)
{
    u32 cur = gc_r32(gc_r32(A_VI_CURR) + 4u);   /* osViGetCurrentFramebuffer 0x80007790: __osViCurr->framep */
    u32 nxt = gc_r32(gc_r32(A_VI_NEXT) + 4u);   /* osViGetNextFramebuffer 0x800077D0: __osViNext->framep */
    return nxt == cur && nat_bridge_fs_pending() == 0 && nat_bridge_fs_current() == 0 && nat_bridge_fs_render() == 0
        && nat_bridge_sc_fields() != nat_bridge_end_field() && nat_bridge_rsp_depth() < 2u;
}
/* message type 1 (retrace), ROM 0x800EE668..0x800EE738 */
static int main_on_retrace(void)
{
    int taken = retrace_branch_taken();
    if (taken) {
        nat_bridge_retraces_clear();
        if (live_on() && live_step(RDL_LIVE_BEGIN, &g_live_b) == 0) g_frame_drawn = 1;
        else memset(&g_live_b, 0, sizeof g_live_b);
        nat_bridge_fs_current_set(1);
        pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(Q_FSYNC), pp_ai(A_MSG_ABF), pp_ai(1));
    }
    nat_bridge_retraces_inc();
    return taken;
}
/* frame_event_dispatch 0x800EE5DC after its osRecvMesg: one message.
 * host = 0: the ROM statements only (tools/gate/main_thread_oracle.c compares
 * them with the ROM function run in mipsi); host = 1: also the HOST parts (the
 * end owed after the draw already applied; frame report + RCP). */
static int main_thread_msg(u32 m, int host)
{
    s16 type = m >= 0x80000000u ? pp_ld_s16(m) : 0;   /* may point into the shadow stack */
    switch (type) {
    case 2750:
        g_mt_msgs[0]++;
        if (host && g_end_applied) { nat_bridge_fs_render_set(0); g_end_applied = 0; }
        else main_on_frame_done(host);
        break;
    case 2:
        g_mt_msgs[1]++;
        nat_bridge_done_toggle();
        nat_bridge_rsp_depth_add(-1);
        break;
    case 1:
        g_mt_msgs[2]++;
        main_on_retrace();
        break;
    default:   /* 4 (pre-NMI: 0x800EE630, ends in a spin loop) or not a ROM message type */
        g_mt_msgs[3]++;
        break;
    }
    return type;
}
/* main thread: everything queued for it (the frame sync's 2750, task done) */
static void main_drain(void)
{
    u32 m;
    while (recv_nb(Q_MAIN, &m)) main_thread_msg(m, 1);
}
/* tools/gate/main_thread_oracle.c: one message from the main queue through the
 * ROM statements only (frame_drawn: the 2750 end is owed) */
int gcb_test_main_thread_msg(int frame_drawn)
{
    u32 m;
    g_frame_drawn = frame_drawn;
    if (!recv_nb(Q_MAIN, &m)) return -1;
    return main_thread_msg(m, 0);
}
/* osRecvMesg wrapper while 0x800C9AE0 runs: the game thread's blocking wait
 * on 0x8002ECC0 is where the main thread runs (its queue, then this field's
 * retrace). The receive itself is the production one: a hand / registry entry
 * if any, else the shim table behind pp_unported_call (shims.c
 * pp_shim_mq_recv). If the retrace branch is not taken the queue stays empty
 * and the receive's block policy reports it (the ROM game thread would wait
 * for a later field; gcb cannot suspend a port). */
PPRet pp_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);
static const PPPortInfo *g_recv_orig;
static PPRet fs_recv_wrap(const PPArg *a)
{
    if (a[0].v.i == Q_FSYNC && a[2].v.i == 1 && gc_r32(Q_FSYNC + 8u) == 0) {
        g_fs_blocks++;
        main_drain();
        if (!main_on_retrace()) {
            g_fs_notaken++;
            if (g_fs_notaken <= 20) fprintf(stderr, "GCB: frame sync wait: retrace branch not taken (game thread would wait a field)\n");
        }
    }
    if (g_recv_orig) return g_recv_orig->fn(a);
    return pp_unported_call(0x80007270u, "iii", "osRecvMesg", 3, a);
}
static void frame_sync(void)
{
    static const PPPortInfo wrap = { "osRecvMesg(frame-sync wait)", 0x80007270u, "iii", 'i', 32, fs_recv_wrap, 'h' };
    static const PPPortInfo *merged[4096];
    const PPPortInfo *const *saved = pp_hand_table;
    g_recv_orig = pp_lookup(0x80007270u);
    int n = 0;
    merged[n++] = &wrap;
    for (int i = 0; saved && saved[i] && n < 4095; i++) merged[n++] = saved[i];
    merged[n] = NULL;
    pp_hand_table = merged;
    g_fs_calls++;
    pp_frame_submit_and_poll_inputs();   /* the game thread's frame sync */
    pp_hand_table = saved;
}
static void frame_sync_guarded(void)
{
    const PPPortInfo *const *saved = pp_hand_table;
    guarded_call0("frame sync (game_mode_handler)", frame_sync);
    pp_hand_table = saved;   /* also after a fault inside the port */
}
/* game thread after the state handler: prep + draw; then the next frame
 * sync's first half posts 2750 and the main thread ends this frame */
static void frame_draw_and_end(void)
{
    if (g_frame_drawn && live_on()) {
        if (live_step(RDL_LIVE_DRAW, &g_live_d) != 0) g_frame_drawn = 0;
    }
    main_on_frame_done(1);
    g_end_applied = 1;
}
long gcb_framesync_calls(void) { return g_fs_calls; }
long gcb_framesync_blocks(void) { return g_fs_blocks; }
long gcb_framesync_notaken(void) { return g_fs_notaken; }
long gcb_framesync_early(void) { return g_fs_early; }
int  gcb_framesync_phase(void) { return g_frame_phase; }
void gcb_main_thread_counts(long o[4]) { for (int i = 0; i < 4; i++) o[i] = g_mt_msgs[i]; }
long gcb_live_frame_tick(void) { return g_live_tick; }
void gcb_live_enable(int on) { g_live_on = on ? 1 : 0; if (!on) g_last_gfx_task = 0; }
int  gcb_live_enabled(void) { if (g_live_on < 0) live_frame_init_env(); return g_live_on; }
void gcb_live_info(GcbLiveInfo *o)
{
    memset(o, 0, sizeof *o);
    o->enabled = gcb_live_enabled();
    o->frames = g_live_frames; o->faults = g_live_faults;
    o->task = g_live_task; o->dl = g_live.dl; o->dl_end = g_live.dl_end;
    o->stub_calls = g_live.stub_calls; o->nstubs = g_live.nstubs;
    for (int i = 0; i < g_live.nstubs && i < 8; i++) o->stub_addr[i] = g_live.stub_addr[i];
}

long gcb_ticks(void) { return g_ticks_run; }
long gcb_ai_skipped(void) { return g_ai_skipped; }

/* ---- VI retrace (platform, class h) + frame sync --------------------------
 * The N64's VI interrupt reaches the scheduler, whose retrace handler
 * __scHandleRetrace 0x80000880 first counts the field: sc+0x27C (OSSched at
 * 0x8002E8E8; = 0x8002EB64, the counter viUpdateTime reads). The scheduler
 * thread does not run in the snapshot path, so gcb counts the field itself,
 * once per 1/60 s tick (HOST: the VI hardware + that one statement; the
 * handler's swap / client messages are not modelled here — the audio client
 * gets its retrace message from gc_audio_vi_tick).
 * At the start of every game frame the ROM's game_loop 0x800FD464 runs the
 * frame sync 0x800C9AE0; gcb_step runs that port itself (with the main thread
 * played around its blocking wait, "game frame" section above), whose callee
 * viUpdateTime 0x800013F4 (shim, references/boot-and-threads.md) turns the raw counter that the
 * frame end 0x800EDACC left in 0x8002EB98 into the field delta (2) and
 * osScDeltaTime. Without it 0x8002EB98 held the raw counter and the
 * texture-scroll writer 0x800BD104 carried into a display-list opcode byte
 * (; RUSH_SELFTEST=framesync,  P6). */
#define GCB_SC_RETRACE_COUNT 0x8002EB64u
static void vi_retrace(void) { nat_bridge_sc_fields_inc(); }

/* ---- audio side per VI frame ---------------------------
 * game/audio gc_audio_vi_tick(): the audio thread (scheduler retrace ->
 * MusyX frame callback *0x8011EAA8), the AI thread (buffer-done interrupts at
 * the DAC rate), the DMA-list thread and the RSP stage (audio OSTask ->
 * high-level mixer -> audio_out ring -> AudioOutput.swift). The decompiled
 * MusyX engine does the work; the host only delivers the messages. Proven
 * against the emulator by tools/audio/native/prove.sh (same call, same
 * library). Runs once per 1/60 s tick in gcb_step and gcb_audio_vi_tick. */
static int g_audio_drive = -1;     /* -1: from RUSH_AUDIO_DRIVE (default on) */
static long g_audio_vi_ticks, g_audio_faults;
static void audio_vi(void);
static void audio_resume(void);
void gcb_audio_drive(int on) { g_audio_drive = on ? 1 : 0; }
static int g_res_mapped;           /* cartridge ranges served from <resources>/data */
/* driven only when the resources folder serves cartridge reads (the engine
 * streams samples from the raw sample-bank resource; without it a PI read
 * would be unresolved) */
int  gcb_audio_driving(void) { if (g_audio_drive < 0) { const char *e = getenv("RUSH_AUDIO_DRIVE"); g_audio_drive = !(e && e[0] == '0'); } return g_audio_drive && g_res_mapped > 0; }

int gcb_step(int flags)
{
    g_ai_enabled = (flags & GCB_STEP_AI) != 0;
    vi_retrace();
    audio_vi();   /* the audio thread outranks the game threads: it runs first on a retrace */
    if (flags & GCB_STEP_INPUT) {
        /* HOST: the controller thread's pad_read (the host pads into the game's pad records), then the game's own pad_process and process_inputs, once per
         * tick before the sim step (their ROM caller, the controller thread, does not run here). The car-controls stage is called by the sim step itself. */
        host_pad_read();
        pp_pad_process();
        /* process_inputs is the frame sync's (once per game frame) in the ROM; per tick only when no game frame runs here */
        if (!(flags & GCB_STEP_RACE)) process_inputs();
    }
    /* ROM: the sim thread 0x800E7808 calls 0x800E6AF8 once per 1/60 s tick.
     * race_sim_step (game/race/sim_step.c, V3, references/car-physics.md) does the clock,
     * speeds, car controls, local-player timebase/clutch/reset request/car
     * update, the AI round-robin and players_race_update. It gates itself on
     * game state 0x801174B4 & 0x600008 and the run flag 0x801525F0. */
    guarded_call0("race_sim_step", race_sim_step);
    g_ticks_run++;
    if (flags & GCB_STEP_RACE) {
        /* ROM per-game-frame race update 0x800FA9B4 race_frame_update
         * (game/race/race_frame.c, oracle VALIDATED 1632/1632, branch
         * outcomes 46/48): 0x800EC0DC -> 0x800E847C + per-player update
         * 0x800EB90C; mode 4/5/6 branches; race_check_checkpoints 0x800F8EC8;
         * re-placed-car handling; 0x800BD2C8, 0x800CF69C, 0x800F0100. It
         * replaces the old bridge call site of 0x800E847C + checkpoints.
         * HOST call site: its ROM caller is the race state handler 0x800FBF88
         * on the game thread (not ported), which runs once per rendered game
         * frame = every 2nd sim tick in every capture. */
        static int nofs = -1;
        if (nofs < 0) { const char *e = getenv("GCB_NO_FRAMESYNC"); nofs = e && e[0] == '1'; }
        ++g_ticks_since_load;
        int frame;
        if (nofs) frame = (g_ticks_since_load & 1) == 0;   /* dev: every 2nd tick from the image */
        else {
            /* the phase is the ROM's: the first field whose retrace branch is
             * taken (start image: the game thread is parked in the wait); then
             * every 2nd field (HOST: a game frame takes 2 fields of CPU time) */
            if (g_frame_phase < 0 && retrace_branch_taken()) g_frame_phase = (int)(g_ticks_since_load & 1);
            frame = g_frame_phase >= 0 && (int)(g_ticks_since_load & 1) == g_frame_phase;
            if (!frame) {
                /* this field's retrace on the main thread while the game thread
                 * computes its frame: the ROM branch is not taken (0x80035471 = 1),
                 * only the field count 0x80151AE0 advances */
                if (retrace_branch_taken()) g_fs_early++;
                else main_on_retrace();
            }
        }
        if (frame) {
            if (!nofs) frame_sync_guarded();   /* ROM frame sync 0x800C9AE0 (+ main thread around it) */
            else if (g_frame_drawn == 0 && live_on() && live_step(RDL_LIVE_BEGIN, &g_live_b) == 0) g_frame_drawn = 1;
            guarded_call0("race_frame_update", race_frame_update);
            /* ROM game_loop 0x800FD464 runs these after the race frame (0x800FD6A4..):
             * object updates; without them explosions never start.
             * TODO: ROM also runs 0x800FBC30 first and skips both on state-change frames. */
            guarded_call0("UpdateActiveObjects", UpdateActiveObjects);
            guarded_call0("PhysicsObjectList_Update", PhysicsObjectList_Update);
            frame_draw_and_end();   /* prep + draw, then the frame end (HLE live) */
        }
        /* BRIDGE (references/car-physics.md "still a bridge rule"): GO. In the ROM the
         * flip is requested in 0x800FBF88 at 0x800FC230 (0x801174B8 =
         * 0x400000) and applied by the state switch 0x800CA3B4; neither is
         * ported. Applied here when the ROM race clock reaches 0. */
        nat_bridge_go_flip();
    }
    return 0;
}

/* ---- audio ---------------------------------------------
 * game/audio: high-level MusyX mixer + SPSC ring. The producer side is
 * gcb_audio_submit_task(), called where the game hands an audio OSTask
 * (type 2) to the RSP — the osSpTaskLoad hook below. The MusyX CPU engine
 * (audio thread 0x8008AA40 -> 0x80013DEC) is NOT running natively yet, so
 * nothing produces audio tasks and the output is silence: music and sfx are
 * only as complete as the MusyX engine port. */
#include "audio/audio_out.h"
void gcb_audio_init(double rate, int interp) { gc_audio_init(rate, interp); gc_audio_attach(); }
int  gcb_audio_render(float *out, int frames) { return gc_audio_render(out, frames); }
void gcb_audio_set_gain(float g) { gc_audio_set_gain(g); }
int  gcb_audio_buffered(void) { return gc_audio_buffered(); }
unsigned gcb_audio_underruns(void) { return gc_audio_underruns(); }
unsigned gcb_audio_dropped(void) { return gc_audio_dropped(); }
long gcb_audio_tasks(void) { return g_audio_tasks; }
int  gcb_audio_submit_task(uint32_t data_ptr, uint32_t nsfd)
{
    g_audio_tasks++;
    return gc_audio_submit_sfd(data_ptr, nsfd);
}
#include "audio/audio_thread.h"
static void count_task(u32 data, u32 nsfd) { (void)data; (void)nsfd; g_audio_tasks++; }
/* gc_audio_vi_tick's sequence with the AI-interrupt carry owned here: the
 * game/audio function keeps its fractional carry in a function-local
 * static that no start-image load can reset, so two runs from the same image
 * in one process posted the AI interrupts on different ticks (found by
 * RUSH_SELFTEST=interp's whole-mirror compare). Same calls, same order
 * (audio_thread.h); the carry restarts at 0 with every start image, as the
 * native proof's process does. Audio lane: a gc_audio_vi_reset() would let gcb
 * call gc_audio_vi_tick again ( P5). */
static double g_ai_acc;
/* Since  P6 the audio side is the library's gc_audio_vi_tick (with the
 * sound-command thread sound_cmd_thread: retrace -> per-frame sound update
 * sound_frame_update, queued commands) and gc_audio_vi_reset at every load (the
 * carry and the thread's held message restart, as the comment above wanted).
 * GCB_AUDIO_SNDCMD=0 (dev): the P5 sequence below, without the sound thread. */
static int audio_sndcmd(void) { static int v = -1; if (v < 0) { const char *e = getenv("GCB_AUDIO_SNDCMD"); v = !(e && e[0] == '0'); } return v; }
static void audio_vi_body(void)
{
    if (audio_sndcmd()) { gc_audio_vi_tick(); return; }
    gc_audio_sched_audio_tasks();                  /* a task already posted runs first */
    for (g_ai_acc += GC_AUD_AI_PER_VI; g_ai_acc >= 1.0; g_ai_acc -= 1.0)
        gc_audio_ai_step();
    gc_audio_post_retrace();
    while (gc_audio_thread_step() >= 0)
        ;
    gc_dma_thread_step();                          /* PI completions of the frame's requests */
    gc_audio_sched_audio_tasks();
}
static void audio_vi(void)
{
    if (!gcb_audio_driving()) return;
    gc_audio_task_hook = count_task;
    long f = g_faults;
    guarded_call0("audio VI tick (gc_audio_vi_tick)", audio_vi_body);
    if (g_faults != f) g_audio_faults++;
    g_audio_vi_ticks++;
}
int  gcb_audio_vi_tick(void) { vi_retrace(); audio_vi(); return 0; }
/* After a start image is loaded: messages the capture caught pending (a
 * retrace the audio thread had not taken yet, a task the scheduler had not
 * run) are handled before the first new retrace, as on the N64 the moment
 * the threads run again (same order as tools/audio/native). */
static void audio_resume_body(void)
{
    while (gc_audio_thread_step() >= 0) { gc_dma_thread_step(); gc_audio_sched_audio_tasks(); }
    gc_dma_thread_step();
    gc_audio_sched_audio_tasks();
}
static void audio_resume(void)
{
    g_ai_acc = 0;
    if (audio_sndcmd()) gc_audio_vi_reset();
    if (!gcb_audio_driving()) return;
    gc_audio_task_hook = count_task;
    guarded_call0("audio resume", audio_resume_body);
}
long gcb_audio_vi_ticks(void) { return g_audio_vi_ticks; }
long gcb_audio_faults(void) { return g_audio_faults; }

/* ---- the single resources folder --------
 * <resources>/data is written once by tools/playable/make_resources.py.
 * Cartridge reads the decompiled code makes through the PI (osPiStartDma
 * shim -> gc_pi_read: the MusyX sample streamer, raw resources) are served
 * from its files: boot.bin (cartridge 0x1000..0x101000) and every resource
 * the MANIFEST lists with method "raw" (bytes as stored on the cartridge, at
 * the ROM offset the game's own table gives). No ROM image is opened. */
int gcb_resources_init(const char *dir)
{
    char p[1024], line[512];
    snprintf(p, sizeof p, "%s/data/MANIFEST.txt", dir);
    FILE *f = fopen(p, "r");
    if (!f) return -1;
    gc_pi_unmap_all();
    int n = 0;
    while (fgets(line, sizeof line, f)) {
        char name[64], id[16], meth[16];
        unsigned rom, size;
        if (line[0] == '#') continue;
        if (sscanf(line, "%63s %15s %x %15s %x", name, id, &rom, meth, &size) != 5) continue;
        if (strcmp(meth, "raw") && strcmp(meth, "ipl3")) continue;
        snprintf(p, sizeof p, "%s/data/%s", dir, name);
        if (gc_pi_map_file(rom, size, p, 0) == 0) n++;
    }
    fclose(f);
    g_res_mapped = n;
    return n;
}

/* ---- RSP task hook (platform equivalent of the RSP) ----------------------
 * 0x8000DF80 (symbol file: osSpTaskLoad_full, "load RSP task microcode and
 * data") is where libultra hands an OSTask to the RSP. HOST (class h,
 * references/boot-and-threads.md): instead of loading IMEM/DMEM, an audio task (type 2) goes to the
 * high-level mixer and a gfx task (type 1) is recorded for the HLE renderer.
 * No ported function reaches it today (the scheduler / audio thread / DL
 * builders are not ported), so it is armed but idle; see  */
static PPRet h_sp_task_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 t = a[0].v.i;
    if (!gc_addr_valid(t, 0x40)) return r;
    u32 type = gc_r32(t + 0x00);
    if (type == 2) gc_audio_sp_task_start(t);   /* RSP stage: SFD blocks -> mixer (game/audio) */
    else if (type == 1) { g_last_gfx_task = t; g_gfx_tasks++; }
    return r;
}
static const PPPortInfo hi_sp_task = { "osSpTaskLoad(hle)", 0x8000DF80u, "i", 'v', 32, h_sp_task_load, 'h' };
long gcb_gfx_tasks(void) { return g_gfx_tasks; }

/* ---- threaded boot path (references/boot-and-threads.md,  P5) ----------------------------
 * The app's default run (GameCore.swift sets RUSH_BOOT=1 before gcb_init, so gcb_init
 * leaves out the snapshot-path hooks): instead of a start image + gcb_step, the game boots from its
 * own decompiled spine (game/boot boot_run: IPL3 copy of data/boot.bin,
 * boot thread, scheduler, game_loop 0x800FD464 ...) on a host thread. The
 * host provides only hardware (boot.h hooks):
 *   retrace  one VI field per host tick: the boot thread waits until the app
 *            granted the field (gcb_boot_tick, 60 Hz from wall time);
 *   pad      port 0 = gcb_set_pad, four controllers present (as every capture);
 *   sp_task  the RSP: an audio task (type 2) goes to gc_audio_sp_task_start
 *            (high-level mixer -> audio_out ring -> AudioOutput.swift); a gfx
 *            task (type 1) is the frame the HLE renderer shows: the mirror is
 *            copied at that moment (the DL is complete when the scheduler
 *            starts the task) and interpreted off-thread like a live frame.
 * Exclusive per process: boot_run installs blocking OS entries (threads,
 * queues) in the dispatch, which the snapshot path (gcb_step) does not use. */
#include "boot/boot.h"
#include <pthread.h>
static int g_boot;
static pthread_mutex_t g_bm = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_bc = PTHREAD_COND_INITIALIZER;
static long g_boot_granted;
static int g_boot_stop, g_boot_rc = 1, g_boot_alive;
static u32 g_boot_field_now;
typedef struct HleSnap HleSnap;
static HleSnap *g_boot_snap;   /* the newest frame the boot thread recorded (under g_bm) */
static void hle_boot_record(uint32_t task);
static uint32_t g_boot_task;
static long g_boot_gfx, g_boot_audio;
static char g_boot_dir[1024];
static int bh_retrace(void *u, u32 field)
{
    (void)u;
    pthread_mutex_lock(&g_bm);
    g_boot_field_now = field;
    while (!g_boot_stop && (long)field >= g_boot_granted) pthread_cond_wait(&g_bc, &g_bm);
    int stop = g_boot_stop;
    pthread_mutex_unlock(&g_bm);
    return stop;
}
static void bh_pad(void *u, int ch, u16 *b, s8 *x, s8 *y, int *present)
{
    (void)u;
    *present = 1;
    if (ch < 0 || ch > 3) return;
    *b = g_pads[ch].button; *x = g_pads[ch].stick_x; *y = g_pads[ch].stick_y;
}
static void bh_sp(void *u, const struct OSScTask *sc_task, u32 type)
{
    (void)u;
    if (type == 2) { gc_audio_task_hook = count_task; gc_audio_sp_task_start(sc_task); g_boot_audio++; return; }
    if (type != 1) return;
    uint32_t task = nat_map_n64(&sc_task->task_type);   /* the OSTask of the frame's record: the renderer reads it through the model's address view */
    pthread_mutex_lock(&g_bm);
    hle_boot_record(task);   /* on this thread: the state is the boot thread's */
    g_boot_task = task; g_boot_gfx++;
    pthread_mutex_unlock(&g_bm);
}
static void *boot_thread(void *arg)
{
    (void)arg;
    BootConfig cfg; memset(&cfg, 0, sizeof cfg);
    cfg.resources = g_boot_dir;
    cfg.hooks.retrace = bh_retrace; cfg.hooks.pad = bh_pad; cfg.hooks.sp_task = bh_sp;
    g_boot_rc = boot_run(&cfg);
    pthread_mutex_lock(&g_bm); g_boot_alive = 0; pthread_mutex_unlock(&g_bm);
    fprintf(stderr, "[gcb boot] boot_run returned %d\n", g_boot_rc);
    return NULL;
}
/* ---- optional extra (NOT original behaviour, off by default; ) ----
 * "Show EXIT GAME": the MAIN MENU's hidden row 9 EXIT GAME (references/unlocks-and-cheats.md, references/hidden-and-cut-content.md
 * sec. 7.2 #3). The ROM gates each row with the build-constant enable table
 * 0x803B65E4 (front-end image data, `01 01 01 01 01 00 00 00 00 00`, reloaded
 * from the cartridge every time the front-end image is loaded; no instruction
 * writes it). With the option on, byte +9 is 1 in every load of that image, as
 * if the image's data had it: the first port reached after a load that left the
 * front-end image resident (boot_res_overlay == 1, a new inflate) writes it,
 * before anything can read the table. Everything else is the game's own code:
 * the menu shows the row (0x803ADDA8), and A on it runs the row-9 case of the
 * main-menu handler 0x80390418: 0x800C87F4, 0x800C878C (sound-thread commands),
 * then the empty 0x800EE7AC (jr ra). The native handler: when the game calls
 * 0x800EE7AC from that case (state 0x10, selected row 0x803B6A68 == 9) the
 * request flag is set; the app quits to the desktop (Game.updateBoot). The empty
 * function itself still runs. Boot path only (the app's default run, where GameCore
 * sets RUSH_BOOT=1 before gcb_init; not the RUSH_VENUE quick start). */
extern void (*race_load_spin_hook)(void);   /* game/race/race_load.c */
static volatile int g_exit_game_opt, g_exit_game_req;
static u32 g_exit_game_seen = 0xFFFFFFFFu;
/* ---- optional extra (NEW, NOT original behaviour, off by default; references/unlocks-and-cheats.md) ----
 * "Unlock all": every track, stunt arena, OBSTACLE, battle arena, car, circuit and car part
 * available, through the game's own ALL CARS / ALL TRACKS / ALL PARTS cheat switches and its own
 * unlock recompute 0x800F2A28 (the developer-name backdoor's mechanism, references/unlocks-and-cheats.md). Nothing
 * of it is saved on the Controller Pak. The code is shared with the headless runner
 * (tools/playable/run --unlock-all): gcb_unlock_all.h. Boot path only. */
#include "gcb_unlock_all.h"
void gcb_set_unlock_all_option(int on) { gcb_ua_on = on != 0; }
void gcb_unlock_all_counts(long *applied, long *recomputes)
{
    if (applied) *applied = gcb_ua_applied;
    if (recomputes) *recomputes = gcb_ua_recomputes;
}
static void boot_reach(const PPPortInfo *p)
{
    gcb_ua_reach(p);
    if (!g_exit_game_opt) return;
    if (boot_res_overlay == 1 && boot_stats.inflates != g_exit_game_seen) {
        g_exit_game_seen = boot_stats.inflates;
        nat_bridge_menu_row_enable(9);
    }
    if (p && p->addr == 0x800EE7ACu && nat_bridge_game_state() == 0x10u && nat_bridge_menu_selected() == 9) g_exit_game_req = 1;
}
void gcb_set_exit_game_option(int on) { g_exit_game_opt = on != 0; }
int  gcb_exit_game_requested(void) { return g_exit_game_req; }
/* the ONLINE screens (NEW, opt-in; game/boot/boot_online.c, references/front-end-screens.md) */
void gcb_set_online_option(int on) { boot_online_set(on); }

int gcb_boot_start(const char *resources)
{
    gcb_init();
    if (g_boot) return 0;
    pp_port_reach_hook = (g_exit_game_opt || gcb_ua_on) ? boot_reach : NULL;
    /* the threaded boot can wait where the game spins on the in-flight gfx task count
     * (game/race/race_load.c 0x800A5BB8, frontend fe10_*): hand hardware time on,
     * as the standalone child does (gcb_standalone_run) */
    race_load_spin_hook = boot_os_spin;
    snprintf(g_boot_dir, sizeof g_boot_dir, "%s", resources);
    g_boot = 1; g_boot_alive = 1;
    pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 16u << 20);
    pthread_t t;
    if (pthread_create(&t, &at, boot_thread, NULL) != 0) { g_boot = 0; g_boot_alive = 0; return -1; }
    pthread_detach(t);
    return 0;
}
int gcb_booted(void) { return g_boot; }

/* ---- controller accessories ---- */
int gcb_pak_set(int port, int kind, const char *path) { return boot_pak_insert(port, kind, path); }
int gcb_pak_kind(int port) { return boot_pak_kind(port); }
int gcb_rumble(int port) { return boot_pak_motor(port); }
int gcb_pak_setup(const char *dir)
{
    const char *spec = getenv("RUSH_PAK");
    if (!spec || !*spec) spec = "1:mem";
    if (!strcmp(spec, "none")) { fprintf(stderr, "[pak] RUSH_PAK=none: no accessories\n"); return 0; }
    int n = 0;
    for (const char *c = spec; *c;) {
        int port = atoi(c) - 1;
        const char *k = strchr(c, ':');
        if (port < 0 || port > 3 || !k) { fprintf(stderr, "[pak] RUSH_PAK=%s: expected P:mem|rumble|none,...\n", spec); break; }
        int kind = !strncmp(k + 1, "mem", 3) ? BOOT_PAK_MEM : !strncmp(k + 1, "rumble", 6) ? BOOT_PAK_RUMBLE : BOOT_PAK_NONE;
        char path[1200];
        snprintf(path, sizeof path, "%s/controller_pak_%d.mpk", dir ? dir : ".", port + 1);
        if (kind == BOOT_PAK_MEM) {
            int rc = boot_pak_insert(port, kind, dir ? path : NULL);
            fprintf(stderr, "[pak] controller %d: Controller Pak %s%s\n", port + 1, dir ? path : "(memory)", rc ? " (file not usable: memory only)" : "");
        } else if (kind == BOOT_PAK_RUMBLE) {
            boot_pak_insert(port, kind, NULL);
            fprintf(stderr, "[pak] controller %d: Rumble Pak\n", port + 1);
        } else {
            boot_pak_insert(port, kind, NULL);
        }
        n += kind != BOOT_PAK_NONE;
        const char *nx = strchr(c, ',');
        if (!nx) break;
        c = nx + 1;
    }
    return n;
}
long gcb_boot_tick(void)
{
    pthread_mutex_lock(&g_bm);
    long f = ++g_boot_granted;
    pthread_cond_broadcast(&g_bc);
    pthread_mutex_unlock(&g_bm);
    return f;
}
void gcb_boot_info(GcbBootInfo *o)
{
    memset(o, 0, sizeof *o);
    o->running = g_boot && g_boot_alive;
    o->field = g_boot_field_now;
    o->granted = g_boot_granted;
    o->frames = nat_bridge_game_frames();   /* game_loop passes */
    o->state = nat_bridge_game_state();
    o->gfx_tasks = g_boot_gfx; o->audio_tasks = g_boot_audio;
    u32 a[64]; long n[64]; const char *l[64];
    o->stubs = pp_stub_stats(a, n, l, 64);
    for (int i = 0; i < o->stubs && i < 8; i++) o->stub_addr[i] = a[i];
}

/* ---- standalone start ----------------------------
 * No snapshot and no injected menu state: the game's own boot and every menu screen
 * it shows on the way (title, main menu, CHEATS when a choice is locked, players
 * screen, SELECT MODE, SELECT TRACK, car select: C ports, game/boot +
 * game/frontend/fe10_*.c), driven by controller presses only, then the game's own
 * race load. The menu choices are made the way a player (and the emulator captures,
 * tools/gate/emu/capture_load10.py) makes them:
 *   START 300 / 360 -> main menu;
 *   [a locked venue (TRACK 5/6, BATTLE 5-8, STUNT 2-4, OBSTACLE) or car (6-12) on a
 *    fresh profile: the CHEATS-menu code (code record 21) on the main menu, D-down x5,
 *    A -> CHEATS; item 14 ALL CARS / 15 ALL TRACKS: D-down to it, its code, D-right =
 *    ON; B -> main menu, D-up x5 -> PLAYERS. The code steps are the CHEATS screen's own
 *    code records, read from the mirror (ovl_a data 0x803B3460, 0xA4 bytes each: +0
 *    count, +4 held words, +0x54 pressed words, game button bits)];
 *   [battle: D-right = 2 players] A -> players screen, A (battle: A on pad 2 too) ->
 *   SELECT MODE D-down x {race 0, battle 3, stunt 4, obstacle 5} A -> SELECT TRACK
 *   D-right x (venue - the mode's first venue) A -> car select D-right x the car's
 *   position in the screen's own car order (fresh profile 2 3 0 1 4 5; with ALL CARS
 *   2 3 0 1 7 4 5 6 8 9 10 11 12) A (battle: pad 2 first).
 * HOST parts: the pad (four pads, no Controller Pak, references/boot-and-threads.md), the stop point
 * (the first retrace at which 0x801174B4 holds 0x200000, + delay), and fork() so that
 * boot_run's blocking OS entries never reach this process. The development pokes
 * (rq->pokes) are written at the first car-select frame. */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <process.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#endif
extern void (*race_load_spin_hook)(void);   /* game/race/race_load.c */
static const GcbStandaloneReq *g_sa_rq;
static GcbStandaloneInfo *g_sa_info;
static int g_sa_injected, g_sa_done;
typedef struct { u32 f0, f1; u16 b; int pad; } SaPress;
#define SA_MAXP 512
static SaPress g_sa_p[SA_MAXP];
static int g_sa_np = -1;   /* -1: not built yet (the cheat codes are read once the main menu is resident) */
/* game button bits -> N64 controller word (via the mupen64plus BUTTONS layout, as the captures) */
static u16 sa_raw(u32 g)
{
    static const u32 tab[][2] = { {0x1, 0x10}, {0x2, 0x80}, {0x4, 0x40}, {0x80, 0x20}, {0x100, 0x2000}, {0x200, 0x1000},
                                  {0x400, 0x8}, {0x800, 0x4}, {0x1000, 0x2}, {0x2000, 0x1}, {0x4000, 0x800},
                                  {0x8000, 0x400}, {0x10000, 0x200}, {0x20000, 0x100} };
    u32 m = 0;
    for (unsigned i = 0; i < sizeof tab / sizeof tab[0]; i++) if (g & tab[i][0]) m |= tab[i][1];
    return (u16)(((m & 0xFF) << 8) | (m >> 8));
}
static void sa_add(u32 *f, u16 b, u32 hold, u32 gap, int pad)
{
    if (g_sa_np < SA_MAXP) g_sa_p[g_sa_np++] = (SaPress){ *f, *f + hold, b, pad };
    *f += gap;
}
static void sa_code(u32 *f, int k)
{
    int n;
    u32 held[20], pressed[20];
    if (!nat_bridge_cheat_code(k, &n, held, pressed)) return;
    for (int i = 0; i < n && i < 20; i++) {
        u16 h = sa_raw(held[i]), p = sa_raw(pressed[i]);
        if (h) sa_add(f, h, 8, 8, 0);
        sa_add(f, (u16)(h | p), 12, 28, 0);
    }
}
static void sa_build(const GcbStandaloneReq *rq)
{
    static const int cm[13] = { 2, 3, 0, 1, 4, 5, -1, -1, -1, -1, -1, -1, -1 };          /* fresh profile */
    static const int cma[13] = { 2, 3, 0, 1, 5, 6, 7, 4, 8, 9, 10, 11, 12 };             /* with ALL CARS */
    int path = rq->path, v = rq->venue;
    int locked_v = v == 4 || v == 5 || (v >= 10 && v <= 13) || (v >= 15 && v <= 18);
    int locked_c = 0;
    for (int k = 0; k < (path == GCB_SA_BATTLE ? 2 : 1); k++) if (rq->car[k] >= 6) locked_c = 1;
    g_sa_np = 0;
    u32 f = 300;
    sa_add(&f, 0x1000, 6, 60, 0); sa_add(&f, 0x1000, 6, 60, 0);   /* START x2 -> main menu (~362) */
    if (rq->stop == GCB_SA_MAINMENU) return;
    if ((locked_v || locked_c) && rq->stop == GCB_SA_GRID) {
        sa_code(&f, 21); f += 40;                              /* the CHEATS-menu code */
        for (int i = 0; i < 5; i++) sa_add(&f, 0x0400, 6, 20, 0);
        sa_add(&f, 0x8000, 6, 80, 0);                          /* A -> CHEATS */
        int sel = 0, items[2], ni = 0;
        if (locked_c) items[ni++] = 14;
        if (locked_v) items[ni++] = 15;
        for (int j = 0; j < ni; j++) {
            while (sel < items[j]) { sa_add(&f, 0x0400, 6, 20, 0); sel++; }
            f += 20; sa_code(&f, items[j]); f += 20;
            sa_add(&f, 0x0100, 6, 30, 0);                      /* D-right = ON */
        }
        sa_add(&f, 0x4000, 6, 80, 0);                          /* B -> main menu */
        for (int i = 0; i < 5; i++) sa_add(&f, 0x0800, 6, 20, 0);   /* D-up x5 -> PLAYERS */
        f += 40;
    }
    if (f < 420) f = 420;
    /* PLAYERS row: D-right = 2 players, 20 fields before the A (after the D-ups when CHEATS ran) */
    if (path == GCB_SA_BATTLE) { u32 g = f - 20; sa_add(&g, 0x0100, 6, 0, 0); }
    sa_add(&f, 0x8000, 6, 60, 0);                              /* A -> players screen */
    if (path == GCB_SA_BATTLE) { u32 g = f; sa_add(&g, 0x8000, 6, 0, 1); }
    sa_add(&f, 0x8000, 6, 60, 0);                              /* A -> SELECT MODE */
    if (rq->stop == GCB_SA_MODESELECT) return;
    int downs = path == GCB_SA_STUNT ? 4 : path == GCB_SA_BATTLE ? 3 : path == GCB_SA_OBSTACLE ? 5 : 0;
    int first = path == GCB_SA_STUNT ? 14 : path == GCB_SA_BATTLE ? 6 : path == GCB_SA_OBSTACLE ? 18 : 0;
    for (int i = 0; i < downs; i++) sa_add(&f, 0x0400, 6, 20, 0);
    sa_add(&f, 0x8000, 6, 60, 0);                              /* A -> SELECT TRACK */
    for (int i = 0; i < v - first; i++) sa_add(&f, 0x0100, 6, 30, 0);   /* D-right x venue offset */
    f += 30;
    sa_add(&f, 0x8000, 6, 100, 0);                             /* A -> car select */
    for (int k = (path == GCB_SA_BATTLE ? 1 : 0); k >= 0; k--) {
        int c = rq->car[k] < 0 ? 2 : rq->car[k] > 12 ? 12 : rq->car[k];
        int mv = locked_c ? cma[c] : cm[c];
        if (mv < 0) mv = 0;
        for (int i = 0; i < mv; i++) sa_add(&f, 0x0100, 6, 40, k);
    }
    f += 20;
    if (path == GCB_SA_BATTLE) sa_add(&f, 0x8000, 6, 20, 1);   /* player 2 confirms first (pad 2) */
    sa_add(&f, 0x8000, 6, 60, 0);                              /* A: the race */
}
static void sa_pad(void *u, int ch, u16 *b, s8 *x, s8 *y, int *present)
{
    (void)u;
    *present = 1; *b = 0; *x = 0; *y = 0;
    u32 f = boot_os_field();
    /* build once the main menu's overlay (the CHEAT code records) is resident: field 400 */
    if (g_sa_np < 0 && f >= 400) sa_build(g_sa_rq);
    if (g_sa_np < 0) {   /* before field 400: only the two STARTs */
        if ((f >= 300 && f < 306) || (f >= 360 && f < 366)) *b = ch == 0 ? 0x1000 : 0;
        return;
    }
    for (int i = 0; i < g_sa_np; i++) if (g_sa_p[i].pad == ch && f >= g_sa_p[i].f0 && f < g_sa_p[i].f1) *b |= g_sa_p[i].b;
}
/* game thread: the development pokes at the first car-select frame (frame_submit_and_poll_inputs entry) */
static void sa_reach(const PPPortInfo *p)
{
    if (g_sa_injected || !p || p->addr != 0x800C9AE0u) return;
    if (nat_bridge_game_state() != 0x100u) return;
    const GcbStandaloneReq *rq = g_sa_rq;
    g_sa_injected = 1; g_sa_info->inject_field = boot_os_field();
    for (int i = 0; i < rq->npokes; i++) {
        const GcbPoke *k = &rq->pokes[i];
        if (k->size == 1) gc_w8(k->addr, (u8)k->value); else if (k->size == 2) gc_w16(k->addr, (u16)k->value); else gc_w32(k->addr, k->value);
    }
}
static int sa_retrace(void *u, u32 field)
{
    (void)u;
    const GcbStandaloneReq *rq = g_sa_rq; GcbStandaloneInfo *in = g_sa_info;
    u32 st = nat_bridge_game_state();
    static int trace = -1, seen;
    if (trace < 0) { const char *e = getenv("GCB_SA_TRACE"); trace = e && e[0] == '1'; }
    if (trace) {   /* dev: every loud stub with the field / state of its first call */
        u32 a[256]; long c[256]; const char *l[256];
        int n = pp_stub_stats(a, c, l, 256);
        for (int i = seen; i < n && i < 256; i++)
            fprintf(stderr, "SA-STUB field=%u state=0x%08X addr=0x%08X label=%s\n", field, st, a[i], l[i] ? l[i] : "?");
        if (n > seen) seen = n;
    }
    u32 maxf = rq->max_fields > 0 ? (u32)rq->max_fields : 3000u;
    if (field >= maxf) { snprintf(in->error, sizeof in->error, "stop point not reached by field %u (state 0x%08X)", field, st); return 1; }
    if (rq->stop == GCB_SA_MAINMENU || rq->stop == GCB_SA_MODESELECT) {
        /* the main menu (0x10, entered at field ~362 by the START at 360) before the A at 420;
         * SELECT MODE (0x40, entered at field ~482) before the first D-down / A at 540 */
        u32 want = rq->stop == GCB_SA_MAINMENU ? 0x10u : 0x40u, at = rq->stop == GCB_SA_MAINMENU ? 410u : 530u;
        if (field >= at) {
            if (st != want) { snprintf(in->error, sizeof in->error, "field %u: state 0x%08X, not 0x%X", field, st, want); return 1; }
            in->ok = 1; in->inject_field = field; g_sa_done = 1; return 1;
        }
        return 0;
    }
    if (g_sa_injected && !in->grid_field && (st & 0x200000u)) in->grid_field = field;
    /* the stop: the first retrace of the first race frame (state 0x200000) + delay */
    if (in->grid_field && field >= in->grid_field + (u32)(rq->grid_delay > 0 ? rq->grid_delay : 0)) {
        in->ok = 1; g_sa_done = 1; return 1;
    }
    return 0;
}
static void sa_fill_info(GcbStandaloneInfo *in)
{
    in->field = boot_os_field();
    in->frames = nat_bridge_game_frames();
    in->state = nat_bridge_game_state();
    u32 a[64]; long n[64]; const char *l[64];
    in->stubs = pp_stub_stats(a, n, l, 64);
    for (int i = 0; i < in->stubs && i < 16; i++) in->stub_addr[i] = a[i];
}
void gcb_standalone_venue(int venue, int car, GcbStandaloneReq *o)
{
    memset(o, 0, sizeof *o);
    o->stop = GCB_SA_GRID;
    o->venue = venue;
    for (int i = 0; i < 4; i++) o->car[i] = car;
    /* tracks through SINGLE RACE, OBSTACLE 1 through OBSTACLE (unlocked on the CHEATS
     * screen, references/front-end-screens.md), stunt arenas through STUNT, battle arenas through
     * BATTLE (the ROM's mode table 0x803B4679 needs two players) */
    o->path = (venue >= 14 && venue <= 17) ? GCB_SA_STUNT : (venue >= 6 && venue <= 13) ? GCB_SA_BATTLE
            : venue == 18 ? GCB_SA_OBSTACLE : GCB_SA_RACE;
}
int gcb_standalone_run(const char *resources, const GcbStandaloneReq *rq, GcbStandaloneInfo *info)
{
    memset(info, 0, sizeof *info);
#ifdef _WIN32
    _putenv_s("RUSH_BOOT", "1");   /* gcb_init: no snapshot-path hooks */
#else
    setenv("RUSH_BOOT", "1", 1);   /* gcb_init: no snapshot-path hooks */
#endif
    gcb_init();
    g_sa_rq = rq; g_sa_info = info; g_sa_injected = 0; g_sa_done = 0; g_sa_np = -1;
    race_load_spin_hook = boot_os_spin;
    pp_port_reach_hook = sa_reach;
    BootConfig cfg; memset(&cfg, 0, sizeof cfg);
    cfg.resources = resources;
    cfg.hooks.retrace = sa_retrace; cfg.hooks.pad = sa_pad;
    int rc = boot_run(&cfg);
    pp_port_reach_hook = NULL;
    sa_fill_info(info);
    if (rc != 0 && !info->error[0]) snprintf(info->error, sizeof info->error, "boot_run failed (%d): resources folder?", rc);
    return info->ok ? 0 : -1;
}
/* shipped-port audit: the app's dispatch table in its default configuration
 * (RUSH_BOOT=1 as GameCore.swift sets it, gcb_init, then boot_install as boot_run does) written
 * by boot_list_ports; tools/gate/standalone_app.sh --list-ports FILE. Returns the rows or -1. */
int gcb_list_ports(const char *path)
{
#ifdef _WIN32
    _putenv_s("RUSH_BOOT", "1");
#else
    setenv("RUSH_BOOT", "1", 1);
#endif
    gcb_init();
    boot_install();
    FILE *f = fopen(path, "w");
    if (!f) return -1;
    int n = boot_list_ports(f);
    fclose(f);
    return n;
}
/* code-guard spans of a start image (the fork child's guarded code pages; none on Windows) */
typedef struct { u32 n; GuardSpan s[GCB_GUARD_SPANS]; } SaSpans;
#ifdef _WIN32
/* HOST (Windows): there is no fork(). The child is a fresh copy of this
 * executable started with `--gcb-sa-child <in> <out>` (the app's main() hands
 * it to gcb_sa_child_main before anything else). <in> carries the request,
 * its pokes and the resources path; the child runs gcb_standalone_run (which
 * does its own gcb_init, as the forked child's boot_install path does) and
 * writes the info + the mirror at the stop point to <out>. Same bytes as the
 * fork: the run is deterministic and only depends on the request and the
 * resources folder (tools/gate/standalone_app --fork == without). */
static int sa_tmp_path(char *out, size_t n, const char *tag)
{
    char dir[MAX_PATH];
    DWORD k = GetTempPathA(sizeof dir, dir);
    if (!k || k >= sizeof dir) return -1;
    static long seq;
    snprintf(out, n, "%srush_sa_%lu_%ld_%s.bin", dir, (unsigned long)GetCurrentProcessId(), ++seq, tag);
    return 0;
}
static int sa_fork(const char *resources, const GcbStandaloneReq *rq, GcbStandaloneInfo *info, u8 *img, SaSpans *spans)
{
    memset(info, 0, sizeof *info);
    memset(spans, 0, sizeof *spans);   /* the code guard is off on Windows: no spans to re-guard */
    gcb_init();
    char in[MAX_PATH + 64], out[MAX_PATH + 64], exe[MAX_PATH];
    if (sa_tmp_path(in, sizeof in, "req") || sa_tmp_path(out, sizeof out, "img")
        || !GetModuleFileNameA(NULL, exe, sizeof exe)) {
        snprintf(info->error, sizeof info->error, "temp/exe path failed"); return -1;
    }
    FILE *f = fopen(in, "wb");
    if (!f) { snprintf(info->error, sizeof info->error, "cannot write %s", in); return -1; }
    GcbStandaloneReq r = *rq; r.pokes = NULL;
    int np = rq->npokes > 0 && rq->pokes ? rq->npokes : 0; r.npokes = np;
    u32 rl = (u32)strlen(resources);
    fwrite(&r, sizeof r, 1, f);
    if (np) fwrite(rq->pokes, sizeof(GcbPoke), (size_t)np, f);
    fwrite(&rl, sizeof rl, 1, f);
    fwrite(resources, 1, rl, f);
    fclose(f);
    char cmd[3 * MAX_PATH + 256];
    snprintf(cmd, sizeof cmd, "\"%s\" --gcb-sa-child \"%s\" \"%s\"", exe, in, out);
    fflush(NULL);
    STARTUPINFOA si; PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si); si.cb = sizeof si;
    memset(&pi, 0, sizeof pi);
    if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
        remove(in);
        snprintf(info->error, sizeof info->error, "CreateProcess failed (%lu)", (unsigned long)GetLastError()); return -1;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD status = 0; GetExitCodeProcess(pi.hProcess, &status);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    remove(in);
    int bad = 1;
    f = fopen(out, "rb");
    if (f) {
        bad = fread(info, sizeof *info, 1, f) != 1;
        if (!bad && info->ok && fread(img, 1, GC_RDRAM_SIZE, f) != GC_RDRAM_SIZE) bad = 1;
        fclose(f);
    }
    remove(out);
    if (bad) {
        if (!info->error[0] || info->ok)
            snprintf(info->error, sizeof info->error, "standalone child: no start image from the child (exit 0x%lX%s)", (unsigned long)status,
                     status == 3 ? ": its write failed (child's stderr)" : "");
        info->ok = 0; return -1;
    }
    return info->ok ? 0 : -1;
}
int gcb_sa_child_main(int argc, char **argv)
{
    if (argc < 4) return 2;
    FILE *f = fopen(argv[2], "rb");
    if (!f) return 3;
    static GcbStandaloneReq r;
    u32 rl = 0;
    if (fread(&r, sizeof r, 1, f) != 1) { fclose(f); return 3; }
    GcbPoke *pk = NULL;
    if (r.npokes > 0) {
        pk = (GcbPoke *)calloc((size_t)r.npokes, sizeof *pk);
        if (!pk || fread(pk, sizeof *pk, (size_t)r.npokes, f) != (size_t)r.npokes) { fclose(f); return 3; }
    }
    r.pokes = pk;
    if (fread(&rl, sizeof rl, 1, f) != 1 || rl > 4096) { fclose(f); return 3; }
    char *res = (char *)calloc(rl + 1, 1);
    if (!res || fread(res, 1, rl, f) != rl) { fclose(f); return 3; }
    fclose(f);
    GcbStandaloneInfo ci;
    gcb_standalone_run(res, &r, &ci);
    /* as the forked child: the info, then (ok only) the mirror; the code guard is
     * off on Windows (no spans, nothing to lift). A failed write is reported on
     * stderr and in the exit status (3), never as a clean exit. */
    FILE *o = fopen(argv[3], "wb");
    int bad = !o || fwrite(&ci, sizeof ci, 1, o) != 1;
    if (!bad && ci.ok) bad = fwrite(gc_rdram, 1, GC_RDRAM_SIZE, o) != GC_RDRAM_SIZE;
    if (o && fclose(o) != 0) bad = 1;
    if (bad) fprintf(stderr, "gcb standalone child: write of the start image to %s failed\n", argv[3]);
    fflush(NULL);
    /* the N64 threads are parked host threads: never unwind (as the forked child's _exit) */
    TerminateProcess(GetCurrentProcess(), bad ? 3 : ci.ok ? 0 : 1);
    return bad ? 3 : ci.ok ? 0 : 1;
}
#else
static int read_full(int fd, void *buf, size_t n)
{
    u8 *p = (u8 *)buf;
    while (n) { ssize_t r = read(fd, p, n); if (r <= 0) return -1; p += r; n -= (size_t)r; }
    return 0;
}
static int write_full(int fd, const void *buf, size_t n)
{
    const u8 *p = (const u8 *)buf;
    while (n) { ssize_t r = write(fd, p, n); if (r <= 0) return -1; p += r; n -= (size_t)r; }
    return 0;
}
/* fork + run in the child; the child's mirror comes back through a pipe. The
 * hand entries gcb_init installed for the snapshot-free step path are either
 * replaced by boot_install in the child (osSendMesg / osJamMesg: boot_os) or
 * never reached by the boot (0x8000DF80), so the child runs exactly the
 * boot configuration (tools/gate/standalone_app --fork == without: same bytes).
 * Pipe: GcbStandaloneInfo, then (ok only) u32 n + n code-guard spans + the 8 MB
 * mirror. Code guard (RUSH_GUARD_CODE=1): the child's code pages are PROT_NONE,
 * and write() from them fails with EFAULT; the child reads its guarded spans
 * (guard_spans), lifts them (gc_guard_remove_overlapping: those pages hold
 * zeros) and sends the spans, so the parent re-guards the same pages of the
 * session it starts (sa_install). A failed write is reported by the child on
 * stderr and in its exit status, never as a clean exit. */
#define SA_CHILD_WRITE_FAILED 3
#define SA_CHILD_GUARD_QUERY 4
static int sa_fork(const char *resources, const GcbStandaloneReq *rq, GcbStandaloneInfo *info, u8 *img, SaSpans *spans)
{
    memset(info, 0, sizeof *info);
    memset(spans, 0, sizeof *spans);
    gcb_init();
    int fd[2];
    if (pipe(fd) != 0) { snprintf(info->error, sizeof info->error, "pipe failed: %s", strerror(errno)); return -1; }
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) { close(fd[0]); close(fd[1]); snprintf(info->error, sizeof info->error, "fork failed: %s", strerror(errno)); return -1; }
    if (pid == 0) {
        close(fd[0]);
        GcbStandaloneInfo ci;
        gcb_standalone_run(resources, rq, &ci);
        SaSpans cs; memset(&cs, 0, sizeof cs);
        if (ci.ok) {
            int n = guard_spans(cs.s, GCB_GUARD_SPANS);
            if (n < 0) {
                fprintf(stderr, "gcb standalone child: code guard: cannot query the mirror's page protection\n");
                _exit(SA_CHILD_GUARD_QUERY);
            }
            cs.n = (u32)n;
            guard_lift_all();   /* the transfer reads every page; the parent re-guards the spans */
        }
        const char *what = "info";
        int bad = write_full(fd[1], &ci, sizeof ci);
        if (!bad && ci.ok) { what = "code-guard spans"; bad = write_full(fd[1], &cs, sizeof cs); }
        if (!bad && ci.ok) { what = "8 MB mirror"; bad = write_full(fd[1], gc_rdram, GC_RDRAM_SIZE); }
        if (bad) {
            int e = errno;
            fprintf(stderr, "gcb standalone child: write of the %s to the parent failed: %s\n", what, strerror(e));
            _exit(SA_CHILD_WRITE_FAILED);
        }
        close(fd[1]);
        _exit(ci.ok ? 0 : 1);   /* the N64 threads are parked host threads: never unwind */
    }
    close(fd[1]);
    const char *what = "info";
    int bad = read_full(fd[0], info, sizeof *info);
    if (!bad && info->ok) { what = "code-guard spans"; bad = read_full(fd[0], spans, sizeof *spans); }
    if (!bad && info->ok) { what = "8 MB mirror"; bad = read_full(fd[0], img, GC_RDRAM_SIZE); }
    close(fd[0]);
    int status = 0; waitpid(pid, &status, 0);
    if (!bad && spans->n > GCB_GUARD_SPANS) bad = 1;
    if (bad) {
        char why[96];
        if (WIFSIGNALED(status)) snprintf(why, sizeof why, "killed by signal %d", WTERMSIG(status));
        else if (WIFEXITED(status) && WEXITSTATUS(status) == SA_CHILD_WRITE_FAILED) snprintf(why, sizeof why, "exit %d: its write to the pipe failed (child's stderr)", SA_CHILD_WRITE_FAILED);
        else if (WIFEXITED(status) && WEXITSTATUS(status) == SA_CHILD_GUARD_QUERY) snprintf(why, sizeof why, "exit %d: code-guard page query failed", SA_CHILD_GUARD_QUERY);
        else if (WIFEXITED(status) && WEXITSTATUS(status) == 86) snprintf(why, sizeof why, "exit 86: code guard stop (child's stderr)");
        else if (WIFEXITED(status)) snprintf(why, sizeof why, "exit %d", WEXITSTATUS(status));
        else snprintf(why, sizeof why, "status 0x%X", status);
        if (!info->error[0] || info->ok) snprintf(info->error, sizeof info->error, "standalone child: no %s from the child (%s)", what, why);
        info->ok = 0;
        return -1;
    }
    return info->ok ? 0 : -1;
}
#endif /* _WIN32 */
/* HOST: a few start states are kept in memory (the run is deterministic: the
 * same request gives the same bytes), so the self-tests' repeated loads of
 * one venue cost one boot. Requests with development pokes are not cached. */
typedef struct { GcbStandaloneReq key; char res[512]; u8 *img; GcbStandaloneInfo info; SaSpans spans; unsigned long used; } SaCache;
static SaCache g_sa_cache[6];
static unsigned long g_sa_clock;
static int sa_same(const SaCache *c, const char *res, const GcbStandaloneReq *rq)
{
    const GcbStandaloneReq *k = &c->key;
    return c->img && !strcmp(c->res, res) && k->stop == rq->stop && k->grid_delay == rq->grid_delay && k->max_fields == rq->max_fields
        && k->path == rq->path && k->venue == rq->venue && !memcmp(k->car, rq->car, sizeof k->car);
}
static const u8 *sa_image(const char *res, const GcbStandaloneReq *rq, GcbStandaloneInfo *info, const SaSpans **spans)
{
    int cache = rq->npokes == 0 && strlen(res) < sizeof g_sa_cache[0].res;
    if (cache)
        for (int i = 0; i < 6; i++)
            if (sa_same(&g_sa_cache[i], res, rq)) {
                g_sa_cache[i].used = ++g_sa_clock; *info = g_sa_cache[i].info;
                if (spans) *spans = &g_sa_cache[i].spans;
                return g_sa_cache[i].img;
            }
    int v = 0;
    for (int i = 1; i < 6; i++) if (g_sa_cache[i].used < g_sa_cache[v].used) v = i;
    SaCache *c = &g_sa_cache[v];
    if (!c->img) c->img = (u8 *)malloc(GC_RDRAM_SIZE);
    if (!c->img) { memset(info, 0, sizeof *info); snprintf(info->error, sizeof info->error, "out of memory"); return NULL; }
    c->used = 0; c->res[0] = 0;
    if (sa_fork(res, rq, info, c->img, &c->spans) != 0) return NULL;
    if (cache) { c->key = *rq; c->key.pokes = NULL; snprintf(c->res, sizeof c->res, "%s", res); c->info = *info; c->used = ++g_sa_clock; }
    if (spans) *spans = &c->spans;
    return c->img;
}
/* HOST: at the stop point (a retrace hook) the boot's RCP may still hold the
 * gfx task the game thread just submitted (the scheduler's RSP queue sc+0x78,
 * RSP queue depth 0x80114730 = 1). On the N64 the RCP finishes it within the
 * field and the scheduler posts the task's done message to the main queue (the
 * emulator's first race frame shows exactly that: sc+0x78 empty, the same
 * task's done message 0x80156CBC queued in 0x8002ECF8). gcb_step plays the RCP
 * synchronously (complete_gfx_task after each host frame), so the session
 * starts by finishing that task the same way. */
static void sa_finish_inflight(void)
{
    const u32 tq = 0x8002E8E8u + 0x78u;
    s32 n = (s32)gc_r32(tq + 8), first = (s32)gc_r32(tq + 0xC), cnt = (s32)gc_r32(tq + 0x10);
    u32 msg = gc_r32(tq + 0x14), done[8]; int nd = 0;
    for (s32 i = 0; i < n && cnt > 0 && nd < 8; i++) {
        u32 sct = gc_r32(msg + 4u * (u32)((first + i) % cnt));
        if (sct >= 0x80000000u && sct < 0x80800000u && gc_r32(sct + 0x10u) == 1u) done[nd++] = sct;
    }
    for (int i = 0; i < nd; i++) complete_gfx_task(done[i] + 0x10u);
}
int gcb_standalone_start(const char *resources, const GcbStandaloneReq *rq, GcbStandaloneInfo *info)
{
    const SaSpans *sp = NULL;
    const u8 *img = sa_image(resources, rq, info, &sp);
    if (!img) return -1;
    guard_lift_all();   /* the previous session's code pages */
    memcpy(gc_rdram, img, GC_RDRAM_SIZE);
    /* the code pages the child's boot loaded and guarded, guarded again here */
    if (sp && sp->n && gc_guard_enabled()) {
        for (u32 i = 0; i < sp->n; i++) gc_guard_add(0x80000000u | sp->s[i].lo, sp->s[i].hi - sp->s[i].lo);
        static int said;
        if (!said++) fprintf(stderr, "[gcb] code guard: %u span(s), %ld bytes of code pages guarded in the session (from the start child)\n",
                             sp->n, gc_guard_protected_bytes());
    }
    if (rq->stop == GCB_SA_GRID) sa_finish_inflight();
    capture_keep();   /* a new session, as a load */
    return 0;
}
long gcb_standalone_read(const char *resources, const GcbStandaloneReq *rq, uint32_t addr, void *out, long len)
{
    GcbStandaloneInfo info;
    u32 off = addr - 0x80000000u;
    if (len <= 0 || off >= GC_RDRAM_SIZE || off + (u32)len > GC_RDRAM_SIZE) return -1;
    const u8 *img = sa_image(resources, rq, &info, NULL);
    if (!img) return -1;
    memcpy(out, img + off, (size_t)len);
    return len;
}

/* initial RDRAM bytes from the resources folder: the code-image data sections
 * (manifest kinds data / ipl3) at their vram */
long gcb_resource_ram_read(const char *resources, uint32_t addr, void *out, long len)
{
    if (gc_res_open(resources) != 0 || len <= 0) return -1;
    int n = 0; const GcResEntry *e = gc_res_entries(&n);
    memset(out, 0, (size_t)len);
    long got = 0;
    for (int i = 0; i < n; i++) {
        if (strcmp(e[i].kind, "data") && strcmp(e[i].kind, "ipl3")) continue;
        if (!e[i].vram || !strcmp(e[i].file, "-")) continue;
        u32 lo = e[i].vram, hi = e[i].vram + e[i].size;
        u32 a = addr > lo ? addr : lo, b = addr + (u32)len < hi ? addr + (u32)len : hi;
        if (a >= b) continue;
        if (gc_res_read(&e[i], a - lo, (u8 *)out + (a - addr), b - a) != (long)(b - a)) return -1;
        got += b - a;
    }
    return got == len ? len : -1;
}

/* ---- HLE renderer feed (references/display-lists-and-textures.md phase 2) -------------------------
 * Source of the frame DL:
 *  1. a gfx task that ported code handed to the RSP hook above (live mirror,
 *     source 1): the real path; no ported function reaches it yet;
 *  2. otherwise the CAPTURED frame (source 2): the RDRAM image as loaded
 *     (gcb_load_snapshot keeps a copy), task = the one the VI is showing: of
 *     the game's gfx OSTasks (rdl_find_gfx_tasks), the one whose last colour
 *     image equals the VI framebuffer word 0x80030A44 (references/display-lists-and-textures.md
 *     in every capture pair).
 * Why not the live mirror for 2: the game's DL builders are not ported, so the
 * command stream in RDRAM stays the captured one while ported per-frame code
 * (race_frame_update and its callees) rewrites some of the buffers it points
 * at; after a few ticks that mix is no frame the ROM ever built (on T2 the
 * interpreter then runs into 2,000,000-command LOADBLOCK loops, ~100 s per
 * probe). The captured image is a frame the ROM did build. Labelled on screen.
 * The frame goes to Swift as one "RDLF" blob (rdl_pack_frame). */
#include "render/rdl.h"
static void capture_keep(void)
{
    g_cap_task = 0; g_last_gfx_task = 0;   /* new session: VI task found again */
    g_ticks_since_load = 0;
    g_live_task = 0; g_live_emit_a = g_live_emit_b = 0; g_live_frames = g_live_faults = 0;   /* per session */
    g_frame_drawn = 0; g_end_applied = 0; g_live_tick = 0; g_frame_phase = -1;
    g_session++;
    if (!g_capture) g_capture = (u8 *)malloc(GC_RDRAM_SIZE);
    if (g_capture) mirror_copy(g_capture);
    audio_resume();
}
/* The frame the renderer reads is a store of pages (game/render/rdl_mem.c), not a copy of the mirror: the pass that records a frame runs on the
 * game thread and takes the pages the frame reads (the display lists, matrices, vertices, texel sources, the object records) from the source;
 * the frozen store is what the build on the worker thread reads. Sources: 1 the live state (nat_mem_read: every member and object of the
 * native state, the residue under them), 2 the start image as loaded (g_capture), 3 the frame the boot thread's scheduler started
 * (recorded by the boot thread at the RSP hook). */
typedef struct HleSnap {
    RdlMemory *mem;                 /* frozen */
    uint32_t task;
    uint32_t tr[8];                 /* the live task, the per-view emission range, magic, the 2D / HUD list range (snapshot files) */
    RdlObjMapEntry *om; uint32_t nom;   /* object identity at emission time (rdl_emit_objmap), nom 0: the track tables */
    float clip_x;                   /* the x clip scale the frame was recorded and is built with */
    int refs;
} HleSnap;
#define HLE_TRAILER_MAGIC 0x4C495645u
static GuardSpan g_fill_span[GCB_GUARD_SPANS];
static int g_fill_nspan;
static void guard_spans_for_fill(void)
{
    g_fill_nspan = guard_spans(g_fill_span, GCB_GUARD_SPANS);
    if (g_fill_nspan < 0) { fprintf(stderr, "gcb: code guard: cannot query the mirror's page protection\n"); abort(); }
}
static void fill_live(void *user, uint32_t phys, uint8_t *dst)
{
    (void)user;
    for (int i = 0; i < g_fill_nspan; i++)
        if (phys >= g_fill_span[i].lo && phys + RDL_MEM_PAGE <= g_fill_span[i].hi) { memset(dst, 0, RDL_MEM_PAGE); return; }   /* guarded pages hold 0 (see guard_spans) */
    if (gc_mem_ops) nat_mem_read(0x80000000u | phys, dst, RDL_MEM_PAGE);   /* the native state is the game's memory */
    else memcpy(dst, gc_rdram + phys, RDL_MEM_PAGE);
}
static RdlMemory *hle_memory(int src)
{
    if (src == 1) { guard_spans_for_fill(); return rdl_mem_new(fill_live, NULL); }
    return rdl_mem_from_image(g_capture ? g_capture : gc_rdram, GC_RDRAM_SIZE);
}
static uint32_t task_cimg(RdlMemory *mem, uint32_t task)
{
    uint32_t dp, ds;
    rdl_task_dl(mem, task, &dp, &ds, NULL, NULL);
    RdlParams p; memset(&p, 0, sizeof p);
    p.mem = mem; p.dl_start = dp;
    RdlFrame fr;
    memset(&fr, 0, sizeof fr);
    rdl_run_frame(&p, &fr);
    uint32_t c = fr.ndraws ? fr.draws[fr.ndraws - 1].cimg : 0;
    rdl_frame_free(&fr);
    return c;
}

static uint32_t pick_task(int *src)
{
    if (g_boot) { *src = g_boot_task ? 3 : 0; return g_boot_task; }   /* boot path: the frame the scheduler started */
    if (g_last_gfx_task) { *src = 1; return g_last_gfx_task; }
    *src = 2;
    if (g_cap_task) return g_cap_task;
    const u8 *rd = g_capture ? g_capture : gc_rdram;
    RdlMemory *mem = rdl_mem_from_image(rd, GC_RDRAM_SIZE);
    uint32_t tasks[4] = { 0 };
    int nt = rdl_find_gfx_tasks(mem, tasks);
    if (nt <= 0) { rdl_mem_free(mem); *src = 0; return 0; }
    uint32_t vi = (((uint32_t)rd[0x30A44] << 24 | (uint32_t)rd[0x30A45] << 16 | (uint32_t)rd[0x30A46] << 8 | rd[0x30A47])) | 0x80000000u;
    g_cap_task = tasks[0];
    for (int i = 0; i < nt; i++) if (task_cimg(mem, tasks[i]) == vi) { g_cap_task = tasks[i]; break; }
    rdl_mem_free(mem);
    return g_cap_task;
}

/* Record one frame into `mem` (the pass of gcb_hle_build_ex on a store that takes the pages it reads), freeze the store and keep what the build
 * needs besides the pages. `live`: the task came from the live build (trailer with the emission and HUD ranges). `all`: read every object
 * (no G_CULLDL), for a store that other passes with other clip scales read later (the boot frame). */
static HleSnap *hle_record(RdlMemory *mem, uint32_t task, int live, int all)
{
    HleSnap *s = (HleSnap *)calloc(1, sizeof *s);
    if (!s) { rdl_mem_free(mem); return NULL; }
    s->mem = mem; s->task = task; s->refs = 1;
    s->clip_x = rdl_host_clip_x_scale();
    uint32_t tr[8] = { live ? g_live_task : 0, live ? g_live_emit_a : 0, live ? g_live_emit_b : 0, live ? HLE_TRAILER_MAGIC : 0,
                       live ? g_live.dl2 : 0, live ? g_live.dl2_buf_end : 0, 0, 0 };
    memcpy(s->tr, tr, sizeof tr);
    uint32_t dl, ds;
    rdl_task_dl(mem, task, &dl, &ds, NULL, NULL);
    RdlParams p; memset(&p, 0, sizeof p);
    p.mem = mem; p.dl_start = dl; p.build_objects = 1; p.touch_sources = 1; p.no_culldl = all;
    p.clip_x_scale = s->clip_x;   /* widescreen: wider G_CULLDL / clip */
    /* live frame: object identity at emission time (rdl_emit_objmap over the per-view emission range the build just wrote) */
    if (tr[3] == HLE_TRAILER_MAGIC && tr[0] == task && tr[5] > tr[4] && tr[4] >= 0x80000000u) { p.hud_lo = tr[4]; p.hud_hi = tr[5]; }
    if (tr[3] == HLE_TRAILER_MAGIC && tr[0] == task && tr[2] > tr[1] && tr[1] >= 0x80000000u && (tr[2] & 0x7FFFFFu) <= GC_RDRAM_SIZE) {
        uint32_t nbytes = tr[2] - tr[1];
        uint8_t *emitted = (uint8_t *)malloc(nbytes);
        s->om = (RdlObjMapEntry *)malloc(2048 * sizeof *s->om);
        if (emitted && s->om) {
            uint32_t amb = 0;
            rdl_mem_read(mem, tr[1], emitted, nbytes);
            s->nom = rdl_emit_objmap(mem, emitted, nbytes, s->om, 2048, &amb);
        }
        free(emitted);
        if (s->nom) { p.objmap = s->om; p.nobjmap = s->nom; }
    }
    RdlFrame fr;
    memset(&fr, 0, sizeof fr);
    rdl_run_frame(&p, &fr);
    rdl_frame_free(&fr);
    rdl_mem_freeze(mem);
    return s;
}
static void hle_snap_release(HleSnap *s)
{
    if (!s) return;
    if (__atomic_sub_fetch(&s->refs, 1, __ATOMIC_ACQ_REL) > 0) return;
    rdl_mem_free(s->mem);
    free(s->om);
    free(s);
}

static void hle_boot_record(uint32_t task)
{
    HleSnap *s = hle_record(hle_memory(1), task, 0, 1);
    HleSnap *old = g_boot_snap;
    g_boot_snap = s;
    hle_snap_release(old);
}

/* Fast probe (no texture decode): which task, how many draws, and a content
 * hash of geometry + draw state (FNV-1a). */
static int hle_probe(uint64_t *hash, uint32_t *task_out, int *source);
int gcb_hle_probe(uint64_t *hash, uint32_t *task_out, int *source)
{
    if (!g_boot) return hle_probe(hash, task_out, source);
    pthread_mutex_lock(&g_bm);   /* the boot thread records new frames into g_boot_snap */
    int n = hle_probe(hash, task_out, source);
    pthread_mutex_unlock(&g_bm);
    return n;
}
static int hle_probe(uint64_t *hash, uint32_t *task_out, int *source)
{
    int src = 0;
    uint32_t task = pick_task(&src);
    if (!task) return 0;
    RdlMemory *own = src == 3 ? NULL : hle_memory(src);   /* the probe's pages are dropped with it: the state moves on */
    RdlMemory *mem = src == 3 ? (g_boot_snap ? g_boot_snap->mem : NULL) : own;
    if (!mem) return 0;
    uint32_t dl, ds;
    rdl_task_dl(mem, task, &dl, &ds, NULL, NULL);
    RdlParams p; memset(&p, 0, sizeof p);
    p.mem = mem; p.dl_start = dl;
    RdlFrame fr;
    memset(&fr, 0, sizeof fr);
    if (rdl_run_frame(&p, &fr) < 0) { rdl_frame_free(&fr); rdl_mem_free(own); return 0; }
    uint64_t h = 1469598103934665603ull;
#define FNV(ptr, n) do { const uint8_t *q_ = (const uint8_t *)(ptr); for (size_t k_ = 0; k_ < (size_t)(n); k_++) { h ^= q_[k_]; h *= 1099511628211ull; } } while (0)
    FNV(fr.verts, (size_t)fr.nverts * sizeof *fr.verts);
    for (uint32_t i = 0; i < fr.ndraws; i++) FNV(&fr.draws[i], offsetof(RdlDraw, tex));
#undef FNV
    int n = (int)fr.ndraws;
    rdl_frame_free(&fr);
    rdl_mem_free(own);
    *hash = h;
    if (task_out) *task_out = task;
    if (source) *source = src;
    return n;
}

/* The frame for an off-thread build (free with gcb_hle_build or gcb_hle_snapshot_free): the pages the frame reads, recorded now. NULL: no frame. */
void *gcb_hle_snapshot(void)
{
    if (g_boot) {
        pthread_mutex_lock(&g_bm);
        HleSnap *s = g_boot_snap;
        if (s) __atomic_add_fetch(&s->refs, 1, __ATOMIC_ACQ_REL);
        pthread_mutex_unlock(&g_bm);
        return s;
    }
    int src = 0;
    uint32_t task = pick_task(&src);
    if (!task) return NULL;
    return hle_record(hle_memory(src), task, src == 1, 0);
}
void gcb_hle_snapshot_free(void *snap) { hle_snap_release((HleSnap *)snap); }

/* Full interpretation with texture decode + references/display-lists-and-textures.md keys on the frame's pages,
 * serialised with rdl_pack_frame ("RDLF" v1, game/render/rdl_pack.c) —
 * the blob RenderHLE's RHLEFrame(packed:) reads. Slow (texture decode): call
 * off the main thread. Releases the snapshot; *out is malloc'd (free with
 * gcb_hle_free). Returns draws, or 0 on failure. */
int gcb_hle_build(void *snap, uint32_t task, uint8_t **out, size_t *len)
{
    return gcb_hle_build_ex(snap, task, out, len, NULL);
}
/* Same, and (blend != NULL) the frame's interpolation copy (rdl_blend_keep:
 * vertices + transform provenance; references/display-lists-and-textures.md) for gcb_hle_blend_*. */
int gcb_hle_build_ex(void *snap, uint32_t task, uint8_t **out, size_t *len, void **blend)
{
    HleSnap *s = (HleSnap *)snap;
    if (blend) *blend = NULL;
    *out = NULL; *len = 0;
    if (!s) return 0;
    uint32_t dl, ds;
    rdl_task_dl(s->mem, task, &dl, &ds, NULL, NULL);
    RdlParams p; memset(&p, 0, sizeof p);
    p.mem = s->mem; p.dl_start = dl; p.build_objects = 1; p.decode_textures = 1;
    p.clip_x_scale = s->clip_x;
    if (s->tr[3] == HLE_TRAILER_MAGIC && s->tr[0] == task && s->tr[5] > s->tr[4] && s->tr[4] >= 0x80000000u) { p.hud_lo = s->tr[4]; p.hud_hi = s->tr[5]; }
    if (s->nom) { p.objmap = s->om; p.nobjmap = s->nom; }
    RdlFrame fr;
    memset(&fr, 0, sizeof fr);
    int n = 0;
    if (rdl_run_frame(&p, &fr) >= 0 && rdl_pack_frame(&fr, out, len) == 0) {
        n = (int)fr.ndraws;
        if (blend) *blend = rdl_blend_keep(&fr);
    }
    rdl_frame_free(&fr);
    hle_snap_release(s);
    return n;
}
void gcb_hle_free(void *p) { free(p); }

/* ---- draw-time HLE interpolation (references/display-lists-and-textures.md/061 P6) -----------
 * The app keeps the last two built frames' blend copies; these only read
 * them (presentation: the mirror is never touched). */
static void blend_stats_out(const RdlBlendStats *s, GcbBlendStats *o)
{
    if (!o) return;
    o->xforms = s->xforms; o->by_identity = s->by_identity; o->by_slot = s->by_slot; o->unmatched = s->unmatched;
    o->snapped = s->snapped; o->screen2d = s->screen2d; o->forced = s->forced; o->verts = s->verts; o->verts_blended = s->verts_blended;
    o->by_nearest = s->by_nearest; o->verts_rect = s->verts_rect; o->verts_unmatched = s->verts_unmatched; o->verts_snapped = s->verts_snapped;
}
void gcb_hle_blend_free(void *b) { rdl_blend_free((RdlBlendFrame *)b); }
uint32_t gcb_hle_blend_nverts(void *b) { return rdl_blend_nverts((const RdlBlendFrame *)b); }
void gcb_hle_blend_match(void *prev, void *cur, GcbBlendStats *st)
{
    RdlBlendStats s;
    rdl_blend_match((const RdlBlendFrame *)prev, (RdlBlendFrame *)cur, NULL, &s);
    blend_stats_out(&s, st);
}
void gcb_hle_blend_check(void *prev, void *cur, const uint8_t *packed_cur_verts, GcbBlendCheck *o)
{
    RdlBlendCheck c;
    rdl_blend_selfcheck((const RdlBlendFrame *)prev, (const RdlBlendFrame *)cur, packed_cur_verts, &c);
    o->t1_bytes = c.t1_bytes; o->t1_diff = c.t1_diff; o->t0_pairs = c.t0_pairs; o->t0_verts = c.t0_verts;
    o->t0_diff = c.t0_diff; o->mid_verts = c.mid_verts; o->mid_nonfinite = c.mid_nonfinite;
}
/* the frame's pages as an 8 MB image (untaken pages 0) + trailer, gzip'd (the tests archive live pairs; tools/render reads them as an image) */
int gcb_hle_save_snapshot(void *snap, const char *path)
{
    const HleSnap *s = (const HleSnap *)snap;
    if (!s) return -1;
    u8 *img = (u8 *)malloc(GC_RDRAM_SIZE + 32);
    if (!img) return -1;
    rdl_mem_to_image(s->mem, img);
    memcpy(img + GC_RDRAM_SIZE, s->tr, 32);
    gzFile g = gzopen(path, "wb6");
    if (!g) { free(img); return -1; }
    int ok = gzwrite(g, img, GC_RDRAM_SIZE + 32) == GC_RDRAM_SIZE + 32;
    gzclose(g);
    free(img);
    return ok ? 0 : -1;
}
int gcb_hle_blend_verts(void *prev, void *cur, float t, uint8_t *out, size_t cap, GcbBlendStats *st)
{
    const RdlBlendFrame *b = (const RdlBlendFrame *)cur;
    if (!b || cap < (size_t)rdl_blend_nverts(b) * 40u) return -1;
    RdlBlendStats s; memset(&s, 0, sizeof s);
    rdl_blend_verts((const RdlBlendFrame *)prev, b, t, out, &s);
    blend_stats_out(&s, st);
    return (int)rdl_blend_nverts(b);
}

/* Host view: output aspect of the MTKView drawable. 4/3
 * reproduces the ROM; wider widens the RSP x clip for the next build. */
void gcb_hle_set_aspect(float aspect)
{
    RdlHostView v = *rdl_host_view();
    if (v.aspect == aspect) return;
    v.aspect = aspect < 4.0f / 3.0f ? 4.0f / 3.0f : aspect;
    /* the scenery-mask call site 0x8009EBC0 runs in the live build (hand port,
     * render_adapters.c -> rdl_scenery_cull_hook). Forcing scenery on writes
     * node flags in the mirror, so it stays opt-in: RUSH_WIDE_SCENERY=1. */
    const char *ws = getenv("RUSH_WIDE_SCENERY");
    v.scenery_force_all = ws && ws[0] == '1';
    rdl_set_host_view(&v);
}

/* Synchronous convenience (tests): probe, then build when the hash changed. */
int gcb_hle_frame(uint64_t *hash, uint32_t *task_out, int *source, size_t *packed_len)
{
    uint64_t h = 0; uint32_t task = 0; int src = 0;
    int n = gcb_hle_probe(&h, &task, &src);
    if (n <= 0) return 0;
    if (packed_len) *packed_len = 0;
    if (h != *hash) {
        uint8_t *blob; size_t len;
        if (gcb_hle_build(gcb_hle_snapshot(), task, &blob, &len) > 0 && packed_len) *packed_len = len;
        free(blob);
        *hash = h;
    }
    if (task_out) *task_out = task;
    if (source) *source = src;
    return n;
}

/* ---- state ------------------------------------------------------------------ */
static u32 car_addr(int i) { return RACE_CAR_BASE + (u32)i * RACE_CAR_STRIDE; }
static u32 rec_addr(int slot) { return RACE_REC_BASE + (u32)slot * RACE_REC_STRIDE; }

void gcb_car(int i, GcbCar *o)
{
    NatBridgeCar c;
    nat_bridge_car(i, &c);
    memset(o, 0, sizeof *o);
    memcpy(o->pos, c.pos, sizeof o->pos);
    memcpy(o->vel, c.vel, sizeof o->vel);
    memcpy(o->M, c.M, sizeof o->M);
    o->speed = c.speed;
    o->rpm = c.rpm;
    o->gear = c.gear;
    o->steer = c.steer; o->gas = c.gas; o->brake = c.brake;
    o->lap = c.lap;
    o->nextCp = c.next_cp;
    o->kind = c.kind;
    o->place = c.place;
    o->finished = c.finished;
    o->finishTime = c.finish_time;
    o->raceDist = c.race_dist;
}

void gcb_place_car(int i, const float pos[3], const float M[9]) { nat_bridge_place_car(i, pos, M); }

float gcb_race_time(void) { return nat_bridge_race_time(); }
int   gcb_laps_to_win(void) { return nat_bridge_laps_to_win(); }
void  gcb_set_laps_to_win(int n) { nat_bridge_set_laps_to_win(n); }
int   gcb_num_checkpoints(void) { return nat_bridge_num_checkpoints(); }
void  gcb_checkpoint(int i, float p[3]) { nat_bridge_checkpoint(i, p); }


/* FNV-1a 64 over the whole 8 MB mirror (tests: "nothing written back") */
uint64_t gcb_mirror_hash(void)
{
    uint64_t h = 1469598103934665603ull;
    GuardSpan sp[GCB_GUARD_SPANS];
    int n = guard_spans(sp, GCB_GUARD_SPANS), k = 0;
    if (n < 0) { fprintf(stderr, "gcb: code guard: cannot query the mirror's page protection\n"); abort(); }
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++) {
        while (k < n && i >= sp[k].hi) k++;
        u8 b = (k < n && i >= sp[k].lo) ? 0 : gc_rdram[i];   /* guarded pages hold 0 (see guard_spans) */
        h ^= b; h *= 1099511628211ull;
    }
    return h;
}
float    gcb_rf32(uint32_t a) { return gc_rf32(a); }
uint32_t gcb_ru32(uint32_t a) { return gc_r32(a); }
void     gcb_wf32(uint32_t a, float v) { gc_wf32(a, v); }
void     gcb_wu8(uint32_t a, uint8_t v) { gc_w8(a, v); }
uint8_t  gcb_ru8(uint32_t a) { return gc_r8(a); }
int16_t  gcb_rs16(uint32_t a) { return (int16_t)gc_r16(a); }
void     gcb_ws16(uint32_t a, int16_t v) { gc_w16(a, (u16)v); }

int gcb_car_body(int slot) { return nat_bridge_car_body(slot); }
int gcb_track_id(void) { return nat_bridge_track_id(); }
uint32_t gcb_game_state(void) { return nat_bridge_game_state(); }
uint32_t gcb_race_panel(void) { return nat_bridge_race_panel(); }

/* the x / z of road point i (ft) as the autopilot reads them */
static int road_xz(int i, float *x, float *z)
{
    int px, pz;
    if (!nat_bridge_road_point(i, &px, &pz)) return 0;
    *x = (float)px; *z = (float)pz;
    return 1;
}
int8_t gcb_autopilot_stick(int ahead)
{
    int n = nat_bridge_road_points();
    if (n < 2) return 0;
    GcbCar c; gcb_car(gcb_player_car(), &c);
    int best = 0; float bd = 1e30f;
    for (int i = 0; i < n; i++) {
        float x, z;
        if (!road_xz(i, &x, &z)) return 0;
        float dx = x - c.pos[0], dz = z - c.pos[2];
        float d = dx * dx + dz * dz; if (d < bd) { bd = d; best = i; }
    }
    /* lap direction: pick the neighbour that points along the car's nose */
    float fx = c.M[6], fz = c.M[8];
    int nx = (best + 1) % n, pv = (best + n - 1) % n;
    float nxx, nxz, pvx, pvz;
    if (!road_xz(nx, &nxx, &nxz) || !road_xz(pv, &pvx, &pvz)) return 0;
    float ax = nxx - pvx, az = nxz - pvz;
    int dir = (ax * fx + az * fz) >= 0 ? 1 : -1;
    int t = (((best + dir * ahead) % n) + n) % n;
    float tpx, tpz;
    if (!road_xz(t, &tpx, &tpz)) return 0;
    float tx = tpx - c.pos[0], tz = tpz - c.pos[2];
    /* signed angle from nose to target in the x/z plane; body x (row0) sign
     * decides which stick direction turns toward it */
    float cross = fx * tz - fz * tx, dot = fx * tx + fz * tz;
    float ang = atan2f(cross, dot);
    float lx = c.M[0], lz = c.M[2];
    float side = lx * tx + lz * tz;        /* >0: target on the body-x side */
    (void)ang;
    float a = fabsf(atan2f(fabsf(cross), dot));
    float k = a * 2.5f; if (k > 1) k = 1;
    float s = (side > 0 ? 1.0f : -1.0f) * k * 80.0f;   /* sign checked on a full Track 1 lap */
    return (int8_t)s;
}

/* ======================================================================
 * DEV-ONLY PROTOTYPE, NOT ORIGINAL GAME BEHAVIOUR ("xtrack", references/arcade-and-dreamcast-editions.md).
 * Env RUSH_XTRACK=sf (app side, Game.swift / GameCore.swift): after the game's
 * own TRACK 1 race load, the road (collision) resource is swapped for the
 * converted arcade TRACK8 road (tools/xtrack/road_convert.py output), exactly
 * as tools/xtrack/drive_cmp.c does (= the loader 0x800AB638 re-pointing the
 * road globals), every car's ground caches are cleared and the player is put
 * at converted segment 0 (= arcade PATH loop node 14) heading along the loop.
 * Laps / checkpoints / AI route are track1's and do not fit (accepted).
 * Nothing here runs unless gcb_xtrack_apply is called.
 * ====================================================================== */
static u32 xt_find_free(u32 need, u32 lo, u32 hi)
{
    u32 run = 0, start = 0;
    for (u32 a = lo; a < hi; a += 16) {
        int z = 1;
        for (int k = 0; k < 16; k++) if (gc_rdram[(a & 0x7FFFFF) + k]) { z = 0; break; }
        if (z) { if (!run) start = a; run += 16; if (run >= need) return start; }
        else run = 0;
    }
    return 0;
}

static float xt_eye[3]; static int xt_eye_ok;
static u32 xt_base;   /* road header written by the last gcb_xtrack_apply */
/* 1 while the live road header is still the swapped one (a new race load re-points it) */
int gcb_xtrack_active(void) { return xt_base && gc_r32(0x801526DC) == xt_base; }
static int xt_cull_hook(int vp, const float eye[3], int rom_force_all)
{
    if (vp == 0) { xt_eye[0] = eye[0]; xt_eye[1] = eye[1]; xt_eye[2] = eye[2]; xt_eye_ok = 1; }
    return rdl_host_scenery_cull_rom(vp, eye, rom_force_all);
}
/* camera eye (world) of the last view-0 scene build; 0 = none yet (dev-only) */
int gcb_xtrack_eye(float out[3]) { out[0] = xt_eye[0]; out[1] = xt_eye[1]; out[2] = xt_eye[2]; return xt_eye_ok; }

static u32 xt_segs; static int xt_nseg, xt_col = 2; static float xt_M0[9];
/* put car i at converted segment s (origin = road centre, +4 ft), heading along the segment
 * (frame row 2), velocity 0: the player's start matrix M0 rotated about world y.
 * Forward = -(M column xt_col), measured headless (tools/xtrack/proto_drive.c). */
static void xt_place(int i, int s, float p[3])
{
    u32 sg = xt_segs + (u32)s * 132u;
    float o[3], fw[3];
    for (int k = 0; k < 3; k++) { o[k] = gc_rf32(sg + 4 * k); fw[k] = gc_rf32(sg + 12 + 24 + 4 * k); }
    float yaw_t = atan2f(fw[0], fw[2]);
    float yaw_c = atan2f(-xt_M0[xt_col], -xt_M0[6 + xt_col]);
    float d = yaw_t - yaw_c, cs = cosf(d), sn = sinf(d), M[9];
    for (int j = 0; j < 3; j++) {
        float x = xt_M0[j], y = xt_M0[3 + j], z = xt_M0[6 + j];
        M[j] = cs * x + sn * z; M[3 + j] = y; M[6 + j] = -sn * x + cs * z;
    }
    p[0] = o[0]; p[1] = o[1] + 4.0f; p[2] = o[2];
    gcb_place_car(i, p, M);
}

/* DEV-ONLY prototype guard, once per tick while the swap is active: the game's own reset /
 * respawn still uses TRACK 1's route (phase 2 of references/arcade-and-dreamcast-editions.md is open), which throws the car to
 * track1 coordinates (air / void in the SF course). When the player is > 150 ft (horizontal)
 * from the polyline of converted segment origins, or > 60 ft below it, it is snapped to the
 * nearest segment, heading along the loop. Returns 1 when it snapped. */
int gcb_xtrack_guard(void)
{
    if (!gcb_xtrack_active() || !xt_nseg) return 0;
    int pc = gcb_player_car(); GcbCar c; gcb_car(pc, &c);
    int best = 0; float bd = 1e30f;
    float by = 0;
    for (int s = 0; s < xt_nseg; s++) {   /* horizontal distance to the polyline origin(s) -> origin(s+1) */
        u32 a = xt_segs + (u32)s * 132u, b = xt_segs + (u32)((s + 1) % xt_nseg) * 132u;
        float ax = gc_rf32(a), az = gc_rf32(a + 8), bx = gc_rf32(b), bz = gc_rf32(b + 8);
        float ux = bx - ax, uz = bz - az, L = ux * ux + uz * uz, t = 0;
        if (L > 1e-3f) { t = ((c.pos[0] - ax) * ux + (c.pos[2] - az) * uz) / L; t = t < 0 ? 0 : t > 1 ? 1 : t; }
        float dx = ax + t * ux - c.pos[0], dz = az + t * uz - c.pos[2], d = dx * dx + dz * dz;
        if (d == d && d < bd) { bd = d; best = s; by = gc_rf32(a + 4) + t * (gc_rf32(b + 4) - gc_rf32(a + 4)); }
    }
    if (bd > 150.f * 150.f || c.pos[1] < by - 60.f) {
        float p[3]; xt_place(pc, best, p);
        fprintf(stderr, "[xtrack] guard: player at (%.0f %.0f %.0f) off the course -> segment %d (%.0f %.0f %.0f)\n",
                c.pos[0], c.pos[1], c.pos[2], best, p[0], p[1], p[2]);
        return 1;
    }
    return 0;
}

int gcb_xtrack_apply(const char *road_bin)
{
    FILE *f = fopen(road_bin, "rb");
    if (!f) { fprintf(stderr, "[xtrack] cannot open %s\n", road_bin); return -1; }
    static u8 buf[4u << 20]; long n = (long)fread(buf, 1, sizeof buf, f); fclose(f);
    if (n < 16) return -2;
    u32 flen = (u32)((n + 15) & ~15);
    u32 base = xt_find_free(flen + 0x10000, 0x80200000u, 0x80800000u);
    if (!base) { fprintf(stderr, "[xtrack] no free RDRAM range for %u bytes\n", flen); return -3; }
    base += 0x8000;
    memcpy(gc_rdram + (base & 0x7FFFFF), buf, (size_t)n);
    /* = road_tables_init with D_801526DC = base (tools/xtrack/drive_cmp.c point_road) */
    u8 *h = gc_rdram + (base & 0x7FFFFF);
    u32 c[6]; for (int i = 0; i < 6; i++) c[i] = (u32)h[2 * i] << 8 | h[2 * i + 1];
    u32 segs = base + 16, nodes = segs + c[0] * 132, polys = nodes + c[1] * 20, verts = polys + c[2] * 24;
    u32 movers = verts + c[3] * 8, vidx = movers + c[4] * 32, plist = vidx + c[5];
    gc_w32(0x801526DC, base); gc_w32(0x801526F0, base); gc_w32(0x80152034, segs); gc_w32(0x80124EEC, nodes);
    gc_w32(0x801497F8, polys); gc_w32(0x8015201C, verts); gc_w32(0x801525EC, movers); gc_w16(0x8015267C, (u16)c[4]);
    gc_w32(0x80152568, vidx); gc_w32(0x80152460, plist);
    int ncars = gcb_num_cars(), pc = gcb_player_car();
    for (int i = 0; i < 8; i++) {   /* ground caches (drive_cmp clear_caches) */
        u32 car = car_addr(i);
        for (int w = 0; w < 4; w++) { gc_w32(car + 0x3A0 + 4 * w, 0); gc_w16(car + 0x5A0 + 2 * w, 0); }
        gc_w32(car + 0x648, 0);
    }
    /* start pose: segment 0 origin (road centre), heading along the loop */
    GcbCar pcar; gcb_car(pc, &pcar);
    const char *fa = getenv("RUSH_XTRACK_FWD");   /* dev knob: which M column is "forward" (default 2) */
    xt_col = fa ? atoi(fa) : 2;
    memcpy(xt_M0, pcar.M, sizeof xt_M0);
    xt_segs = segs; xt_nseg = (int)c[0];
    float p[3]; xt_place(pc, 0, p);
    /* the other cars stay out of the way (AI is off in the app's standalone xtrack mode):
     * parked far below the course */
    for (int i = 0; i < ncars && i < 8; i++) if (i != pc) {
        GcbCar oc; gcb_car(i, &oc);
        float q[3] = { p[0] + 20.0f * (float)i, -5000.0f, p[2] };
        gcb_place_car(i, q, oc.M);
    }
    rdl_scenery_cull_hook = xt_cull_hook;
    xt_base = base;
    fprintf(stderr, "[xtrack] DEV PROTOTYPE (not original): road %s (%ld B) at 0x%08X, %u segs %u polys; player car %d at (%.1f %.1f %.1f)\n",
            road_bin, n, base, c[0], c[2], pc, p[0], p[1], p[2]);
    return 0;
}
