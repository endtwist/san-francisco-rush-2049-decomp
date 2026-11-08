/* gamecore/physics/test_physics.c — fixture tests for the decompiled car
 * physics / AI. Every check compares the compiled decomp against RDRAM
 * captured from the real game (fixtures/<name>.gcfx, cut from mupen64plus dumps
 * by tools/make_fixtures.c). See docs/041 for what each check proves.
 *
 * Method: a dump is a POST-frame state. For each function we either
 *  (a) re-run it on a host Car whose inputs are recovered from the post state
 *      (inputs the function does not overwrite) and require the outputs to
 *      match the dump BIT-EXACTLY ("replay"), or
 *  (b) recompute the function's output equations from the dump's own fields
 *      with the decomp's operation order and require bit-exact agreement
 *      ("post-state identity").
 * Build: -ffp-contract=off (MIPS FPU has no FMA).
 *
 * Scope (docs/041 sec. 4): these are checks against REAL frames. Branches the
 * captured frames never take, and every function whose pre-state cannot be
 * recovered from one dump (car_pre_phase, the AI throttle block, the
 * rotators), are validated by the ROM differential oracle instead
 * (physics/test/oracle.c: decompiled C vs the original MIPS code run in an
 * interpreter on identical states, byte-identical). Dump-vs-dump identities
 * that ran no C (pre-phase tail, AI gasFlag == IntB) were removed. */
#include "car_physics.h"
#include <zlib.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

void car_steer_torque(Car* car);
void car_integrate(Car* car);
void mat3_mul_vec3(Vec3* out, const Vec3* v, const float* M);
void car_vel_remap(const Vec3* vw, Vec3* vl, const float* M);

static int verbose = 0;
static int n_integ_skip = 0;
/* "teeth": the upstream (pre-gamecore) formulas must be REFUTED by the same
 * RDRAM, otherwise these fixtures could not tell right from wrong. */
static int refute_engbig = 0, refute_remap = 0, refute_gearrow = 0;
static int n_engine_replay = 0, n_engine_dt = 0, n_integ = 0, n_integ_replay = 0;

#define BITS(f) gc_bits_from_f32(f)
static int same(float a, float b) { return BITS(a) == BITS(b); }
#define CHECK_BITS(got, want, what) GC_CHECK_U32(BITS(got), BITS(want), what)

