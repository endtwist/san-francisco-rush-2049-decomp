/* gamecore/physics/test/oracle.c — differential validation of the decompiled
 * car physics against the ORIGINAL ROM machine code.
 *
 * Method (independent ground truth, no dump-vs-dump identities):
 *   memory  = ROM-resident code/rodata (fixtures/code_race2.bin.gz, RDRAM
 *             0x80000000..0x80140000 of rdram_race2_true) + one physics
 *             fixture (fixtures/<name>.gcfx: 6 real cars, AI state, globals);
 *   variant = a documented synthetic edit of that real state (to drive the
 *             branches the captured frames never take);
 *   REF     = run the ROM function in mipsi (R4300 interpreter, copied from
 *             gamecore/battle/test) on that state;
 *   CAND    = run the decompiled C on the same state (callees that are still
 *             stubs in C are executed as ROM code through the
 *             gc_physics_rom_callee seam, identically for REF and CAND);
 *   PASS iff the window 0x80140000..0x80160000 (all 6 cars, AI states, AI
 *   integrators, mode/reinit globals) is BYTE-IDENTICAL after both runs, and
 *   the ROM wrote nothing outside that window (tracked by mipsi).
 *
 * Branch coverage is measured on the ROM itself: PC hooks count how often
 * each branch target executed during REF runs, and every listed branch must
 * have executed at least once.
 *
 * Functions: car_integrate 0x800D0424 (with car_rotate_euler 0x800D03DC,
 * rotators 0x80090E9C/0x80090F44/0x8009EA68, __sinf/__cosf, mat3_mul_vec3
 * 0x8009E820, vec3_inv_len 0x8008B424, remap 0x800A61B0), car_pre_phase
 * 0x800E32CC (with car_steer_torque 0x800E2C70, car_engine_update
 * 0x800E2AC4), the AI throttle block 0x800E5074..0x800E52C4 (entered with
 * a2 = car, s6 = AI state, stopped at 0x800E52C4), and __sinf/__cosf
 * directly on a sweep of inputs. */
#include "mipsi.h"
#include "../car_physics.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

void car_integrate(Car* car);
void car_pre_phase(Car* car);
extern float g_throttleIntA[16], g_throttleIntB[16];

#define CODE_LEN 0x140000u
#define W_LO     0x140000u          /* compared window (physical) */
#define W_HI     0x160000u
#define W_LEN    (W_HI - W_LO)
#define BUDGET   5000000u
#define SX(v)    ((uint64_t)(int64_t)(int32_t)(uint32_t)(v))
#define F(c, off) (*(float*)((char*)(c) + (off)))

static uint8_t* g_code;
static uint8_t g_base[W_LEN], g_pre[W_LEN], g_ref[W_LEN];
static int g_verbose;
static int g_counting;
static u32 g_car;                    /* N64 address of the car under test */
static long n_cases[3], n_changed_bytes[3], n_trig, n_trig_host_diff;
static int g_rows_seen[8];

