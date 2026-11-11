/* GameCoreBridge/gcb.c — host glue between the Swift app and gamecore
 * (docs/061). NOT ROM code: every game rule this file triggers is a gamecore
 * function (hand port, wave-1 port or wave-2 port) running on the RDRAM
 * mirror. What this file decides itself (frame order, which cars to step,
 * snapshot loading) is labelled HOST below. */
#include "gcb.h"
#include "pp_rt.h"
#include "core.h"
#include "input/input.h"
#include "race/race.h"
void race_frame_update(void);   /* gamecore/race/race_frame.c 0x800FA9B4 */
#include "hud/hud.h"
#include "track/track_collision.h"
#include "track/track_mem.h"
#include "physics/car_physics.h"
#include "render/rdl_live.h"
#include "audio/audio_thread.h"   /* gc_sound_cmd_attach (gcb_init), gc_audio_vi_tick */
/* gamecore/ported/hand/render_adapters.c: host decision for the scenery-mask
 * call site 0x8009EBC0 (NULL = the ROM call; set to librender's
 * rdl_host_scenery_cull_rom so a wide view may force scenery on). */
extern int (*rdl_scenery_cull_hook)(int vp, const float eye[3], int rom_force_all);
int rdl_host_scenery_cull_rom(int vp, const float eye[3], int rom_force_all);
/* gamecore/render/rdl_hud.c: hand ports of the two vararg text functions
 * (0x800B4360 sprintf, 0x800BE9E8 text printf; ROM-vs-C validated by
 * tools/render/rdl_frame_oracle). Not in the auto-discovered lane table: the
 * ported gate cannot pass varargs (docs/065 sec. 16.2). Installed here. */
const PPPortInfo *const *rdl_hud_vararg_ports(void);
void car_pre_phase(Car* car);   /* car_prephase.c 0x800E32CC */
void car_integrate(Car* car);   /* car_integrate.c 0x800D0424 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <zlib.h>

/* ---- dispatch table -------------------------------------------------------
 * Since the merge pass (docs/071) libgamecore_ported.a carries the ONE merged
 * registry (wave 1 + wave 2 PASS sets; KFAIL/FAIL/UNTESTED rows left out by
 * tools/port/merge.py) and every hand adapter lane (pp_hand_install). This
 * file only adds its own adapters below on top (hand table, searched first). */

/* libultra __sinf/__cosf: gamecore/physics/helpers.c gc_rom_sinf/gc_rom_cosf,
 * ROM-oracle bit-exact on 75,023 inputs (physics/STATUS.md). */
static PPRet h_sinf(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.f = gc_rom_sinf(a[0].v.f); return r; }
static PPRet h_cosf(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); r.f = gc_rom_cosf(a[0].v.f); return r; }
static const PPPortInfo hi_sinf = { "sinf", 0x80008730u, "f", 'f', 32, h_sinf, 'h' };
static const PPPortInfo hi_cosf = { "cosf", 0x800088F0u, "f", 'f', 32, h_cosf, 'h' };

/* gamecore/physics hand ports (validated: car_pre_phase 2,442 ROM-oracle
 * cases, car_integrate 594) used in place of the wave-1 ports when
 * GCB_STEP_HANDPHYS is set. Marshalling: Car <-> mirror via physics_host.c. */
static int g_handphys;
static u32 g_cur_m;   /* mirror address of the car the hand port is working on */
/* The hand car_pre_phase calls 0x800E2F00 / 0x800E31D4, which gamecore/physics
 * leaves as stubs with a forwarding seam. Forward them to the wave-1 ports
 * (oracle PASS) through the mirror: write the host Car back, run, reload. */
static int seam_rom_callee(u32 addr, Car *car)
{
    physics_car_to_rdram(car, g_cur_m);
    pp_call_v(addr, "i", "physics seam", 1, pp_ai(g_cur_m));
    physics_car_from_rdram(car, g_cur_m);
    return 1;
}
static PPRet h_pre_phase(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 m = a[0].v.i;
    if (!g_handphys) { const PPPortInfo *p = pp_lookup_generated(0x800E32CCu); return p->fn(a); }
    static Car c; g_cur_m = m; gc_physics_rom_callee = seam_rom_callee;
    physics_car_from_rdram(&c, m); car_pre_phase(&c); physics_car_to_rdram(&c, m);
    return r;
}
static PPRet h_integrate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 m = a[0].v.i;
    if (!g_handphys) { const PPPortInfo *p = pp_lookup_generated(0x800D0424u); return p->fn(a); }
    static Car c; g_cur_m = m; gc_physics_rom_callee = seam_rom_callee;
    physics_car_from_rdram(&c, m); car_integrate(&c); physics_car_to_rdram(&c, m);
    return r;
}
static const PPPortInfo hi_pre = { "car_pre_phase(hand)", 0x800E32CCu, "i", 'v', 32, h_pre_phase, 'h' };
static const PPPortInfo hi_int = { "car_integrate(hand)", 0x800D0424u, "i", 'v', 32, h_integrate, 'h' };

/* 0x800AD4C8 edge proximity: gamecore/track trk_edge_near (validated PAIR,
 * track/STATUS.md). Called by the wave-2 point-over-poly port 0x800C3AD0. */
static PPRet h_edge_near(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 e[3], p[3], t[3];
    for (int k = 0; k < 3; k++) { e[k] = pp_ld_f32(a[0].v.i + 4 * k); p[k] = pp_ld_f32(a[1].v.i + 4 * k); t[k] = pp_ld_f32(a[2].v.i + 4 * k); }
    r.i = (u32)trk_edge_near(e, p, t, a[3].v.f);
    for (int k = 0; k < 3; k++) pp_st_f32(a[2].v.i + 4 * k, t[k]);   /* may be shadow stack */
    return r;
}
static const PPPortInfo hi_edge = { "trk_edge_near(hand)", 0x800AD4C8u, "iiif", 'i', 32, h_edge_near, 'h' };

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
 * client_sync, 0x80091F34, 0x80091CA4) are gone (docs/061 P6.4): their
 * "handle 0x2" faults were the sound-command thread func_800992AC never
 * running in this path (the 128-block command pool ran dry, docs/063 sec. 11 /
 * gamecore/audio/audio_thread.c). gcb_init attaches the audio lane's
 * sound-command thread model (gc_sound_cmd_attach) and the audio side runs
 * gc_audio_vi_tick; the production ports run with 0 faults. */

/* 0x800AC9BC quadtree descend: gamecore/track trk_grid_descend (validated
 * PAIR, track/STATUS.md). The wave-1 port of 0x800ACA9C (handbrake_apply.c,
 * port.py 1.4) now pp_calls it and no generated/registered port exists, so
 * without this adapter the loud stub returns 0 = no collision cell and every
 * car falls through the ground (docs/061 sec. 0.6). The quadrant goes back
 * through the N64 pointer (may be the shadow stack). */