/* ---------------- engine 0x800E2AC4 + gear lookup 0x800E2C70 ------------ */
static void test_engine(const char* tag, int k, const Car* post)
{
    char what[160];
    Car in = *post;

    /* gear lookup: inputs driveType(+9), gear(+0x3F4), tables. */
    in.f428 = 0; in.f42C = 0;
    car_steer_torque(&in);
    snprintf(what, sizeof what, "%s car%d steer_torque f428", tag, k);
    CHECK_BITS(in.f428, post->f428, what);
    snprintf(what, sizeof what, "%s car%d steer_torque f42C", tag, k);
    CHECK_BITS(in.f42C, post->f42C, what);

    /* upstream gear lookup used a 14-float row: g_steerTable[drive*14+gear] */
    {
        int idx = post->driveType * 14 + post->steerA;
        if (idx >= 0 && idx < 30 && !same(gc_rf32(0x80110EC0u + 4u * (u32)idx) * CAR_TYPE2_F(post, 0xC), post->f428))
            refute_gearrow++;
    }
    /* identities that hold on every engine path */
    snprintf(what, sizeof what, "%s car%d engBig == throttleState*f42C", tag, k);
    CHECK_BITS(post->engBig, post->throttleState * post->f42C, what);

    float limit = gc_rf32(0x801243DCu), f14;
    if (limit < post->engC) f14 = 0.0f;
    else f14 = ((limit - post->engC) * 1.25f) * CAR_TYPE_F(post, 0xA8);
    int freeRev = (post->steerA == 0 || f14 == 0.0f);

    in = *post;
    if (freeRev) {
        /* pre engSpeed (after min-RPM clamp) is stored to +0x424 */
        in.engSpeed = post->engD;
        in.engBig = in.engB = in.throttleState = -12345.0f;
        car_engine_update(&in);
        snprintf(what, sizeof what, "%s car%d engine(free-rev) engSpeed", tag, k);
        CHECK_BITS(in.engSpeed, post->engSpeed, what);
        snprintf(what, sizeof what, "%s car%d engine(free-rev) engBig", tag, k);
        CHECK_BITS(in.engBig, post->engBig, what);
        snprintf(what, sizeof what, "%s car%d engine(free-rev) engB", tag, k);
        CHECK_BITS(in.engB, post->engB, what);
        snprintf(what, sizeof what, "%s car%d engine(free-rev) throttleState", tag, k);
        CHECK_BITS(in.throttleState, post->throttleState, what);
        n_engine_replay++;
        return;
    }
    /* upstream: engBig = throttleState * f6 (f6 = new +0x418) */
    if (!same(post->engBig, post->throttleState * post->engB)) refute_engbig++;
    /* drivetrain path identities */
    snprintf(what, sizeof what, "%s car%d engD == engB2*f42C", tag, k);
    CHECK_BITS(post->engD, post->engB2 * post->f42C, what);
    float f0 = post->f42C * post->f42C;
    float f6 = 1.0f / (1.0f / post->engA + f0 / CAR_TYPE_F(post, 0xA0));
    snprintf(what, sizeof what, "%s car%d engB == 1/(1/engA + f42C^2/tA0)", tag, k);
    CHECK_BITS(post->engB, f6, what);
    float wheelTorque = f14 * CAR_TYPE2_F(post, 0x10);
    int accepted = same(post->throttleState, wheelTorque) || same(post->throttleState, -wheelTorque);
    int rejected = same(post->throttleState, post->engForce) && same(post->engSpeed, post->engD);
    snprintf(what, sizeof what, "%s car%d throttleState is +-torque or engForce", tag, k);
    GC_CHECK(accepted || rejected, what);
    if (accepted) {
        /* replay: recover pre engSpeed from the accept-branch update */
        float d = ((post->engForce - post->throttleState) * CAR_TYPE_F(post, 0xA0)) * post->dt;
        in.engSpeed = post->engSpeed - d;
        in.engBig = in.engB = in.throttleState = in.engD = -12345.0f;
        car_engine_update(&in);
        snprintf(what, sizeof what, "%s car%d engine(drive) throttleState", tag, k);
        CHECK_BITS(in.throttleState, post->throttleState, what);
        snprintf(what, sizeof what, "%s car%d engine(drive) engBig", tag, k);
        CHECK_BITS(in.engBig, post->engBig, what);
        snprintf(what, sizeof what, "%s car%d engine(drive) engB", tag, k);
        CHECK_BITS(in.engB, post->engB, what);
        snprintf(what, sizeof what, "%s car%d engine(drive) engD", tag, k);
        CHECK_BITS(in.engD, post->engD, what);
        snprintf(what, sizeof what, "%s car%d engine(drive) engSpeed", tag, k);
        GC_CHECK_F32(in.engSpeed, post->engSpeed, fabsf(post->engSpeed) * 2e-7f, what);
        n_engine_dt++;
    }
}