/* ---------------- ROM branch coverage ---------------- */
typedef struct { uint32_t pc; const char* what; long hits; } Cov;
static Cov g_cov[] = {
    { 0x800D053C, "integ  euler += angDelta (mode word == 4)", 0 },
    { 0x800D05AC, "integ  renormalize M (flags&0x3FF==0x3FF, reinit==0)", 0 },
    { 0x800CF290, "integ  car_flag_reset call (reinit != 0)", 0 },
    { 0x800D0684, "integ  timer clamped to 0.5", 0 },
    { 0x800D06B0, "integ  pos += M*(0,max,0)", 0 },
    { 0x80090E9C, "rotY   entry", 0 },
    { 0x80090ED4, "rotY   rotate (outside dead-zone)", 0 },
    { 0x80090F44, "rotX   entry", 0 },
    { 0x80090F7C, "rotX   rotate", 0 },
    { 0x8009EA68, "rotZ   entry", 0 },
    { 0x8009EAA0, "rotZ   rotate", 0 },
    { 0x800087BC, "sinf   range-reduced path (|x| >= 2^-1)", 0 },
    { 0x8000875C, "sinf   small polynomial path", 0 },
    { 0x800088AC, "sinf   odd quadrant (negate)", 0 },
    { 0x80008A14, "cosf   odd quadrant (negate)", 0 },
    { 0x800E32CC, "pre    entry", 0 },
    { 0x800E31D4, "pre    car_pre_sub call (flag +0xA)", 0 },
    { 0x800E3350, "pre    axle even split", 0 },
    { 0x800E3394, "pre    axle +0x80 <= 0 (rear = 0)", 0 },
    { 0x800E33BC, "pre    axle +0x8C <= 0 (front = 0)", 0 },
    { 0x800E33D8, "pre    axle proportional split", 0 },
    { 0x800E509C, "ai     velWorld.y < 0: desired *= diffScale", 0 },
    { 0x800E50E4, "ai     desired raised to speed floor (vy >= 0)", 0 },
    { 0x800E5114, "ai     gate tests +0x4E4 (+0x488 != 0x28)", 0 },
    { 0x800E5120, "ai     0x28 gate: integrators zeroed", 0 },
    { 0x800E5190, "ai     over speed: err *= 0.5", 0 },
    { 0x800E51EC, "ai     IntB < -0.75: IntA -= (IntB+0.75)/4", 0 },
    { 0x800E5220, "ai     IntB >= -0.75: IntA = 0", 0 },
    { 0x800E5244, "ai     IntB clamped to 0", 0 },
    { 0x800E526C, "ai     IntB clamped to 1", 0 },
    { 0x800E5290, "ai     IntA clamped to 0", 0 },
    { 0x800E52B4, "ai     IntA clamped to 1", 0 },
};
#define NCOV ((int)(sizeof g_cov / sizeof g_cov[0]))
static long cov_hits(uint32_t pc)
{
    for (int i = 0; i < NCOV; i++) if (g_cov[i].pc == pc) return g_cov[i].hits;
    return 0;
}
static int cov_hook(MipsCpu* c, uint32_t addr, void* u)
{
    (void)c; (void)u;
    if (g_counting)
        for (int i = 0; i < NCOV; i++) if (g_cov[i].pc == addr) g_cov[i].hits++;
    return 0;
}
static int stop_hook(MipsCpu* c, uint32_t addr, void* u) { (void)c; (void)addr; (void)u; return 2; }

/* ---------------- memory ---------------- */
static int load_code(const char* dir)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/code_race2.bin.gz", dir);
    gzFile f = gzopen(path, "rb");
    if (!f) return -1;
    g_code = malloc(CODE_LEN);
    int n = gzread(f, g_code, CODE_LEN);
    gzclose(f);
    if (n != (int)CODE_LEN) return -1;
    if (gc_be32(g_code + 0x400) != GC_BOOT_ENTRY_WORD) return -1;
    return 0;
}

static int writes_in_window(void)
{
    if (mipsi_whi == 0) return 1;   /* nothing written */
    return mipsi_wlo >= W_LO && mipsi_whi <= W_HI;
}

/* gc_physics_rom_callee: run an undecompiled callee as ROM code on the C
 * side's current car state. */
static int g_callee_fail;
static int rom_callee(u32 addr, Car* car)
{
    physics_car_to_rdram(car, g_car);
    memcpy(mipsi_mem + W_LO, gc_rdram + W_LO, W_LEN);
    MipsCpu c;
    mipsi_init(&c);
    c.r[4] = SX(g_car);
    mipsi_wlo = 0xFFFFFFFFu; mipsi_whi = 0;
    if (mipsi_call(&c, addr, BUDGET) != 0 || !writes_in_window()) {
        fprintf(stderr, "  callee 0x%08X failed: %s (writes 0x%X..0x%X)\n", addr,
                c.fault_msg, mipsi_wlo, mipsi_whi);
        g_callee_fail++;
    }
    memcpy(gc_rdram + W_LO, mipsi_mem + W_LO, W_LEN);
    physics_car_from_rdram(car, g_car);
    return 1;
}

/* ---------------- one differential case ---------------- */
enum { K_INTEG, K_PRE, K_AI };
static const char* kname[] = { "integ", "pre", "ai" };

static int ai_index(u32 car) { return gc_rs16(car + 0x7C6); }
static u32 ai_state(u32 car) { return 0x80152B2Cu + (u32)ai_index(car) * 0x3B8u; }