static PPRet h_grid_descend(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s16 q = pp_ld_s16(a[3].v.i);
    r.i = trk_grid_descend(a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i, &q);
    if (r.i) pp_st_s16(a[3].v.i, q);
    return r;
}
static const PPPortInfo hi_grid = { "trk_grid_descend(hand)", 0x800AC9BCu, "iiii", 'i', 32, h_grid_descend, 'h' };

static const PPPortInfo hi_car_update, hi_car_controls, hi_sim_step, hi_sp_task;
static const PPPortInfo *g_car_update_port;
static int g_table_n, g_hand_lanes;

int gcb_init(void)
{
    static int done;
    if (done) return 0;
    done = 1;
    pp_rt_init();
    /* 1. gamecore hand ports: ported/hand built-ins (gamecore/race) + every
     *    discovered lane hand/<key>_adapters.c (race, battle, ...), with the
     *    race hooks pointed at pp_call (scripts/build_gamecore.sh links them). */
    pp_hand_install();
    g_hand_lanes = pp_hand_count();
    g_car_update_port = pp_lookup(0x800E56F8u);   /* the port the car-update guard wraps (before mine go in) */
    /* 2. (wave 2 is part of the merged registry, docs/071) */
    /* 3. this file's adapters (gamecore hand ports with marshalling, the HOST
     *    guard/watchdog wrappers); they replace an entry with the same address. */
    static const PPPortInfo *const mine[] = {
        &hi_sinf, &hi_cosf, &hi_pre, &hi_int, &hi_edge, &hi_grid, &hi_route,
        &hi_car_update, &hi_car_controls, 0 };
    pp_hand_add_list(mine);   /* 0x800E6AF8: ported/hand built-in */
    const char *bt = getenv("RUSH_BOOT");
    int boot = bt && bt[0] == '1';
    /* the threaded boot path has real threads and its own RSP endpoints
     * (boot_os.c osSpTaskStartGo -> gcb's sp_task hook): no 0x8000DF80 hook */
    if (!boot) pp_hand_add(&hi_sp_task);
    pp_hand_add_list(rdl_hud_vararg_ports());   /* HUD numbers: "%d" etc. (generated ports drop varargs) */
    /* snapshot path (no threads): the sound-command thread func_800992AC runs
     * right after every send to its queue / lock, as its priority 10 makes the
     * N64 do (gamecore/audio gc_sound_cmd_attach: wraps 0x800075E0 / 0x80007440;
     * last, so it chains to every entry installed above). Not for boot_run. */
    if (!boot) gc_sound_cmd_attach();
    g_table_n = pp_hand_count();
    trk_mem_attach(gc_rdram);   /* gamecore/track reads the same mirror */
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
static long g_audio_tasks, g_gfx_tasks;
static long load_image(const char *path)
{
    gcb_init();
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
    fwrite(gc_rdram, 1, GC_RDRAM_SIZE, f);
    fclose(f);
    return 0;
}

/* ---- input ---------------------------------------------------------------- */
static InContPad g_pads[4];
void gcb_set_pad(int port, uint16_t buttons, int8_t sx, int8_t sy)
{
    if (port < 0 || port > 3) return;
    g_pads[port].button = buttons; g_pads[port].stick_x = sx; g_pads[port].stick_y = sy; g_pads[port].errnum = 0;
}

/* ---- frame ------------------------------------------------------------------ */
int gcb_num_cars(void) { int n = (s8)gc_r8(RACE_G_NUM_CARS); return n < 0 ? 0 : (n > 8 ? 8 : n); }
int gcb_player_car(void) { return gc_r8(IN_A_REC + IN_REC_CAR); }

/* HOST fault guard (dev safety net, not game logic; docs/064 sec. 4: "must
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

/* 0x800E56F8 car update, called by race_sim_step (gamecore/race, V3) with the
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
    u32 c = RACE_CAR_BASE + (u32)i * RACE_CAR_STRIDE, rr = RACE_REC_BASE + (u32)i * RACE_REC_STRIDE;
    if (!g_ai_enabled && (s8)gc_r8(c + CAR_KIND) != 2) { g_ai_skipped++; return r; }
    static u8 save_car[0x808], save_rec[0x3B8];
    memcpy(save_car, gc_ptr(c, 0x808), 0x808);
    memcpy(save_rec, gc_ptr(rr, 0x3B8), 0x3B8);
    u32 sp = pp_sp;
    jmp_buf jb, *prev = pp_fault_jmp;
    if (setjmp(jb)) {
        pp_fault_jmp = prev; pp_sp = sp;
        memcpy(gc_ptr(c, 0x808), save_car, 0x808);
        memcpy(gc_ptr(rr, 0x3B8), save_rec, 0x3B8);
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

/* 0x800E681C car controls: gamecore/input hand port in_car_controls
 * (validated 547/547 frames, docs/023) is primary over the wave-1 port
 * (docs/058 rule: a validated hand port stays primary). */
static PPRet h_car_controls(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); (void)a; in_car_controls(); return r; }
static const PPPortInfo hi_car_controls = { "in_car_controls(hand)", 0x800E681Cu, "", 'v', 32, h_car_controls, 'h' };

/* 0x800E6AF8 the sim step itself (gamecore/race race_sim_step, V3), so a
 * ported caller that pp_calls it reaches the hand port. */
static PPRet h_sim_step(const PPArg *a) { PPRet r; memset(&r, 0, sizeof r); (void)a; race_sim_step(); return r; }
static const PPPortInfo hi_sim_step = { "race_sim_step(hand)", 0x800E6AF8u, "", 'v', 32, h_sim_step, 'h' };

static void guarded_call0(u32 addr, const char *name, void (*native)(void))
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
    if (native) native(); else pp_call_v(addr, "", name, 0);
    pp_fault_jmp = prev;
}

