/* Helper shims for the decompiled Rush 2049 car physics.
 * These implement the documented semantics of ROM subroutines that are
 * referenced by the decompiled pipeline but not yet decompiled themselves.
 * Contracts come from disassembly comments in car_integrate.c / car_physics.h.
 */
#include "car_physics.h"
#include "physai.h"
#include <math.h>

/* ---- shared declarations (decompiled + shim) ---- */
void car_engine_update(Car* car);   /* car_engine.c 0x800E2AC4 */
void contact_impulse(Vec3* vel, Vec3* angVel, float* tune, float axleForce,
                     Vec3* contact, Vec3* springState, float* M, Vec3* wheel);
void wheel_pre_pass(Car* car);
void wheel_force(Car* car, Vec3* contact, Vec3* out, float* suspP,
                void* wheelStruct, int i);
void phase_a_tail(Car* car);
void scale_row_by_vec(Car* car, float* row, Vec3* v);
void car_input_smooth(Car* car);
void car_pre_sub(Car* car);

/* 0x8009E820: out[r] = sum_c v[c]*M[c][r]  (M column-major 3x3) */
void mat3_mul_vec3(Vec3* out, const Vec3* v, const float* M)
{
    out->x = v->x*M[0] + v->y*M[3] + v->z*M[6];
    out->y = v->x*M[1] + v->y*M[4] + v->z*M[7];
    out->z = v->x*M[2] + v->y*M[5] + v->z*M[8];
}

/* 0x8008B424: 1/sqrt(|v|^2), |v|^2 floored at [0x80123888] = 1e-4f
 * (bits 0x38D1B717, read from RDRAM; upstream used 1e-9). */
float vec3_inv_len(const Vec3* v)
{
    const float eps = gc_rf32(0x80123888u);          /* .rodata, read from the mirror */
    float l2 = (v->x*v->x + v->y*v->y) + v->z*v->z;
    if (l2 < eps) l2 = eps;
    return 1.0f / sqrtf(l2);
}

void vec3_normalize(Vec3* v)
{
    float il = vec3_inv_len(v);
    v->x *= il; v->y *= il; v->z *= il;
}

/* ---- libultra __sinf 0x80008730 / __cosf 0x800088F0, 1:1 from the ROM ----
 * Double-precision range reduction + odd polynomial. Constants are the ROM's
 * own doubles (read from RDRAM: P[1..4] at 0x8002D758.. (sin) and
 * 0x8002D7A8.. (cos, same values), 1/pi 0x8002D778, pi_hi 0x8002D780,
 * pi_lo 0x8002D788). Operation order follows the disassembly; results are
 * bit-exact against the ROM code run in physics/test/oracle.c (sweep over
 * every exponent range, plus every call made by the rotators). */
/* docs/067: no ROM constant is compiled in. Each function reads its own
 * .rodata (sin: table 0x8002D750, cos: 0x8002D7A0) from the mirror, at the
 * addresses its ldc1/lwc1 use: P1..P4 at table+0x08/+0x10/+0x18/+0x20,
 * 1/pi, pi_hi, pi_lo, the zero result and the quiet NaN 0x8002D880. */
typedef struct { u32 tab, rpi, pihi, pilo, zero; } TrigRo;
static const TrigRo kSinRo = { 0x8002D750u, 0x8002D778u, 0x8002D780u, 0x8002D788u, 0x8002D790u };
static const TrigRo kCosRo = { 0x8002D7A0u, 0x8002D7C8u, 0x8002D7D0u, 0x8002D7D8u, 0x8002D7E0u };
static double ro_f64(u32 a) { u64 u = (u64)gc_r32(a) << 32 | gc_r32(a + 4); double d; memcpy(&d, &u, 8); return d; }

static double trig_poly(const TrigRo *t, double xsq)    /* f14 in both fns */
{
    return ro_f64(t->tab + 0x08) + ((ro_f64(t->tab + 0x20) * xsq + ro_f64(t->tab + 0x18)) * xsq + ro_f64(t->tab + 0x10)) * xsq;
}
static float trig_nan_or_zero(const TrigRo *t, float x) /* 0x800088C8 / 0x80008A30 */
{
    if (x == x) return gc_rf32(t->zero);
    return gc_rf32(0x8002D880u);                        /* quiet NaN word of the ROM */
}

float gc_rom_sinf(float x)   /* 0x80008730 */
{
    u32 ix; memcpy(&ix, &x, 4);
    int xpt = (int)(((s32)ix >> 22) & 0x1FF);
    if (xpt < 0xFF) {
        if (xpt < 0xE6) return x;                       /* tiny: sin x = x */
        double dx = (double)x, xsq = dx * dx;
        return (float)((dx * xsq) * trig_poly(&kSinRo, xsq) + dx);
    }
    if (xpt >= 0x136) return trig_nan_or_zero(&kSinRo, x);   /* |x| >= 2^28 */
    double dx = (double)x;
    double dn = dx * ro_f64(kSinRo.rpi);
    int n = (0.0 <= dn) ? (int)(dn + 0.5) : (int)(dn - 0.5);   /* trunc.w.d */
    dn = (double)n;
    dx = dx - dn * ro_f64(kSinRo.pihi);
    dx = dx - dn * ro_f64(kSinRo.pilo);
    double xsq = dx * dx;
    float r = (float)((dx * xsq) * trig_poly(&kSinRo, xsq) + dx);
    return (n & 1) ? -r : r;
}