/* The variant has already been applied to the mirror window. */
static void run_case(int kind, const char* fix, int k, int v)
{
    char what[200];
    snprintf(what, sizeof what, "%s car%d %s v%d", fix, k, kname[kind], v);
    memcpy(g_pre, gc_rdram + W_LO, W_LEN);

    /* REF: original ROM code */
    memcpy(mipsi_mem + W_LO, g_pre, W_LEN);
    MipsCpu c;
    mipsi_init(&c);
    uint32_t fn;
    if (kind == K_AI) {
        c.r[6] = SX(g_car);
        c.r[22] = SX(ai_state(g_car));
        fn = 0x800E5074u;
    } else {
        c.r[4] = SX(g_car);
        fn = kind == K_INTEG ? 0x800D0424u : 0x800E32CCu;
    }
    mipsi_wlo = 0xFFFFFFFFu; mipsi_whi = 0;
    g_counting = 1;
    int r = mipsi_call(&c, fn, BUDGET);
    g_counting = 0;
    int ok = kind == K_AI ? (c.fault == 2) : (r == 0);
    if (!ok) printf("  REF fault (%s): %s\n", what, c.fault_msg);
    char w2[240];
    snprintf(w2, sizeof w2, "%s: ROM ran to completion", what);
    GC_CHECK(ok, w2);
    snprintf(w2, sizeof w2, "%s: ROM wrote only inside the compared window", what);
    GC_CHECK(writes_in_window(), w2);
    memcpy(g_ref, mipsi_mem + W_LO, W_LEN);
    long changed = 0;
    for (u32 i = 0; i < W_LEN; i++) changed += g_ref[i] != g_pre[i];

    /* CAND: decompiled C */
    memcpy(gc_rdram + W_LO, g_pre, W_LEN);
    memcpy(mipsi_mem + W_LO, g_pre, W_LEN);
    physics_unbind_all();
    physics_load_globals_from_rdram();
    ai_load_globals_from_rdram();
    Car cc;
    physics_car_from_rdram(&cc, g_car);
    g_callee_fail = 0;
    int ai = ai_index(g_car);
    if (kind == K_INTEG) car_integrate(&cc);
    else if (kind == K_PRE) car_pre_phase(&cc);
    else {
        static float st[0x3B8 / 4];
        gc_read_f32s(ai_state(g_car), st, 0x3B8 / 4);
        float a0 = g_throttleIntA[ai], b0 = g_throttleIntB[ai];
        ai_throttle_control(&cc, st);
        if (g_verbose > 2)
            printf("    C ai%d: pre A=%g B=%g -> A=%g B=%g gas=%g (v=%g,%g,%g des=%g f7ec=%g)\n", ai, a0, b0,
                   g_throttleIntA[ai], g_throttleIntB[ai], cc.gasFlag, cc.velWorld.x, cc.velWorld.y,
                   cc.velWorld.z, st[4], CAR_F7EC(&cc));
    }
    physics_car_to_rdram(&cc, g_car);
    if (kind == K_AI) {
        gc_wf32(0x80153F48u + (u32)ai * 4u, g_throttleIntA[ai]);
        gc_wf32(0x80153F68u + (u32)ai * 4u, g_throttleIntB[ai]);
    }
    snprintf(w2, sizeof w2, "%s: ROM callees run by the C side succeeded", what);
    GC_CHECK(g_callee_fail == 0, w2);

    long ndiff = 0;
    for (u32 i = 0; i < W_LEN; i += 4) {
        if (memcmp(g_ref + i, gc_rdram + W_LO + i, 4) == 0) continue;
        if (ndiff < 6 || g_verbose)
            printf("    diff %s @0x%08X: ROM %08X  C %08X  (pre %08X)\n", what,
                   0x80000000u + W_LO + i, gc_be32(g_ref + i), gc_be32(gc_rdram + W_LO + i),
                   gc_be32(g_pre + i));
        ndiff++;
    }
    snprintf(w2, sizeof w2, "%s: C == ROM (byte-identical window, %ld bytes changed by ROM)",
             what, changed);
    GC_CHECK(ndiff == 0, w2);
    n_cases[kind]++;
    n_changed_bytes[kind] += changed;
}

/* ---------------- variants (synthetic edits of real fixture cars) ------- */
static void restore_window(void) { memcpy(gc_rdram + W_LO, g_base, W_LEN); }