/* ---- live gfx-task build (docs/065 sec. 16, docs/061 P4) -------------------
 * HLE live: once per game frame (every 2nd tick, after race_frame_update) the
 * ROM's own frame build runs on the mirror through the production dispatch:
 * frame begin 0x800EDDC0 (gfx thread), prep 0x800B811C + draw 0x800A04C4(0)
 * (game thread), frame end 0x800EDACC (gfx thread) — gamecore/render
 * rdl_live_build. Oracle: tools/render/rdl_frame_oracle, whole 8 MB identical
 * to the ROM on every race/stunt/battle/pause frame (gamecore/render/test.sh).
 * The OSTask it fills is the HLE source 1 (live). HOST: the call sites (the two
 * ROM threads are not ported): since docs/061 P6 the begin runs where the main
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
/* ---- game frame: the three ROM threads around the frame sync (docs/061 P6, P7) ----
 * Per game frame the ROM runs, across three threads:
 *   game thread  game_loop 0x800FD464 -> frame sync 0x800C9AE0
 *                (game_mode_handler): render flag 0x80035472 = 1, jam message
 *                2750 (0xABE, its own frame) into the main queue 0x8002ECF8,
 *                0x80035471 = 0, drain 0x8002ECC0, BLOCK on 0x8002ECC0 ...
 *   main thread  world_trigger_activate 0x800EE5DC, one message per call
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
 * game frame takes 2 fields (every capture, docs/064 sec. 1), so between two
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
 * sync (every 2nd tick from the image), to reproduce docs/073 sec. 8. */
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
    gc_w8(A_FS_RENDER, 0);
    if (!g_frame_drawn) return;
    g_frame_drawn = 0;
    if (!live_on()) return;
    if (live_step(RDL_LIVE_END, &g_live_e) != 0) return;
    gc_w8(A_FRAMEIDX, (u8)(gc_r8(A_FRAMEIDX) ^ 1u));
    gc_w32(A_RSPQ_DEPTH, gc_r32(A_RSPQ_DEPTH) + 1u);
    if (host) frame_report();
}
/* the retrace branch's condition, ROM 0x800EE668..0x800EE6EC */
static int retrace_branch_taken(void)
{
    u32 cur = gc_r32(gc_r32(A_VI_CURR) + 4u);   /* osViGetCurrentFramebuffer 0x80007790: __osViCurr->framep */
    u32 nxt = gc_r32(gc_r32(A_VI_NEXT) + 4u);   /* osViGetNextFramebuffer 0x800077D0: __osViNext->framep */
    return nxt == cur && (s8)gc_r8(A_FS_PENDING) == 0 && (s8)gc_r8(A_FS_CURRENT) == 0 && (s8)gc_r8(A_FS_RENDER) == 0
        && gc_r32(A_SC_FIELDS) != gc_r32(A_END_FIELD) && gc_r32(A_RSPQ_DEPTH) < 2u;
}
/* message type 1 (retrace), ROM 0x800EE668..0x800EE738 */
static int main_on_retrace(void)
{
    int taken = retrace_branch_taken();
    if (taken) {
        gc_w32(A_RETRACES, 0);
        if (live_on() && live_step(RDL_LIVE_BEGIN, &g_live_b) == 0) g_frame_drawn = 1;
        else memset(&g_live_b, 0, sizeof g_live_b);
        gc_w8(A_FS_CURRENT, 1);
        pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(Q_FSYNC), pp_ai(A_MSG_ABF), pp_ai(1));
    }
    gc_w32(A_RETRACES, gc_r32(A_RETRACES) + 1u);
    return taken;
}
/* world_trigger_activate 0x800EE5DC after its osRecvMesg: one message.
 * host = 0: the ROM statements only (tools/gate/main_thread_oracle.c compares
 * them with the ROM function run in mipsi); host = 1: also the HOST parts (the
 * end owed after the draw already applied; frame report + RCP). */
static int main_thread_msg(u32 m, int host)
{
    s16 type = m >= 0x80000000u ? pp_ld_s16(m) : 0;   /* may point into the shadow stack */
    switch (type) {
    case 2750:
        g_mt_msgs[0]++;
        if (host && g_end_applied) { gc_w8(A_FS_RENDER, 0); g_end_applied = 0; }
        else main_on_frame_done(host);
        break;
    case 2:
        g_mt_msgs[1]++;
        gc_w32(A_DONE_TOGGLE, gc_r32(A_DONE_TOGGLE) ^ 1u);
        gc_w32(A_RSPQ_DEPTH, gc_r32(A_RSPQ_DEPTH) - 1u);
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
    pp_call_v(0x800C9AE0u, "", "game_mode_handler", 0);
    pp_hand_table = saved;
}
static void frame_sync_guarded(void)
{
    const PPPortInfo *const *saved = pp_hand_table;
    guarded_call0(0x800C9AE0u, "frame sync (game_mode_handler)", frame_sync);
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
 * viUpdateTime 0x800013F4 (shim, docs/060) turns the raw counter that the
 * frame end 0x800EDACC left in 0x8002EB98 into the field delta (2) and
 * osScDeltaTime. Without it 0x8002EB98 held the raw counter and the
 * texture-scroll writer 0x800BD104 carried into a display-list opcode byte
 * (docs/073 sec. 8; RUSH_SELFTEST=framesync, docs/061 P6). */
#define GCB_SC_RETRACE_COUNT 0x8002EB64u
static void vi_retrace(void) { gc_w32(GCB_SC_RETRACE_COUNT, gc_r32(GCB_SC_RETRACE_COUNT) + 1u); }

/* ---- audio side per VI frame (docs/063 sec. 7/8) ---------------------------
 * gamecore/audio gc_audio_vi_tick(): the audio thread (scheduler retrace ->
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
    g_handphys = (flags & GCB_STEP_HANDPHYS) != 0;
    g_ai_enabled = (flags & GCB_STEP_AI) != 0;
    vi_retrace();
    audio_vi();   /* the audio thread outranks the game threads: it runs first on a retrace */
    if (flags & GCB_STEP_INPUT) {
        /* osContGetReadData is host I/O; the three ROM routines after it turn
         * the pad bytes into the game's controller state. HOST: they are run
         * here, once per tick, before the sim step (their ROM caller, the
         * controller thread, is not ported). The car-controls stage
         * 0x800E681C is called by the sim step itself. */
        in_pad_read(g_pads, NULL);       /* 0x800E73D8 */
        in_pad_process();                /* 0x800E7134 */
        /* 0x800C997C process_inputs is the frame sync's (0x800C9AE0, once per
         * game frame) in the ROM; per tick only when no game frame runs here */
        if (!(flags & GCB_STEP_RACE)) in_process_inputs();
    }
    /* ROM: the sim thread 0x800E7808 calls 0x800E6AF8 once per 1/60 s tick.
     * race_sim_step (gamecore/race/sim_step.c, V3, docs/064) does the clock,
     * speeds, car controls, local-player timebase/clutch/reset request/car
     * update, the AI round-robin and players_race_update. It gates itself on
     * game state 0x801174B4 & 0x600008 and the run flag 0x801525F0. */
    guarded_call0(0x800E6AF8u, "race_sim_step", race_sim_step);
    g_ticks_run++;
    if (flags & GCB_STEP_RACE) {
        /* ROM per-game-frame race update 0x800FA9B4 race_frame_update
         * (gamecore/race/race_frame.c, oracle VALIDATED 1632/1632, branch
         * outcomes 46/48): 0x800EC0DC -> 0x800E847C + per-player update
         * 0x800EB90C; mode 4/5/6 branches; race_check_checkpoints 0x800F8EC8;
         * re-placed-car handling; 0x800BD2C8, 0x800CF69C, 0x800F0100. It
         * replaces the old bridge call site of 0x800E847C + checkpoints.
         * HOST call site: its ROM caller is the race state handler 0x800FBF88
         * on the game thread (not ported), which runs once per rendered game
         * frame = every 2nd sim tick in every capture (docs/064 sec. 1). */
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
            guarded_call0(0x800FA9B4u, "race_frame_update", race_frame_update);
            /* ROM game_loop 0x800FD464 runs these after the race frame (0x800FD6A4..):
             * object updates; without them explosions never start (docs/078 sec 4).
             * TODO: ROM also runs 0x800FBC30 first and skips both on state-change frames. */
            guarded_call0(0x800F733Cu, "UpdateActiveObjects", NULL);
            guarded_call0(0x800B0868u, "PhysicsObjectList_Update", NULL);
            frame_draw_and_end();   /* prep + draw, then the frame end (HLE live) */
        }
        /* BRIDGE (docs/064 sec. 4 "still a bridge rule"): GO. In the ROM the
         * flip is requested in 0x800FBF88 at 0x800FC230 (0x801174B8 =
         * 0x400000) and applied by the state switch 0x800CA3B4; neither is
         * ported. Applied here when the ROM race clock reaches 0. */
        u32 gs = gc_r32(0x801174B4u);
        if ((gs & 0x200000u) && gc_rf32(HUD_A_RACE_TIME) >= 0.0f)
            gc_w32(0x801174B4u, (gs & ~0x200000u) | 0x400000u);
    }
    return 0;
}