float gc_rom_cosf(float x)   /* 0x800088F0 */
{
    u32 ix; memcpy(&ix, &x, 4);
    int xpt = (int)(((s32)ix >> 22) & 0x1FF);
    if (xpt >= 0x136) return trig_nan_or_zero(&kCosRo, x);
    float xa = (0.0f < x) ? x : -x;                     /* c.lt.s 0,x ; neg.s */
    double dx = (double)xa;
    double dn = dx * ro_f64(kCosRo.rpi) + 0.5;
    int n = (0.0 <= dn) ? (int)(dn + 0.5) : (int)(dn - 0.5);
    dn = (double)n - 0.5;
    dx = dx - dn * ro_f64(kCosRo.pihi);
    dx = dx - dn * ro_f64(kCosRo.pilo);
    double xsq = dx * dx;
    float r = (float)((dx * xsq) * trig_poly(&kCosRo, xsq) + dx);
    return (n & 1) ? -r : r;
}

/* 0x800D03DC: rotate M (col-major) about Y by d.y (0x80090E9C), then X by
 * d.x (0x80090F44), then Z by d.z (0x8009EA68). Each axis helper skips the
 * rotation when -1e-4 <= a <= 1e-4 (thresholds [0x801239D0/D4],
 * [0x801239D8/DC], [0x80123B04/B08], all +-0x38D1B717 in RDRAM) - upstream
 * had no dead-zone. sin/cos are the ROM's libultra __sinf/__cosf ports above
 * (host sinf/cosf differ in the last bit). Per-element operand order is the
 * disassembly's (s = __sinf result kept in f16, c = __cosf result in f0).
 * Bit-exact against the ROM rotators in physics/test/oracle.c. */
/* dead-zone bounds read from the mirror where each rotator reads them */
static void rot_y(float a, float* M)
{
    if (!(a < gc_rf32(0x801239D0u)) && !(gc_rf32(0x801239D4u) < a)) return;
    float s = gc_rom_sinf(a), c = gc_rom_cosf(a);
    for (int r = 0; r < 3; r++) {
        float m0 = M[0*3+r], m2 = M[2*3+r];
        M[0*3+r] = m2*s + m0*c;
        M[2*3+r] = m2*c - m0*s;
    }
}
static void rot_x(float a, float* M)
{
    if (!(a < gc_rf32(0x801239D8u)) && !(gc_rf32(0x801239DCu) < a)) return;
    float s = gc_rom_sinf(a), c = gc_rom_cosf(a);
    for (int r = 0; r < 3; r++) {
        float m1 = M[1*3+r], m2 = M[2*3+r];
        M[1*3+r] = m1*c - m2*s;
        M[2*3+r] = m1*s + m2*c;
    }
}
static void rot_z(float a, float* M)
{
    if (!(a < gc_rf32(0x80123B04u)) && !(gc_rf32(0x80123B08u) < a)) return;
    float s = gc_rom_sinf(a), c = gc_rom_cosf(a);
    for (int r = 0; r < 3; r++) {
        float m0 = M[0*3+r], m1 = M[1*3+r];
        M[0*3+r] = m0*c - m1*s;
        M[1*3+r] = m0*s + m1*c;
    }
}
void car_rotate_euler(const Vec3* d, float* M)
{
    rot_y(d->y, M); rot_x(d->x, M); rot_z(d->z, M);
}

/* 0x800A61B0(a0 = in, a1 = out, a2 = M): out[c] = in . column c, i.e.
 * out = M^T * in. Called as (velWorld, velLocal, M): body velocity is
 * re-derived from world velocity after M rotates (upstream had M * in). */
void car_vel_remap(const Vec3* vw, Vec3* vl, const float* M)
{
    vl->x = (vw->x*M[0] + vw->y*M[1]) + M[2]*vw->z;
    vl->y = (vw->x*M[3] + vw->y*M[4]) + M[5]*vw->z;
    vl->z = (vw->x*M[6] + vw->y*M[7]) + M[8]*vw->z;
}


/* ---- test seam for not-yet-decompiled callees ----
 * NULL in production (the stubs below run). physics/test/oracle.c sets it so
 * a decompiled caller (car_pre_phase, car_integrate) can be diffed against
 * the ROM with its undecompiled callees executed as original ROM code.
 * Returns nonzero if it handled the call. */
int (*gc_physics_rom_callee)(u32 romAddr, Car* car) = 0;
#define ROM_CALLEE(addr, car) \
    do { if (gc_physics_rom_callee && gc_physics_rom_callee((addr), (car))) return; } while (0)

/* ---- callees of the host-struct ports (car_pre_phase, car_integrate) ----
 * docs/067: these are the mirror hand ports (pa_*.c), reached through the
 * RDRAM mirror: the Car is written back to its mirror address (recorded by
 * physics_car_from_rdram, physics_host.c), the port runs on the mirror, and
 * the Car is reloaded. The seam (gc_physics_rom_callee, set by the legacy
 * oracle test/oracle.c and by the app bridge) still takes precedence. */
static void via_mirror(Car* c, u32 rom, void (*port)(u32))
{
    u32 m = physics_car_addr(c);
    if (!m) { GC_STUB("host Car without a mirror address: cannot run the mirror port"); (void)rom; return; }
    physics_car_to_rdram(c, m);
    port(m);
    physics_car_from_rdram(c, m);
}
void car_flag_reset(Car* c)   { ROM_CALLEE(0x800CF290u, c); via_mirror(c, 0x800CF290u, phys_flag_reset); }
void car_input_smooth(Car* c) { ROM_CALLEE(0x800E2F00u, c); via_mirror(c, 0x800E2F00u, phys_input_smooth); }
void car_pre_sub(Car* c)      { ROM_CALLEE(0x800E31D4u, c); via_mirror(c, 0x800E31D4u, phys_pre_sub); }

/* The pipeline globals the upstream code cached here (g_minRPM, the gear
 * table, the deadzones, ...) are no longer copied: every use reads the
 * RDRAM mirror at the ROM's address (docs/067). Kept for API compatibility. */
void physics_load_globals_from_rdram(void) {}