#define N_INTEG_VARIANTS 9
static void integ_variant(int v, Car* c)
{
    switch (v) {
    case 0: break;                                          /* as captured */
    case 1:                                                 /* timer clamp + correction */
        c->suspA[0] = 0.62f; c->suspA[1] = 0.9f; c->suspA[2] = 0.55f; c->suspA[3] = 0.7f;
        /* +0x5EC.. would be timers 4..15 if the loop ran 16 times */
        for (int i = 0; i < 4; i++) { c->suspC[i] = 1.5f + i; c->suspF[i] = 2.0f; }
        break;
    case 2:                                                 /* big rotation + euler */
        c->angVelLocal.x = 2.0f; c->angVelLocal.y = -3.0f; c->angVelLocal.z = 1.5f;
        gc_w32(0x8014A110u, 4);
        break;
    case 3:                                                 /* renormalize branch */
        c->flags710 |= 0x3FF;
        gc_w8(0x801427A1u, 0);
        for (int i = 0; i < 3; i++) { c->M[i] *= 1.003f; c->M[3 + i] *= 0.998f; c->M[6 + i] *= 1.0007f; }
        break;
    case 4:                                                 /* car_flag_reset branch */
        c->flags710 |= 0x3FF;
        gc_w8(0x801427A1u, 1);
        break;
    case 5: {                                               /* all three dead-zones */
        float a = 0.5e-4f / (c->dt != 0.0f ? c->dt : 1.0f);
        c->angVelLocal.x = a; c->angVelLocal.y = -a; c->angVelLocal.z = a;
        break; }
    case 6:                                                 /* large angles, no correction */
        c->angVelLocal.x = -40.0f; c->angVelLocal.y = 25.0f; c->angVelLocal.z = -70.0f;
        for (int i = 0; i < 4; i++) c->suspA[i] = 0.3f;
        break;
    case 7: {                                               /* mixed: only Y rotates, timer 3 */
        float a = 0.3e-4f / (c->dt != 0.0f ? c->dt : 1.0f);
        c->angVelLocal.x = a; c->angVelLocal.y = 9.0f; c->angVelLocal.z = -a;
        for (int i = 0; i < 3; i++) c->suspA[i] = 0.1f;
        c->suspA[3] = 0.8f;
        break; }
    case 8:                                                 /* renormalize a degenerate */
        c->flags710 |= 0x3FF;                               /* column: |col|^2 < 1e-4 */
        gc_w8(0x801427A1u, 0);                              /* hits the eps floor     */
        for (int i = 0; i < 3; i++) c->M[3 + i] *= 0.003f;
        break;
    }
}

#define N_PRE_VARIANTS (6 + 30 + 1)
static void pre_variant(int v, Car* c)
{
    switch (v) {
    case 0: break;
    case 1: c->preSubFlag = 1; break;                       /* 0x800E31D4 */
    case 2: c->gate5A8 = 1; F(c, 0x8C) = 300.0f; F(c, 0x80) = 100.0f; break;  /* sum < 500 */
    case 3: c->gate5A8 = 1; F(c, 0x8C) = 400.0f; F(c, 0x80) = 300.0f; break;  /* proportional */
    case 4: c->gate5A8 = 1; F(c, 0x8C) = 600.0f; F(c, 0x80) = -5.0f; break;   /* rear = 0 */
    case 5: c->gate5A8 = 1; F(c, 0x8C) = -5.0f; F(c, 0x80) = 600.0f; break;   /* front = 0 */
    case 36: c->preSubFlag = 0; break;                      /* no 0x800E31D4 call */
    default: {                                              /* gear x transmission grid */
        int g = v - 6;
        c->steerA = (s16)(g % 6);
        c->driveType = (s8)(g / 6);
        break; }
    }
}

#define N_AI_VARIANTS 13
static void ai_variant(int v, Car* c)
{
    int ai = CAR_AI_INDEX(c);
    u32 st = ai_state(g_car);
    switch (v) {
    case 0: break;
    case 1: c->velWorld.y = -fabsf(c->velWorld.y) - 5.0f; break;
    case 2: c->velWorld.y = fabsf(c->velWorld.y) + 5.0f; gc_wf32(st + 0x10, 500.0f); break;
    case 3: gc_w8(0x801543C8u, 0); ((u8*)c)[0x488] = 0x28; break;   /* gate applies */
    case 4: gc_w8(0x801543C8u, 3); ((u8*)c)[0x488] = 0x28; break;   /* d >= 2: no gate */
    case 5: gc_wf32(0x80153F68u + ai * 4u, -1.2f); gc_wf32(0x80153F48u + ai * 4u, 0.3f); break;
    case 6: gc_wf32(0x80153F68u + ai * 4u, 3.0f); break;
    case 7: c->velWorld.x *= 3.0f; c->velWorld.y *= 3.0f; c->velWorld.z *= 3.0f; break;
    case 8: c->velWorld.x *= 0.05f; c->velWorld.y *= 0.05f; c->velWorld.z *= 0.05f; break;
    case 9: gc_wf32(0x80153F68u + ai * 4u, -3.0f); gc_wf32(0x80153F48u + ai * 4u, 0.9f); break;
    case 10: gc_wf32(0x80153F68u + ai * 4u, -0.9f); gc_wf32(0x80153F48u + ai * 4u, -2.0f); break;
    case 11: c->velWorld.y = fabsf(c->velWorld.y) + 5.0f; gc_wf32(st + 0x10, 10.0f); break; /* floor */
    case 12: gc_w8(0x801543C8u, 0); ((u8*)c)[0x488] = 0; ((u8*)c)[0x4E4] = 0x28; break;    /* 2nd gate byte */
    }
}

