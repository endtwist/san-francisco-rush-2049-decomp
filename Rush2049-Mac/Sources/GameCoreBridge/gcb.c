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
void car_pre_phase(Car* car);   /* car_prephase.c 0x800E32CC */
void car_integrate(Car* car);   /* car_integrate.c 0x800D0424 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <zlib.h>

/* ---- merged dispatch table ---------------------------------------------
 * wave-1 table (pp_registry) is consulted by the runtime directly; the
 * wave-2 tables (renamed by scripts/build_gamecore.sh) and the hand adapters
 * below go into the runtime's hand table, which is searched first. */
#define W2(n) extern const PPPortInfo *const pp_registry_w2_##n[]; extern const int pp_registry_count_w2_##n;
W2(vehicle) W2(world) W2(loop) W2(ui)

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

/* 0x800E0050 engine-sound sync (wave-2 PASS) drives MusyX emitters through
 * sound handles; AUDIO IS NOT PORTED in the app, and with no live sound
 * system its handles are garbage (faults on 0x2). STUB: skip it. */
static PPRet h_engine_sound(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    GC_STUB("engine sound 0x800E0050 skipped: audio not ported in the app");
    return r;
}
static const PPPortInfo hi_esnd = { "engine_sound(STUB)", 0x800E0050u, "i", 'v', 32, h_engine_sound, 'h' };

/* Sound-voice table ops (table 0x80110244 under the audio mutex 0x80142728;
 * callers: engine sound 0x800E0050, sound layers in 0x800E05F0):
 * 0x80091E5C client_sync (pitch), 0x80091F34 (style), 0x80091CA4 (3-D
 * position). AUDIO IS NOT PORTED: the voice handles in a snapshot refer to a
 * sound system that is not running and fault (0x2). STUB them. */
static PPRet h_voice_stub(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    GC_STUB("sound voice ops 0x80091E5C/0x80091F34/0x80091CA4 skipped: audio not ported in the app");
    return r;
}
static const PPPortInfo hi_v1 = { "client_sync(STUB)", 0x80091E5Cu, "if", 'v', 32, h_voice_stub, 'h' };
static const PPPortInfo hi_v2 = { "voice_style(STUB)", 0x80091F34u, "if", 'v', 32, h_voice_stub, 'h' };
static const PPPortInfo hi_v3 = { "voice_pos(STUB)", 0x80091CA4u, "iffff", 'v', 32, h_voice_stub, 'h' };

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
static int g_table_n, g_hand_lanes, g_w2_shadowed;

/* wave-2 attempt ports go in only where no validated hand port exists
 * (docs/058 rule: the hand port stays primary), and never when their own
 * gate row says KFAIL/FAIL (e.g. 0x8008EA10 entity_spawn_init: wrong
 * signature and body, faults on every real call from 0x800B0180). */
extern const unsigned gcb_w2_known_fail[];   /* scripts/build_gamecore.sh, from wave2 STATUS.md */
static int g_w2_known_fail;
static void add_w2(const PPPortInfo *const *t, int n)
{
    for (int i = 0; i < n; i++) {
        if (!t[i]) continue;
        if (pp_lookup_hand(t[i]->addr)) { g_w2_shadowed++; continue; }
        int bad = 0;
        for (int k = 0; gcb_w2_known_fail[k]; k++) if (gcb_w2_known_fail[k] == t[i]->addr) bad = 1;
        if (bad) { g_w2_known_fail++; continue; }   /* KFAIL row: loud stub instead */
        pp_hand_add(t[i]);
    }
}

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
    for (int i = 0; i < pp_registry_count_w2_vehicle; i++)   /* the port the car-update guard wraps */
        if (pp_registry_w2_vehicle[i] && pp_registry_w2_vehicle[i]->addr == 0x800E56F8u) g_car_update_port = pp_registry_w2_vehicle[i];
    /* 2. wave-2 tables (renamed by scripts/build_gamecore.sh) under the hand ports. */
    add_w2(pp_registry_w2_vehicle, pp_registry_count_w2_vehicle);
    add_w2(pp_registry_w2_world, pp_registry_count_w2_world);
    add_w2(pp_registry_w2_loop, pp_registry_count_w2_loop);
    add_w2(pp_registry_w2_ui, pp_registry_count_w2_ui);
    /* 3. this file's adapters (gamecore hand ports with marshalling, the HOST
     *    guard/watchdog wrappers and the audio STUBs); they replace an entry
     *    with the same address. */
    static const PPPortInfo *const mine[] = {
        &hi_sinf, &hi_cosf, &hi_pre, &hi_int, &hi_edge, &hi_grid, &hi_route, &hi_esnd,
        &hi_v1, &hi_v2, &hi_v3, &hi_car_update, &hi_car_controls, &hi_sp_task, 0 };   /* 0x800E6AF8: ported/hand built-in */
    pp_hand_add_list(mine);
    g_table_n = pp_hand_count();
    trk_mem_attach(gc_rdram);   /* gamecore/track reads the same mirror */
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
long gcb_load_snapshot(const char *path)
{
    gcb_init();
    size_t L = strlen(path);
    if (L > 3 && !strcmp(path + L - 3, ".gz")) {
        gzFile f = gzopen(path, "rb");
        if (!f) return -1;
        int n = gzread(f, gc_rdram, GC_RDRAM_SIZE);
        gzclose(f);
        if (n != (int)GC_RDRAM_SIZE) return -1;
        /* stored already de-swapped (big-endian), see scripts/make_snapshot.sh */
        capture_keep();
        return n;
    }
    long n = gc_rdram_load_dump(path);
    if (n == (long)GC_RDRAM_SIZE) capture_keep();
    return n;
}