/* ---------------- integrator 0x800D0424 ---------------------------------- */
static float vlen(Vec3 v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

/* inverse of car_rotate_euler (Y, then X, then Z): Z^-1, X^-1, Y^-1. Used
 * ONLY to reconstruct an approximate M_pre for the position/timer replay
 * below; it is not evidence for the rotators (the replay no longer compares
 * M or velWorld - that was circular). The rotators are validated
 * bit-exactly against the ROM by physics/test/oracle.c. */
static void inv_rot(const Vec3* d, float* M)
{
    const float eps = 9.99999974738e-05f;
    float a;
    a = -d->z;
    if (a < -eps || eps < a) { float s = gc_rom_sinf(a), c = gc_rom_cosf(a);
        for (int r = 0; r < 3; r++) { float m0 = M[r], m1 = M[3 + r];
            M[r] = m0 * c - m1 * s; M[3 + r] = m0 * s + m1 * c; } }
    a = -d->x;
    if (a < -eps || eps < a) { float s = gc_rom_sinf(a), c = gc_rom_cosf(a);
        for (int r = 0; r < 3; r++) { float m1 = M[3 + r], m2 = M[6 + r];
            M[3 + r] = m1 * c - m2 * s; M[6 + r] = m1 * s + m2 * c; } }
    a = -d->y;
    if (a < -eps || eps < a) { float s = gc_rom_sinf(a), c = gc_rom_cosf(a);
        for (int r = 0; r < 3; r++) { float m0 = M[r], m2 = M[6 + r];
            M[r] = m2 * s + m0 * c; M[6 + r] = m2 * c - m0 * s; } }
}

static void test_integrator(const char* tag, int k, const Car* post)
{
    char what[160];
    /* (b) post-state identities, bit-exact: steps 6, 8, 9 */
    Vec3 vl;
    car_vel_remap(&post->velWorld, &vl, post->M);
    snprintf(what, sizeof what, "%s car%d integ velLocal == M^T velWorld", tag, k);
    CHECK_BITS(vl.x, post->velLocal.x, what);
    CHECK_BITS(vl.y, post->velLocal.y, what);
    CHECK_BITS(vl.z, post->velLocal.z, what);
    {   /* upstream: velWorld = M * velLocal (no transpose) after rotation */
        Vec3 up_; mat3_mul_vec3(&up_, &post->velLocal, post->M);
        if (!same(up_.x, post->velWorld.x) || !same(up_.z, post->velWorld.z)) refute_remap++;
    }
    for (int i = 0; i < 4; i++) {
        Vec3 w;
        mat3_mul_vec3(&w, &post->contactsLocal2[i], post->M);
        snprintf(what, sizeof what, "%s car%d integ contactsWorld2[%d]", tag, k, i);
        CHECK_BITS(post->pos.x + w.x, post->contactsWorld2[i].x, what);
        CHECK_BITS(post->pos.y + w.y, post->contactsWorld2[i].y, what);
        CHECK_BITS(post->pos.z + w.z, post->contactsWorld2[i].z, what);
        const float* src = (const float*)(CAR_TYPE(post) + 0x70 + i * 0xC);
        Vec3 t = { src[0], post->timers[i] + src[1], src[2] };
        mat3_mul_vec3(&w, &t, post->M);
        snprintf(what, sizeof what, "%s car%d integ contactsWorld1[%d] (type+0x70 rows)", tag, k, i);
        CHECK_BITS(post->pos.x + w.x, post->contactsWorld1[i].x, what);
        CHECK_BITS(post->pos.y + w.y, post->contactsWorld1[i].y, what);
        CHECK_BITS(post->pos.z + w.z, post->contactsWorld1[i].z, what);
    }
    /* step 3 (+7): pos - (prev + velWorld*dt) lies along M column 1 with
     * length = the timer max excess (>= 0); exactly zero when no timer
     * exceeded the running max. */
    Vec3 p3 = { post->prevPos.x + post->velWorld.x * post->dt,
                post->prevPos.y + post->velWorld.y * post->dt,
                post->prevPos.z + post->velWorld.z * post->dt };
    Vec3 r = { post->pos.x - p3.x, post->pos.y - p3.y, post->pos.z - p3.z };
    const float* up = post->M + 3;
    float along = r.x * up[0] + r.y * up[1] + r.z * up[2];
    Vec3 perp = { r.x - along * up[0], r.y - along * up[1], r.z - along * up[2] };
    snprintf(what, sizeof what, "%s car%d integ pos residual is M*(0,max,0), max>=0", tag, k);
    GC_CHECK(along > -1e-3f && vlen(perp) < 2e-3f, what);
    if (verbose)
        printf("    %s car%d residual along=%.6f perp=%.6f\n", tag, k, (double)along, (double)vlen(perp));
    n_integ++;

    /* (a) replay: reconstruct the pre state and run car_integrate */
    Car in = *post;
    Vec3 ad = { post->angVelLocal.x * post->dt, post->angVelLocal.y * post->dt,
                post->angVelLocal.z * post->dt };
    inv_rot(&ad, in.M);
    in.pos = post->prevPos;
    car_vel_remap(&post->velWorld, &in.velLocal, in.M);    /* velLocal_pre = M_pre^T vw */
    /* Recover the pre-clamp timers. The ROM loop 0x800D0660..0x800D068C
     * clamps only timers[0..3] (+0x5DC..+0x5E8): each one that raises the
     * running max is set to 0.5 and the max becomes the position correction
     * along M column 1. Seed: one timer currently == 0.5 set to 0.5+along;
     * with along == 0 the post timers must already be a fixed point of the
     * clamp. If no seed reproduces the post timers, the integrator was not
     * the last writer of +0x5DC this frame and the replay does not apply
     * (expected never: with the 4-pass loop all 66 cars apply). */
    {
        int ok = 0;
        for (int j = (along > 1e-4f ? 0 : -1); j < 4 && !ok; j++) {
            float tt[4], mx = 0.0f;
            memcpy(tt, post->timers, sizeof tt);
            if (j >= 0) { if (tt[j] != 0.5f) continue; tt[j] = 0.5f + along; }
            float pre_j = j >= 0 ? tt[j] : 0.0f;
            for (int i = 0; i < 4; i++) { float e = tt[i] - 0.5f; if (mx < e) { mx = e; tt[i] = 0.5f; } }
            if (memcmp(tt, post->timers, sizeof tt) == 0 &&
                (j < 0 ? mx == 0.0f : fabsf(mx - along) < 1e-6f)) {
                ok = 1;
                if (j >= 0) in.timers[j] = pre_j;
            }
        }
        if (!ok) { n_integ_skip++; return; }
    }
    memset(&in.contactsWorld1, 0, sizeof in.contactsWorld1);
    memset(&in.contactsWorld2, 0, sizeof in.contactsWorld2);
    car_integrate(&in);
    snprintf(what, sizeof what, "%s car%d integ replay prevPos", tag, k);
    CHECK_BITS(in.prevPos.x, post->prevPos.x, what);
    snprintf(what, sizeof what, "%s car%d integ replay pos", tag, k);
    GC_CHECK_F32(in.pos.x, post->pos.x, 2e-3f, what);
    GC_CHECK_F32(in.pos.y, post->pos.y, 2e-3f, what);
    GC_CHECK_F32(in.pos.z, post->pos.z, 2e-3f, what);
    snprintf(what, sizeof what, "%s car%d integ replay timers[0..3] (clamp)", tag, k);
    for (int i = 0; i < 4; i++) CHECK_BITS(in.timers[i], post->timers[i], what);
    snprintf(what, sizeof what, "%s car%d integ replay contactsWorld1.y (timer term)", tag, k);
    for (int i = 0; i < 4; i++) GC_CHECK_F32(in.contactsWorld1[i].y, post->contactsWorld1[i].y, 3e-3f, what);
    snprintf(what, sizeof what, "%s car%d integ replay contactsWorld2", tag, k);
    for (int i = 0; i < 4; i++) GC_CHECK_F32(in.contactsWorld2[i].y, post->contactsWorld2[i].y, 3e-3f, what);
    n_integ_replay++;
}

/* docs/067: the ports read .rodata constants (libultra trig tables, ...)
 * from the mirror: put the ROM-resident code image (RDRAM 0x80000000..
 * 0x80140000 of rdram_race2_true, fixtures/code_race2.bin.gz) under every
 * fixture, as the game has it. */
static int load_code_image(const char* dir)
{
    char p[1024]; snprintf(p, sizeof p, "%s/code_race2.bin.gz", dir);
    gzFile f = gzopen(p, "rb");
    if (!f) return -1;
    int n = gzread(f, gc_rdram, 0x140000);
    gzclose(f);
    return n == 0x140000 ? 0 : -1;
}

static int run_fixture(const char* dir, const char* name)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/%s.gcfx", dir, name);
    gc_rdram_clear();
    physics_unbind_all();
    if (load_code_image(dir)) { printf("SKIP: %s/code_race2.bin.gz missing\n", dir); return 0; }
    if (gc_fixture_load(path) < 0) { printf("SKIP: fixture %s missing\n", path); return 0; }
    GC_CHECK_U32(gc_r32(0x80000400), GC_BOOT_ENTRY_WORD, "fixture byte order");
    physics_load_globals_from_rdram();
    ai_load_globals_from_rdram();
    for (int k = 0; k < 6; k++) {
        u32 c = 0x8014A250u + (u32)k * 0x808u;
        u32 t = gc_r32(c);
        if (t < 0x80110000u || t >= 0x80120000u) continue;
        Car post;
        physics_car_from_rdram(&post, c);
        test_engine(name, k, &post);
        test_integrator(name, k, &post);
    }
    return 1;
}