static void run_fixture(const char* dir, const char* name)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/%s.gcfx", dir, name);
    gc_rdram_clear();
    memcpy(gc_rdram, g_code, CODE_LEN);
    if (gc_fixture_load(path) < 0) { printf("SKIP: fixture %s missing\n", path); return; }
    memcpy(mipsi_mem, gc_rdram, MIPSI_RAM_SIZE);
    memcpy(g_base, gc_rdram + W_LO, W_LEN);
    for (int k = 0; k < 6; k++) {
        u32 car = 0x8014A250u + (u32)k * 0x808u;
        u32 t = gc_r32(car);
        if (t < 0x80110000u || t >= 0x80120000u) continue;
        g_car = car;
        for (int kind = 0; kind < 3; kind++) {
            int nv = kind == K_INTEG ? N_INTEG_VARIANTS : kind == K_PRE ? N_PRE_VARIANTS : N_AI_VARIANTS;
            if (kind == K_AI && (k == 0 || ai_index(car) < 0 || ai_index(car) >= 6)) continue;
            for (int v = 0; v < nv; v++) {
                restore_window();
                Car c;
                physics_car_from_rdram(&c, car);
                if (kind == K_INTEG) integ_variant(v, &c);
                else if (kind == K_PRE) {
                    pre_variant(v, &c);
                    if (c.driveType >= 0 && c.driveType < 8) g_rows_seen[(int)c.driveType] = 1;
                } else ai_variant(v, &c);
                physics_car_to_rdram(&c, car);
                run_case(kind, name, k, v);
            }
        }
    }
    restore_window();
    memcpy(mipsi_mem + W_LO, g_base, W_LEN);
}

/* ---------------- __sinf / __cosf sweep ---------------- */
static uint32_t rom_trig(uint32_t fn, float x)
{
    MipsCpu c;
    mipsi_init(&c);
    memcpy(&c.f[12], &x, 4);
    if (mipsi_call(&c, fn, 10000) != 0) return 0xDEADBEEFu;
    return c.f[0];
}
static uint32_t lcg_state = 0x2049u;
static uint32_t lcg(void) { lcg_state = lcg_state * 1664525u + 1013904223u; return lcg_state; }

static void trig_one(float x)
{
    uint32_t rs = rom_trig(0x80008730u, x), rc = rom_trig(0x800088F0u, x);
    float cs = gc_rom_sinf(x), cc = gc_rom_cosf(x);
    uint32_t bs = gc_bits_from_f32(cs), bc = gc_bits_from_f32(cc);
    char what[96];
    if (rs != bs || g_verbose > 1) {
        snprintf(what, sizeof what, "__sinf(%a) C == ROM", (double)x);
        GC_CHECK_U32(bs, rs, what);
    }
    if (rc != bc || g_verbose > 1) {
        snprintf(what, sizeof what, "__cosf(%a) C == ROM", (double)x);
        GC_CHECK_U32(bc, rc, what);
    }
    float hs = sinf(x), hc = cosf(x);
    if (x == x && (gc_bits_from_f32(hs) != rs || gc_bits_from_f32(hc) != rc)) n_trig_host_diff++;
    n_trig++;
}