long gcb_load_snapshot_xor(const char *base, const char *x)
{
    long n = gcb_load_snapshot(base);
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

static long g_ticks_run;
long gcb_ticks(void) { return g_ticks_run; }
long gcb_ai_skipped(void) { return g_ai_skipped; }

int gcb_step(int flags)
{
    g_handphys = (flags & GCB_STEP_HANDPHYS) != 0;
    g_ai_enabled = (flags & GCB_STEP_AI) != 0;
    if (flags & GCB_STEP_INPUT) {
        /* osContGetReadData is host I/O; the three ROM routines after it turn
         * the pad bytes into the game's controller state. HOST: they are run
         * here, once per tick, before the sim step (their ROM caller, the
         * controller thread, is not ported). The car-controls stage
         * 0x800E681C is called by the sim step itself. */
        in_pad_read(g_pads, NULL);       /* 0x800E73D8 */
        in_pad_process();                /* 0x800E7134 */
        in_process_inputs();             /* 0x800C997C (calls controller_poll) */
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
        if ((g_ticks_run & 1) == 0) guarded_call0(0x800FA9B4u, "race_frame_update", race_frame_update);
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
static long g_audio_tasks, g_gfx_tasks;
void gcb_audio_init(double rate, int interp) { gc_audio_init(rate, interp); }
int  gcb_audio_render(float *out, int frames) { return gc_audio_render(out, frames); }
void gcb_audio_set_gain(float g) { gc_audio_set_gain(g); }
int  gcb_audio_buffered(void) { return gc_audio_buffered(); }
unsigned gcb_audio_underruns(void) { return gc_audio_underruns(); }
long gcb_audio_tasks(void) { return g_audio_tasks; }
int  gcb_audio_submit_task(uint32_t data_ptr, uint32_t nsfd)
{
    g_audio_tasks++;
    return gc_audio_submit_task(gc_rdram, data_ptr, nsfd);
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
    if (type == 2) gcb_audio_submit_task(gc_r32(t + 0x30), gc_r32(t + 0x34));   /* data_ptr, data_size */
    else if (type == 1) { g_last_gfx_task = t; g_gfx_tasks++; }
    return r;
}
static const PPPortInfo hi_sp_task = { "osSpTaskLoad(hle)", 0x8000DF80u, "i", 'v', 32, h_sp_task_load, 'h' };
long gcb_gfx_tasks(void) { return g_gfx_tasks; }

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
    if (!g_capture) g_capture = (u8 *)malloc(GC_RDRAM_SIZE);
    if (g_capture) memcpy(g_capture, gc_rdram, GC_RDRAM_SIZE);
}
static const u8 *hle_src(int src) { return src == 1 || !g_capture ? gc_rdram : g_capture; }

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
int gcb_hle_probe(uint64_t *hash, uint32_t *task_out, int *source)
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
    void *c = malloc(GC_RDRAM_SIZE);
    if (c) memcpy(c, hle_src(g_last_gfx_task ? 1 : 2), GC_RDRAM_SIZE);
    return c;
}

/* Full interpretation with texture decode + docs/062 keys on a mirror copy,
 * serialised with rdl_pack_frame ("RDLF" v1, gamecore/render/rdl_pack.c) —
 * the blob RenderHLE's RHLEFrame(packed:) reads. Slow (texture decode): call
 * off the main thread. Frees the copy; *out is malloc'd (free with
 * gcb_hle_free). Returns draws, or 0 on failure. */
int gcb_hle_build(void *rdram_copy, uint32_t task, uint8_t **out, size_t *len)
{
    const uint8_t *r = (const uint8_t *)rdram_copy;
    uint32_t dl, ds;
    rdl_task_dl(r, task, &dl, &ds, NULL, NULL);
    RdlParams p; memset(&p, 0, sizeof p);
    p.rdram = r; p.rdram_size = GC_RDRAM_SIZE; p.dl_start = dl; p.build_objects = 1; p.decode_textures = 1;
    p.clip_x_scale = rdl_host_clip_x_scale();   /* widescreen: wider G_CULLDL / clip (docs/065 sec. 7) */
    RdlFrame fr;
    memset(&fr, 0, sizeof fr);
    int n = 0;
    *out = NULL; *len = 0;
    if (rdl_run_frame(&p, &fr) >= 0 && rdl_pack_frame(&fr, out, len) == 0) n = (int)fr.ndraws;
    rdl_frame_free(&fr);
    free(rdram_copy);
    return n;
}
void gcb_hle_free(void *p) { free(p); }

/* Host view (docs/065 sec. 7): output aspect of the MTKView drawable. 4/3
 * reproduces the ROM; wider widens the RSP x clip for the next build. */
void gcb_hle_set_aspect(float aspect)
{
    RdlHostView v = *rdl_host_view();
    if (v.aspect == aspect) return;
    v.aspect = aspect < 4.0f / 3.0f ? 4.0f / 3.0f : aspect;
    v.scenery_force_all = 0;   /* the scenery-mask call site (scene walker) is not ported */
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