/* ---- audio (docs/063 sec. 5) ---------------------------------------------
 * gamecore/audio: high-level MusyX mixer + SPSC ring. The producer side is
 * gcb_audio_submit_task(), called where the game hands an audio OSTask
 * (type 2) to the RSP — the osSpTaskLoad hook below. The MusyX CPU engine
 * (audio thread 0x8008AA40 -> 0x80013DEC) is NOT running natively yet, so
 * nothing produces audio tasks and the output is silence: music and sfx are
 * only as complete as the MusyX engine port (docs/063 sec. 6). */
#include "audio/audio_out.h"
void gcb_audio_init(double rate, int interp) { gc_audio_init(rate, interp); }
int  gcb_audio_render(float *out, int frames) { return gc_audio_render(out, frames); }
void gcb_audio_set_gain(float g) { gc_audio_set_gain(g); }
int  gcb_audio_buffered(void) { return gc_audio_buffered(); }
unsigned gcb_audio_underruns(void) { return gc_audio_underruns(); }
unsigned gcb_audio_dropped(void) { return gc_audio_dropped(); }
long gcb_audio_tasks(void) { return g_audio_tasks; }
int  gcb_audio_submit_task(uint32_t data_ptr, uint32_t nsfd)
{
    g_audio_tasks++;
    return gc_audio_submit_task(gc_rdram, data_ptr, nsfd);
}
#include "audio/audio_thread.h"
static void count_task(u32 data, u32 nsfd) { (void)data; (void)nsfd; g_audio_tasks++; }
/* gc_audio_vi_tick's sequence with the AI-interrupt carry owned here: the
 * gamecore/audio function keeps its fractional carry in a function-local
 * static that no start-image load can reset, so two runs from the same image
 * in one process posted the AI interrupts on different ticks (found by
 * RUSH_SELFTEST=interp's whole-mirror compare). Same calls, same order
 * (audio_thread.h); the carry restarts at 0 with every start image, as the
 * native proof's process does. Audio lane: a gc_audio_vi_reset() would let gcb
 * call gc_audio_vi_tick again (docs/061 P5). */
static double g_ai_acc;
/* Since docs/061 P6 the audio side is the library's gc_audio_vi_tick (with the
 * sound-command thread func_800992AC: retrace -> per-frame sound update
 * func_80098FB8, queued commands) and gc_audio_vi_reset at every load (the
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
    guarded_call0(0, "audio VI tick (gc_audio_vi_tick)", audio_vi_body);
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
    guarded_call0(0, "audio resume", audio_resume_body);
}
long gcb_audio_vi_ticks(void) { return g_audio_vi_ticks; }
long gcb_audio_faults(void) { return g_audio_faults; }

/* ---- the single resources folder (docs/056 sec. 9, docs/072 sec. 1) --------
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
 * docs/060): instead of loading IMEM/DMEM, an audio task (type 2) goes to the
 * high-level mixer and a gfx task (type 1) is recorded for the HLE renderer.
 * No ported function reaches it today (the scheduler / audio thread / DL
 * builders are not ported), so it is armed but idle; see docs/061 sec. 8. */
static PPRet h_sp_task_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 t = a[0].v.i;
    if (!gc_addr_valid(t, 0x40)) return r;
    u32 type = gc_r32(t + 0x00);
    if (type == 2) gc_audio_sp_task_start(t);   /* RSP stage: SFD blocks -> mixer (gamecore/audio) */
    else if (type == 1) { g_last_gfx_task = t; g_gfx_tasks++; }
    return r;
}
static const PPPortInfo hi_sp_task = { "osSpTaskLoad(hle)", 0x8000DF80u, "i", 'v', 32, h_sp_task_load, 'h' };
long gcb_gfx_tasks(void) { return g_gfx_tasks; }

/* ---- threaded boot path (docs/072, docs/061 P5) ----------------------------
 * RUSH_BOOT=1: instead of a start image + gcb_step, the game boots from its
 * own decompiled spine (gamecore/boot boot_run: IPL3 copy of data/boot.bin,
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
static u8 *g_boot_img;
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
static void bh_sp(void *u, u32 task, u32 type)
{
    (void)u;
    if (type == 2) { gc_audio_task_hook = count_task; gc_audio_sp_task_start(task); g_boot_audio++; return; }
    if (type != 1) return;
    pthread_mutex_lock(&g_bm);
    if (g_boot_img) { memcpy(g_boot_img, gc_rdram, GC_RDRAM_SIZE); g_boot_task = task; g_boot_gfx++; }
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
int gcb_boot_start(const char *resources)
{
    gcb_init();
    if (g_boot) return 0;
    snprintf(g_boot_dir, sizeof g_boot_dir, "%s", resources);
    g_boot_img = (u8 *)calloc(1, GC_RDRAM_SIZE);
    if (!g_boot_img) return -1;
    g_boot = 1; g_boot_alive = 1;
    pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 16u << 20);
    pthread_t t;
    if (pthread_create(&t, &at, boot_thread, NULL) != 0) { g_boot = 0; g_boot_alive = 0; return -1; }
    pthread_detach(t);
    return 0;
}
int gcb_booted(void) { return g_boot; }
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
    o->frames = gc_r32(0x80142AFCu);        /* game_loop passes */
    o->state = gc_r32(0x801174B4u);
    o->gfx_tasks = g_boot_gfx; o->audio_tasks = g_boot_audio;
    u32 a[64]; long n[64]; const char *l[64];
    o->stubs = pp_stub_stats(a, n, l, 64);
    for (int i = 0; i < o->stubs && i < 8; i++) o->stub_addr[i] = a[i];
}