static void trig_sweep(void)
{
    g_counting = 1;
    static const float edge[] = { 0.0f, -0.0f, 1e-30f, 2.9802322e-8f, 2.98023259e-8f, 0.5f, -0.5f,
        1.5707963f, 1.5707964f, 3.1415925f, 3.1415927f, -3.1415927f, 4.712389f, 6.2831855f,
        1e4f, -1e4f, 268435440.0f, 268435456.0f, -268435456.0f, 1e30f, INFINITY, -INFINITY, NAN };
    for (size_t i = 0; i < sizeof edge / sizeof edge[0]; i++) trig_one(edge[i]);
    for (int i = 0; i < 20000; i++) {                       /* every bit pattern class */
        uint32_t b = lcg();
        float x; memcpy(&x, &b, 4);
        trig_one(x);
    }
    for (int i = 0; i < 20000; i++) {                       /* rotator-relevant range */
        float x = ((float)(lcg() >> 8) / 16777216.0f - 0.5f) * 8.0f;
        trig_one(x);
    }
    for (int i = 0; i < 20000; i++) {                       /* small angles, dead-zone edge */
        float x = ((float)(lcg() >> 8) / 16777216.0f - 0.5f) * 0.02f;
        trig_one(x);
    }
    for (int i = 0; i < 5000; i++) {                        /* multiples of pi/2 */
        float x = (float)((int)(lcg() % 200) - 100) * 1.5707963267948966f;
        trig_one(x);
        trig_one(nextafterf(x, INFINITY));
        trig_one(nextafterf(x, -INFINITY));
    }
    g_counting = 0;
}

int main(int argc, char** argv)
{
    const char* dir = argc > 1 ? argv[1] : "fixtures";
    const char* v = getenv("GC_VERBOSE");
    g_verbose = v ? atoi(v) > 0 ? atoi(v) : 1 : 0;
    mipsi_mem = calloc(1, MIPSI_MEM_SIZE);
    if (load_code(dir) != 0) { printf("SKIP: %s/code_race2.bin.gz missing or bad\n", dir); return 0; }
    gc_rdram_init();
    for (int i = 0; i < NCOV; i++) mipsi_set_hook(g_cov[i].pc, cov_hook, NULL);
    mipsi_set_hook(0x800E52C4u, stop_hook, NULL);
    gc_physics_rom_callee = rom_callee;

    /* trig sweep runs on the code image alone */
    gc_rdram_clear();
    memcpy(gc_rdram, g_code, CODE_LEN);
    memcpy(mipsi_mem, gc_rdram, MIPSI_RAM_SIZE);
    trig_sweep();

    static const char* names[] = {
        "rdram_race2_true", "rdram_T4", "ai_live", "fr_600", "fr_900", "fr_1200",
        "fr_1500", "fr_1800", "full_a", "rdram_new_true", "rdram_menu",
    };
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) run_fixture(dir, names[i]);
    gc_physics_rom_callee = NULL;

    printf("  oracle cases (C vs ROM, byte-identical): integ %ld, pre_phase %ld, ai %ld\n",
           n_cases[K_INTEG], n_cases[K_PRE], n_cases[K_AI]);
    printf("  bytes changed by the ROM over all cases: integ %ld, pre_phase %ld, ai %ld\n",
           n_changed_bytes[K_INTEG], n_changed_bytes[K_PRE], n_changed_bytes[K_AI]);
    printf("  __sinf/__cosf: %ld inputs bit-exact vs ROM; host sinf/cosf differ on %ld of them\n",
           n_trig, n_trig_host_diff);
    printf("  transmission rows (driveType) exercised in pre_phase:");
    for (int i = 0; i < 8; i++) if (g_rows_seen[i]) printf(" %d", i);
    printf("\n  ROM branch coverage (hits during REF runs):\n");
    for (int i = 0; i < NCOV; i++) {
        printf("    %-55s %7ld\n", g_cov[i].what, g_cov[i].hits);
        char what[120];
        snprintf(what, sizeof what, "ROM branch executed: %s", g_cov[i].what);
        GC_CHECK(g_cov[i].hits > 0, what);
    }
    /* dead-zone skips = entries - rotations */
    GC_CHECK(cov_hits(0x80090E9C) > cov_hits(0x80090ED4), "rotY dead-zone skip executed");
    GC_CHECK(cov_hits(0x800E32CC) > cov_hits(0x800E31D4), "pre: car_pre_sub skipped (flag 0)");
    GC_CHECK(cov_hits(0x80090F44) > cov_hits(0x80090F7C), "rotX dead-zone skip executed");
    GC_CHECK(cov_hits(0x8009EA68) > cov_hits(0x8009EAA0), "rotZ dead-zone skip executed");
    GC_CHECK(n_cases[K_INTEG] > 0 && n_cases[K_PRE] > 0 && n_cases[K_AI] > 0, "oracle ran cases");
    GC_CHECK(n_trig_host_diff > 0, "teeth: host sinf/cosf differ from ROM __sinf/__cosf");
    return gc_test_summary("physics-oracle");
}
