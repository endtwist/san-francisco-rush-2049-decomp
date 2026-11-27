/*
 * trig_ref -- test reference: the libultra __sinf (0x80008730) and __cosf (0x800088F0) as the ROM computes them.
 *
 * Double-precision range reduction and an odd polynomial, operation order as in the ROM code; the constants are read from the RDRAM
 * mirror at the addresses the ROM's ldc1/lwc1 use, so nothing of the ROM's data is compiled in. This is the independent reference
 * that tools/native/platform_test.c holds nat_rom_sinf / nat_rom_cosf (game/native/nat_host.c) against; the game does not link it.
 *
 * ROM: 0x80008730 (448 bytes)  __sinf
 * ROM: 0x800088F0 (448 bytes)  __cosf
 */
#include "core.h"
#include <math.h>
#include <string.h>
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */

/* ---- libultra __sinf 0x80008730 / __cosf 0x800088F0, 1:1 from the ROM ----
 * Double-precision range reduction + odd polynomial. Constants are the ROM's
 * own doubles (read from RDRAM: P[1..4] at 0x8002D758.. (sin) and
 * 0x8002D7A8.. (cos, same values), 1/pi 0x8002D778, pi_hi 0x8002D780,
 * pi_lo 0x8002D788). Operation order follows the ROM code. */
/* No ROM constant is compiled in. Each function reads its own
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
    int xpt = ((s32)ix >> 22) & 0x1FF;
    if (xpt < 0xFF) {
        if (xpt < 0xE6) return x;                       /* tiny: sin x = x */
        double dx = x, xsq = dx * dx;
        return (float)((dx * xsq) * trig_poly(&kSinRo, xsq) + dx);
    }
    if (xpt >= 0x136) return trig_nan_or_zero(&kSinRo, x);   /* |x| >= 2^28 */
    double dx = x;
    double dn = dx * ro_f64(kSinRo.rpi);
    int n = 0.0 <= dn ? (int)(dn + 0.5) : (int)(dn - 0.5);   /* trunc.w.d */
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
    int xpt = ((s32)ix >> 22) & 0x1FF;
    if (xpt >= 0x136) return trig_nan_or_zero(&kCosRo, x);
    float xa = 0.0f < x ? x : -x;                     /* c.lt.s 0,x ; neg.s */
    double dx = xa;
    double dn = dx * ro_f64(kCosRo.rpi) + 0.5;
    int n = 0.0 <= dn ? (int)(dn + 0.5) : (int)(dn - 0.5);
    dn = (double)n - 0.5;
    dx = dx - dn * ro_f64(kCosRo.pihi);
    dx = dx - dn * ro_f64(kCosRo.pilo);
    double xsq = dx * dx;
    float r = (float)((dx * xsq) * trig_poly(&kCosRo, xsq) + dx);
    return (n & 1) ? -r : r;
}