/* ---- standalone start (docs/075, docs/076 sec. 10) ----------------------------
 * No snapshot and no injected menu state: the game's own boot and every menu screen
 * it shows on the way (title, main menu, CHEATS when a choice is locked, players
 * screen, SELECT MODE, SELECT TRACK, car select: C ports, gamecore/boot +
 * gamecore/frontend/fe10_*.c), driven by controller presses only, then the game's own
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
 * HOST parts: the pad (four pads, no Controller Pak, docs/072 sec. 8), the stop point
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
extern void (*race_load_spin_hook)(void);   /* gamecore/race/race_load.c */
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
    u32 r = 0x803B3460u + 0xA4u * (u32)k;
    int n = gc_r8(r);
    for (int i = 0; i < n && i < 20; i++) {
        u16 h = sa_raw(gc_r32(r + 4 + 4 * (u32)i)), p = sa_raw(gc_r32(r + 0x54 + 4 * (u32)i));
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
/* game thread: the development pokes at the first car-select frame (game_mode_handler entry) */
static void sa_reach(const PPPortInfo *p)
{
    if (g_sa_injected || !p || p->addr != 0x800C9AE0u) return;
    if (gc_r32(0x801174B4u) != 0x100u) return;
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
    u32 st = gc_r32(0x801174B4u);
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
    in->frames = gc_r32(0x80142AFCu);
    in->state = gc_r32(0x801174B4u);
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
     * screen, docs/076 sec. 10), stunt arenas through STUNT, battle arenas through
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
static int sa_fork(const char *resources, const GcbStandaloneReq *rq, GcbStandaloneInfo *info, u8 *img)
{
    memset(info, 0, sizeof *info);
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
    if (bad) { if (!info->error[0]) snprintf(info->error, sizeof info->error, "child died (status 0x%lX)", (unsigned long)status); info->ok = 0; return -1; }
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
    FILE *o = fopen(argv[3], "wb");
    if (o) {
        fwrite(&ci, sizeof ci, 1, o);
        if (ci.ok) fwrite(gc_rdram, 1, GC_RDRAM_SIZE, o);
        fclose(o);
    }
    fflush(NULL);
    /* the N64 threads are parked host threads: never unwind (as the forked child's _exit) */
    TerminateProcess(GetCurrentProcess(), ci.ok ? 0 : 1);
    return ci.ok ? 0 : 1;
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
 * boot configuration (tools/gate/standalone_app --fork == without: same bytes). */
static int sa_fork(const char *resources, const GcbStandaloneReq *rq, GcbStandaloneInfo *info, u8 *img)
{
    memset(info, 0, sizeof *info);
    gcb_init();
    int fd[2];
    if (pipe(fd) != 0) { snprintf(info->error, sizeof info->error, "pipe failed"); return -1; }
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) { close(fd[0]); close(fd[1]); snprintf(info->error, sizeof info->error, "fork failed"); return -1; }
    if (pid == 0) {
        close(fd[0]);
        GcbStandaloneInfo ci;
        gcb_standalone_run(resources, rq, &ci);
        write_full(fd[1], &ci, sizeof ci);
        if (ci.ok) write_full(fd[1], gc_rdram, GC_RDRAM_SIZE);
        close(fd[1]);
        _exit(ci.ok ? 0 : 1);   /* the N64 threads are parked host threads: never unwind */
    }
    close(fd[1]);
    int bad = read_full(fd[0], info, sizeof *info);
    if (!bad && info->ok && read_full(fd[0], img, GC_RDRAM_SIZE)) bad = 1;
    close(fd[0]);
    int status = 0; waitpid(pid, &status, 0);
    if (bad) { if (!info->error[0]) snprintf(info->error, sizeof info->error, "child died (status 0x%X)", status); info->ok = 0; return -1; }
    return info->ok ? 0 : -1;
}
#endif /* _WIN32 */
/* HOST: a few start states are kept in memory (the run is deterministic: the
 * same request gives the same bytes), so the self-tests' repeated loads of
 * one venue cost one boot. Requests with development pokes are not cached. */
typedef struct { GcbStandaloneReq key; char res[512]; u8 *img; GcbStandaloneInfo info; unsigned long used; } SaCache;
static SaCache g_sa_cache[6];
static unsigned long g_sa_clock;
static int sa_same(const SaCache *c, const char *res, const GcbStandaloneReq *rq)
{
    const GcbStandaloneReq *k = &c->key;
    return c->img && !strcmp(c->res, res) && k->stop == rq->stop && k->grid_delay == rq->grid_delay && k->max_fields == rq->max_fields
        && k->path == rq->path && k->venue == rq->venue && !memcmp(k->car, rq->car, sizeof k->car);
}
static const u8 *sa_image(const char *res, const GcbStandaloneReq *rq, GcbStandaloneInfo *info)
{
    int cache = rq->npokes == 0 && strlen(res) < sizeof g_sa_cache[0].res;
    if (cache)
        for (int i = 0; i < 6; i++)
            if (sa_same(&g_sa_cache[i], res, rq)) { g_sa_cache[i].used = ++g_sa_clock; *info = g_sa_cache[i].info; return g_sa_cache[i].img; }
    int v = 0;
    for (int i = 1; i < 6; i++) if (g_sa_cache[i].used < g_sa_cache[v].used) v = i;
    SaCache *c = &g_sa_cache[v];
    if (!c->img) c->img = (u8 *)malloc(GC_RDRAM_SIZE);
    if (!c->img) { memset(info, 0, sizeof *info); snprintf(info->error, sizeof info->error, "out of memory"); return NULL; }
    c->used = 0; c->res[0] = 0;
    if (sa_fork(res, rq, info, c->img) != 0) return NULL;
    if (cache) { c->key = *rq; c->key.pokes = NULL; snprintf(c->res, sizeof c->res, "%s", res); c->info = *info; c->used = ++g_sa_clock; }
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
    const u8 *img = sa_image(resources, rq, info);
    if (!img) return -1;
    memcpy(gc_rdram, img, GC_RDRAM_SIZE);
    if (rq->stop == GCB_SA_GRID) sa_finish_inflight();
    capture_keep();   /* a new session, as a load */
    return 0;
}
long gcb_standalone_read(const char *resources, const GcbStandaloneReq *rq, uint32_t addr, void *out, long len)
{
    GcbStandaloneInfo info;
    u32 off = addr - 0x80000000u;
    if (len <= 0 || off >= GC_RDRAM_SIZE || off + (u32)len > GC_RDRAM_SIZE) return -1;
    const u8 *img = sa_image(resources, rq, &info);
    if (!img) return -1;
    memcpy(out, img + off, (size_t)len);
    return len;
}

/* initial RDRAM bytes from the resources folder: the code-image data sections
 * (manifest kinds data / ipl3) at their vram (docs/074) */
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

/* ---- HLE renderer feed (docs/065 sec. 10 phase 2) -------------------------
 * Source of the frame DL:
 *  1. a gfx task that ported code handed to the RSP hook above (live mirror,
 *     source 1): the real path; no ported function reaches it yet;
 *  2. otherwise the CAPTURED frame (source 2): the RDRAM image as loaded
 *     (gcb_load_snapshot keeps a copy), task = the one the VI is showing: of
 *     the game's gfx OSTasks (rdl_find_gfx_tasks), the one whose last colour
 *     image equals the VI framebuffer word 0x80030A44 (docs/065 sec. 4.1, V1
 *     in every capture pair).
 * Why not the live mirror for 2: the game's DL builders are not ported, so the
 * command stream in RDRAM stays the captured one while ported per-frame code
 * (race_frame_update and its callees) rewrites some of the buffers it points
 * at; after a few ticks that mix is no frame the ROM ever built (on T2 the
 * interpreter then runs into 2,000,000-command LOADBLOCK loops, ~100 s per
 * probe). The captured image is a frame the ROM did build. Labelled on screen.
 * The frame goes to Swift as one "RDLF" blob (rdl_pack_frame). */
#include "render/rdl.h"
static u8 *g_capture;   /* RDRAM image as loaded (big-endian) */
static void capture_keep(void)
{
    g_cap_task = 0; g_last_gfx_task = 0;   /* new session: VI task found again */
    g_ticks_since_load = 0;
    g_live_task = 0; g_live_emit_a = g_live_emit_b = 0; g_live_frames = g_live_faults = 0;   /* per session */
    g_frame_drawn = 0; g_end_applied = 0; g_live_tick = 0; g_frame_phase = -1;
    g_session++;
    if (!g_capture) g_capture = (u8 *)malloc(GC_RDRAM_SIZE);
    if (g_capture) memcpy(g_capture, gc_rdram, GC_RDRAM_SIZE);
    audio_resume();
}
static const u8 *hle_src(int src) { if (g_boot) return g_boot_img; return src == 1 || !g_capture ? gc_rdram : g_capture; }

static uint32_t task_cimg(const u8 *rd, uint32_t task)
{
    uint32_t dp, ds;
    rdl_task_dl(rd, task, &dp, &ds, NULL, NULL);
    RdlParams p; memset(&p, 0, sizeof p);
    p.rdram = rd; p.rdram_size = GC_RDRAM_SIZE; p.dl_start = dp;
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
    const u8 *rd = hle_src(2);
    uint32_t tasks[4] = { 0 };
    int nt = rdl_find_gfx_tasks(rd, GC_RDRAM_SIZE, tasks);
    if (nt <= 0) { *src = 0; return 0; }
    uint32_t vi = (((uint32_t)rd[0x30A44] << 24 | (uint32_t)rd[0x30A45] << 16 | (uint32_t)rd[0x30A46] << 8 | rd[0x30A47])) | 0x80000000u;
    g_cap_task = tasks[0];
    for (int i = 0; i < nt; i++) if (task_cimg(rd, tasks[i]) == vi) { g_cap_task = tasks[i]; break; }
    return g_cap_task;
}

/* Fast probe (no texture decode): which task, how many draws, and a content
 * hash of geometry + draw state (FNV-1a). */
static int hle_probe(uint64_t *hash, uint32_t *task_out, int *source);
int gcb_hle_probe(uint64_t *hash, uint32_t *task_out, int *source)
{
    if (!g_boot) return hle_probe(hash, task_out, source);
    pthread_mutex_lock(&g_bm);   /* the boot thread copies new frames into g_boot_img */
    int n = hle_probe(hash, task_out, source);
    pthread_mutex_unlock(&g_bm);
    return n;
}
static int hle_probe(uint64_t *hash, uint32_t *task_out, int *source)
{
    int src = 0;
    uint32_t task = pick_task(&src);
    if (!task) return 0;
    const u8 *rd = hle_src(src);
    uint32_t dl, ds;
    rdl_task_dl(rd, task, &dl, &ds, NULL, NULL);
    RdlParams p; memset(&p, 0, sizeof p);
    p.rdram = rd; p.rdram_size = GC_RDRAM_SIZE; p.dl_start = dl;
    RdlFrame fr;
    memset(&fr, 0, sizeof fr);
    if (rdl_run_frame(&p, &fr) < 0) { rdl_frame_free(&fr); return 0; }
    uint64_t h = 1469598103934665603ull;
#define FNV(ptr, n) do { const uint8_t *q_ = (const uint8_t *)(ptr); for (size_t k_ = 0; k_ < (size_t)(n); k_++) { h ^= q_[k_]; h *= 1099511628211ull; } } while (0)
    FNV(fr.verts, (size_t)fr.nverts * sizeof *fr.verts);
    for (uint32_t i = 0; i < fr.ndraws; i++) FNV(&fr.draws[i], offsetof(RdlDraw, tex));
#undef FNV
    int n = (int)fr.ndraws;
    rdl_frame_free(&fr);
    *hash = h;
    if (task_out) *task_out = task;
    if (source) *source = src;
    return n;
}

/* Copy of the mirror for an off-thread build (free with gcb_hle_build). */
void *gcb_hle_snapshot(void)
{
    u8 *c = (u8 *)malloc(GC_RDRAM_SIZE + 32);
    if (!c) return NULL;
    if (g_boot) {
        pthread_mutex_lock(&g_bm);
        memcpy(c, g_boot_img, GC_RDRAM_SIZE);
        pthread_mutex_unlock(&g_bm);
        memset(c + GC_RDRAM_SIZE, 0, 32);   /* no emission range (identity by scan) */
        return c;
    }
    int live = g_last_gfx_task != 0;
    memcpy(c, hle_src(live ? 1 : 2), GC_RDRAM_SIZE);
    /* trailer: the live build's task + per-view emission range (object identity, docs/065 sec. 15)
     * + its 2D / HUD list range (never blended, docs/065 sec. 17) */
    uint32_t tr[8] = { live ? g_live_task : 0, live ? g_live_emit_a : 0, live ? g_live_emit_b : 0, 0x4C495645u,
                       live ? g_live.dl2 : 0, live ? g_live.dl2_buf_end : 0, 0, 0 };
    memcpy(c + GC_RDRAM_SIZE, tr, sizeof tr);
    return c;
}

/* Full interpretation with texture decode + docs/062 keys on a mirror copy,
 * serialised with rdl_pack_frame ("RDLF" v1, gamecore/render/rdl_pack.c) —
 * the blob RenderHLE's RHLEFrame(packed:) reads. Slow (texture decode): call
 * off the main thread. Frees the copy; *out is malloc'd (free with
 * gcb_hle_free). Returns draws, or 0 on failure. */
int gcb_hle_build(void *rdram_copy, uint32_t task, uint8_t **out, size_t *len)
{
    return gcb_hle_build_ex(rdram_copy, task, out, len, NULL);
}
/* Same, and (blend != NULL) the frame's interpolation copy (rdl_blend_keep:
 * vertices + transform provenance; docs/065 sec. 17) for gcb_hle_blend_*. */
int gcb_hle_build_ex(void *rdram_copy, uint32_t task, uint8_t **out, size_t *len, void **blend)
{
    if (blend) *blend = NULL;
    const uint8_t *r = (const uint8_t *)rdram_copy;
    uint32_t dl, ds;
    rdl_task_dl(r, task, &dl, &ds, NULL, NULL);
    RdlParams p; memset(&p, 0, sizeof p);
    p.rdram = r; p.rdram_size = GC_RDRAM_SIZE; p.dl_start = dl; p.build_objects = 1; p.decode_textures = 1;
    p.clip_x_scale = rdl_host_clip_x_scale();   /* widescreen: wider G_CULLDL / clip (docs/065 sec. 7) */
    /* live frame: object identity at emission time (rdl_emit_objmap over the
     * per-view emission range the build just wrote, docs/065 sec. 15) */
    static RdlObjMapEntry om[2048];
    uint32_t tr[8];
    memcpy(tr, r + GC_RDRAM_SIZE, sizeof tr);
    if (tr[3] == 0x4C495645u && tr[0] == task && tr[5] > tr[4] && tr[4] >= 0x80000000u) { p.hud_lo = tr[4]; p.hud_hi = tr[5]; }
    if (tr[3] == 0x4C495645u && tr[0] == task && tr[2] > tr[1] && tr[1] >= 0x80000000u && (tr[2] & 0x7FFFFFu) <= GC_RDRAM_SIZE) {
        uint32_t amb = 0;
        uint32_t n = rdl_emit_objmap(r, GC_RDRAM_SIZE, r + (tr[1] & 0x7FFFFFu), tr[2] - tr[1], om, 2048, &amb);
        if (n) { p.objmap = om; p.nobjmap = n; }
    }
    RdlFrame fr;
    memset(&fr, 0, sizeof fr);
    int n = 0;
    *out = NULL; *len = 0;
    if (rdl_run_frame(&p, &fr) >= 0 && rdl_pack_frame(&fr, out, len) == 0) {
        n = (int)fr.ndraws;
        if (blend) *blend = rdl_blend_keep(&fr);
    }
    rdl_frame_free(&fr);
    free(rdram_copy);
    return n;
}
void gcb_hle_free(void *p) { free(p); }

/* ---- draw-time HLE interpolation (docs/065 sec. 17, docs/061 P6) -----------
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
/* the mirror + trailer gcb_hle_snapshot returns, gzip'd (tests archive live pairs) */
int gcb_hle_save_snapshot(void *rdram_copy, const char *path)
{
    gzFile g = gzopen(path, "wb6");
    if (!g) return -1;
    int ok = gzwrite(g, rdram_copy, GC_RDRAM_SIZE + 32) == GC_RDRAM_SIZE + 32;
    gzclose(g);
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

/* Host view (docs/065 sec. 7): output aspect of the MTKView drawable. 4/3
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
    u32 c = car_addr(i);
    memset(o, 0, sizeof *o);
    for (int k = 0; k < 3; k++) { o->pos[k] = gc_rf32(c + 0x22C + 4 * k); o->vel[k] = gc_rf32(c + 0x220 + 4 * k); }
    for (int k = 0; k < 9; k++) o->M[k] = gc_rf32(c + 0x2EC + 4 * k);
    o->speed = sqrtf(o->vel[0] * o->vel[0] + o->vel[1] * o->vel[1] + o->vel[2] * o->vel[2]);
    o->rpm = (s16)gc_r16(c + 0x7D0);
    o->gear = (s8)gc_r8(c + IN_CAR_GEAR);
    o->steer = gc_rf32(c + IN_CAR_STEER); o->gas = gc_rf32(c + IN_CAR_GAS); o->brake = gc_rf32(c + IN_CAR_BRAKE);
    o->lap = (s8)gc_r8(c + CAR_LAPS);
    o->nextCp = (s16)gc_r16(c + CAR_NEXT_CP);
    o->kind = (s8)gc_r8(c + CAR_KIND);
    int slot = (s16)gc_r16(c + CAR_SLOT);
    if (slot >= 0 && slot < 8) {
        u32 r = rec_addr(slot);
        o->place = (s8)gc_r8(r + REC_PLACE);
        o->finished = (s8)gc_r8(r + REC_LOCKED);
        o->finishTime = gc_rf32(r + REC_FINTIME);
        o->raceDist = gc_rf32(r + REC_DIST);
    }
}

void gcb_place_car(int i, const float pos[3], const float M[9])
{
    u32 c = car_addr(i);
    for (int k = 0; k < 3; k++) { gc_wf32(c + 0x22C + 4 * k, pos[k]); gc_wf32(c + 0x238 + 4 * k, pos[k]);
        gc_wf32(c + 0x220 + 4 * k, 0); gc_wf32(c + 0x40 + 4 * k, 0); gc_wf32(c + 0x4C + 4 * k, 0); }
    for (int k = 0; k < 9; k++) gc_wf32(c + 0x2EC + 4 * k, M[k]);
}

float gcb_race_time(void) { return gc_rf32(HUD_A_RACE_TIME); }
int   gcb_laps_to_win(void) { return (s16)gc_r16(RACE_G_TOTAL_LAPS); }
void  gcb_set_laps_to_win(int n) { gc_w16(RACE_G_TOTAL_LAPS, (u16)n); }
int   gcb_num_checkpoints(void) { return (s16)gc_r16(RACE_CP_HDR + CPH_COUNT); }
void  gcb_checkpoint(int i, float p[3])
{
    u32 e = RACE_CP_TABLE + (u32)i * RACE_CP_STRIDE;
    for (int k = 0; k < 3; k++) p[k] = gc_rf32(e + CP_POS + 4 * k);
}

void gcb_hud_speed_digits(float v, char out[4]) { char d[3]; hud_speed_digits(v, d); memcpy(out, d, 3); out[3] = 0; }
void gcb_hud_clock(float s, char out[10]) { hud_clock_chars(s, out); out[9] = 0; }

/* FNV-1a 64 over the whole 8 MB mirror (tests: "nothing written back") */
uint64_t gcb_mirror_hash(void)
{
    uint64_t h = 1469598103934665603ull;
    for (u32 i = 0; i < GC_RDRAM_SIZE; i++) { h ^= gc_rdram[i]; h *= 1099511628211ull; }
    return h;
}
float    gcb_rf32(uint32_t a) { return gc_rf32(a); }
uint32_t gcb_ru32(uint32_t a) { return gc_r32(a); }
void     gcb_wf32(uint32_t a, float v) { gc_wf32(a, v); }
void     gcb_wu8(uint32_t a, uint8_t v) { gc_w8(a, v); }
uint8_t  gcb_ru8(uint32_t a) { return gc_r8(a); }
int16_t  gcb_rs16(uint32_t a) { return (int16_t)gc_r16(a); }
void     gcb_ws16(uint32_t a, int16_t v) { gc_w16(a, (u16)v); }

/* ---- HUD ------------------------------------------------------------------ */
static int32_t g_widths[8][128];
static int g_font, g_color, g_spacing;
static GcbText *g_txt; static int g_ntxt, g_maxtxt;
void gcb_set_char_widths(int font, const int32_t w[128]) { if (font >= 0 && font < 8) memcpy(g_widths[font], w, sizeof g_widths[font]); }
static s32 sk_set_font(void *u, s32 id) { s32 o = g_font; g_font = id; return o; }
static s32 sk_char_width(void *u, s32 ch) { return (ch >= 0 && ch < 128 && g_font >= 0 && g_font < 8) ? g_widths[g_font][ch] + g_spacing : 8; }
static void sk_hdr23(void *u, u8 *b2, u8 *b3) { *b2 = 0; *b3 = 0; }
static s32 sk_spacing(void *u, s32 v) { s32 o = g_spacing; g_spacing = v; return o; }
static void sk_color(void *u, s32 c) { g_color = c; }
static void sk_draw(void *u, s16 x, s16 y, const char *str)
{
    if (g_ntxt >= g_maxtxt) return;
    GcbText *t = &g_txt[g_ntxt++];
    t->x = x; t->y = y; t->color = g_color; t->font = g_font;
    strncpy(t->s, str, sizeof t->s - 1); t->s[sizeof t->s - 1] = 0;
}
static void sk_depth(void *u, f32 v) { }

/* find the game's runtime HUD object whose element def calls `cb`
 * (defs @0x80114C54 stride 0x24, objects @0x80146210 stride 0x40) */
static u32 hud_obj_for(u32 cb)
{
    for (int k = 0; k < 128; k++) {
        u32 d = 0x80114C54u + (u32)k * 0x24u;
        for (u32 o = 0; o < 0x24; o += 4) if (gc_r32(d + o) == cb) return 0x80146210u + (u32)k * 0x40u;
    }
    return 0;
}

int gcb_hud_text(GcbText *out, int max)
{
    static const HudTextSink sink = { 0, sk_set_font, sk_char_width, sk_hdr23, sk_spacing, sk_color, sk_draw, sk_depth };
    g_txt = out; g_ntxt = 0; g_maxtxt = max;
    u32 o1 = hud_obj_for(0x800EF8F4u), o2 = hud_obj_for(0x8010761Cu);
    u32 j0 = gc_r32(HUD_A_JUSTIFY), j1 = gc_r32(HUD_A_JUSTIFY_V);
    hud_speedo_digits(o1, &sink);      /* obj is not read by either body */
    hud_elapsed_time(o2, &sink);
    gc_w32(HUD_A_JUSTIFY, j0); gc_w32(HUD_A_JUSTIFY_V, j1);   /* HOST: no side effects */
    return g_ntxt;
}

int gcb_hud_minimap(uint8_t *out, int max_bytes, int *size)
{
    /* HOST: the raster is run side-effect free. In a snapshot the MAP
     * element's sprite may point at memory the frame has since reused (the
     * HUD is not running), and rastering into it every frame corrupted
     * track collision data (car fell through Track 1). So: save the bytes it
     * writes, run 0x80109468, copy the texture out, restore everything. */
    u32 obj = hud_obj_for(0x80109468u);
    *size = 0;
    if (!obj || gc_r32(obj + HUD_OBJ_SPRITE) < 0x80000000u) return 0;
    int W = gc_rs16(obj + HUD_OBJ_SIZE);
    if (W <= 0 || W > 128 || W * W > max_bytes) return 0;
    u32 tex = gc_r32(gc_r32(obj + HUD_OBJ_SPRITE) + 0x18);
    if (tex < 0x80000000u || !gc_addr_valid(tex, (u32)(W * W / 2))) return 0;
    static u8 save_tex[128 * 64], save_obj[0x40];
    u32 save_size = gc_r32(HUD_A_MAP_SIZE);
    memcpy(save_tex, gc_ptr(tex, (u32)(W * W / 2)), (size_t)(W * W / 2));
    memcpy(save_obj, gc_ptr(obj, 0x40), 0x40);
    gc_w32(obj + HUD_OBJ_FLAGS, gc_r32(obj + HUD_OBJ_FLAGS) | 0x10u);   /* request redraw */
    hud_minimap_raster(obj);
    for (int r = 0; r < W; r++) for (int c = 0; c < W; c++) {
        u8 b = gc_r8(tex + (u32)((r * W + c) / 2));
        out[r * W + c] = (c & 1) ? (b & 0xF) : (b >> 4);
    }
    memcpy(gc_ptr(tex, (u32)(W * W / 2)), save_tex, (size_t)(W * W / 2));
    memcpy(gc_ptr(obj, 0x40), save_obj, 0x40);
    gc_w32(HUD_A_MAP_SIZE, save_size);
    *size = W;
    return W;
}

int gcb_minimap_project(float x, float z, int W, float *col, float *row)
{
    s32 dx = gc_rs16(HUD_A_MAP_MAX) - gc_rs16(HUD_A_MAP_MIN);
    s32 dz = gc_rs16(HUD_A_MAP_MAX + 4) - gc_rs16(HUD_A_MAP_MIN + 4);
    if (dx <= 0 || dz <= 0 || W <= 8) return 0;
    s32 sx, sz;
    if (dz < dx) { sx = W - 8; sz = dz * sx / dx; } else { sz = W - 8; sx = dx * sz / dz; }
    s32 ox = (W - sx - 8) / 2 + 4, oz = (W - sz - 8) / 2 + 4;
    float c = (x - gc_rs16(HUD_A_MAP_MIN)) * sx / dx + ox;
    float r = (z - gc_rs16(HUD_A_MAP_MIN + 4)) * sz / dz + oz;
    if (gc_rs8(HUD_A_MIRROR) == 0) c = W - c - 1;
    *col = c; *row = (float)W - r - 1;   /* texture row as stored (see raster: w - a2 - 1) */
    return 1;
}

int gcb_car_body(int slot) { return gc_r8(0x80153E88u + (u32)slot * 8u + 1u); }
int gcb_track_id(void) { return (s16)gc_r16(RACE_CP_HDR); }
uint32_t gcb_game_state(void) { return gc_r32(0x801174B4u); }

int8_t gcb_autopilot_stick(int ahead)
{
    u32 n = gc_r16(RACE_ROAD), pts = gc_r32(RACE_ROAD + 4);
    if (n < 2 || pts < 0x80000000u) return 0;
    GcbCar c; gcb_car(gcb_player_car(), &c);
    u32 best = 0; float bd = 1e30f;
    for (u32 i = 0; i < n; i++) {
        float dx = (s16)gc_r16(pts + i * 6) - c.pos[0], dz = (s16)gc_r16(pts + i * 6 + 4) - c.pos[2];
        float d = dx * dx + dz * dz; if (d < bd) { bd = d; best = i; }
    }
    /* lap direction: pick the neighbour that points along the car's nose */
    float fx = c.M[6], fz = c.M[8];
    u32 nx = (best + 1) % n, pv = (best + n - 1) % n;
    float ax = (s16)gc_r16(pts + nx * 6) - (s16)gc_r16(pts + pv * 6), az = (s16)gc_r16(pts + nx * 6 + 4) - (s16)gc_r16(pts + pv * 6 + 4);
    int dir = (ax * fx + az * fz) >= 0 ? 1 : -1;
    u32 t = (u32)(((int)best + dir * ahead) % (int)n + (int)n) % n;
    float tx = (s16)gc_r16(pts + t * 6) - c.pos[0], tz = (s16)gc_r16(pts + t * 6 + 4) - c.pos[2];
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