int main(int argc, char** argv)
{
    const char* dir = argc > 1 ? argv[1] : "fixtures";
    verbose = getenv("GC_VERBOSE") != NULL;
    static const char* names[] = {
        "rdram_race2_true", "rdram_T4", "ai_live", "fr_600", "fr_900", "fr_1200",
        "fr_1500", "fr_1800", "full_a", "rdram_new_true", "rdram_menu",
    };
    int ran = 0;
    for (size_t i = 0; i < GC_ARRAY_COUNT(names); i++) ran += run_fixture(dir, names[i]);
    if (!ran) { printf("SKIP: no fixtures\n"); return 0; }

    /* struct load sanity: known car-0 fields of rdram_race2_true (doc 024) */
    gc_rdram_clear(); physics_unbind_all();
    char p[1024]; snprintf(p, sizeof p, "%s/rdram_race2_true.gcfx", dir);
    if (gc_fixture_load(p) > 0) {
        Car c; physics_car_from_rdram(&c, 0x8014A250u);
        GC_CHECK_U32(c.typeAddr, 0x801108D0u, "race2 car0 typeAddr = ROCKET ZX table");
        GC_CHECK_U32(c.type2Addr, 0x801116D0u, "race2 car0 type2Addr");
        GC_CHECK_F32(c.f428, 3.41f, 1e-6f, "race2 car0 f428 = 3.410 (gear 1 x 1.1)");
        GC_CHECK_F32(c.f42C, 11.253f, 1e-5f, "race2 car0 f42C = 11.253");
        GC_CHECK_F32(CAR_TYPE_F(&c, 0xA0), 2.5f, 0, "ROCKET ZX type+0xA0 = 2.5");
        GC_CHECK_F32(CAR_TYPE_F(&c, 0xA8), 1000.0f, 0, "ROCKET ZX type+0xA8 = 1000");
        Car c1; physics_car_from_rdram(&c1, 0x8014AA58u);
        GC_CHECK_F32(c1.gasFlag, 0.455f, 5e-4f, "race2 AI car1 gasFlag 0.455 (doc 032)");
    }
    printf("  replays: engine free-rev %d, engine drive %d, integrator %d (identities %d, "
           "replay n/a %d)\n",
           n_engine_replay, n_engine_dt, n_integ_replay, n_integ, n_integ_skip);
    printf("  upstream formulas refuted by RDRAM: engBig=thr*f6 %d, "
           "velWorld=M*velLocal %d, 14-float gear row %d\n",
           refute_engbig, refute_remap, refute_gearrow);
    GC_CHECK(refute_engbig > 0, "fixtures refute upstream engBig formula");
    GC_CHECK(refute_remap > 0, "fixtures refute upstream non-transposed remap");
    /* With the ROM's 4-pass timer clamp every fixture car's post state is
     * explained by the integrator; with the old 16-pass loop 17 were not. */
    GC_CHECK(n_integ_replay == n_integ && n_integ_skip == 0, "integrator replay applies to every car");
    /* refute_gearrow is 0: every fixture car has driveType 0, where both
     * strides index the same row. The 6-float row stride for driveType 1..4
     * is validated against the ROM by physics/test/oracle.c (pre_phase gear x
     * transmission grid). */
    return gc_test_summary("physics");
}
