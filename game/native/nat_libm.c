/*
 * nat_libm.c -- libm of the boot segment (nat_lib.h): libultra's __sinf / __cosf, sqrtf, modf, modff and the two classification routines the
 * formatter calls. The sine and cosine are the ROM's (double arithmetic inside, an odd polynomial, range reduction by pi in two parts), never the
 * host libm: their results differ in the last bit.
 *
 * ROM: 0x800028A0 modf
 * ROM: 0x80002A64 modff
 */
#include "native/nat_lib.h"

/* the constants of the libultra routines */
static const u64 K_P1 = 0xBFC55554BC83656Dull, K_P2 = 0x3F8110ED3804C2A0ull, K_P3 = 0xBF29F6FFEEA56814ull,
                 K_P4 = 0x3EC5DBDF0E314BFEull, K_RPI = 0x3FD45F306DC9C883ull, K_PIHI = 0x400921FB50000000ull,
                 K_PILO = 0x3E6110B4611A6263ull;

static f64 dbits(u64 b)
{
    f64 d;

    memcpy(&d, &b, 8);
    return d;
}

static f64 poly(f64 xsq)
{
    return dbits(K_P1) + ((dbits(K_P4) * xsq + dbits(K_P3)) * xsq + dbits(K_P2)) * xsq;
}

/* the result for an argument too large to reduce: 0 for a finite one, a NaN (0x7F810000) for NaN and the infinities */
static f32 nan_or_zero(f32 x)
{
    u32 b = 0x7F810000u;
    f32 nan;

    if (x == x)
        return 0.0f;
    memcpy(&nan, &b, 4);
    return nan;
}

/* __sinf @ 0x80008730 */
float nat_sinf(float x)
{
    u32 ix;
    s32 xpt;

    memcpy(&ix, &x, 4);
    xpt = ((s32)ix >> 22) & 0x1FF;
    if (xpt < 0xFF) {
        f64 dx, xsq;

        if (xpt < 0xE6)
            return x;
        dx = x;
        xsq = dx * dx;
        return (f32)((dx * xsq) * poly(xsq) + dx);
    }
    if (xpt >= 0x136)
        return nan_or_zero(x);
    {
        f64 dx = x, dn = dx * dbits(K_RPI), xsq;
        s32 n = 0.0 <= dn ? (s32)(dn + 0.5) : (s32)(dn - 0.5);
        f32 r;

        dn = (f64)n;
        dx = dx - dn * dbits(K_PIHI);
        dx = dx - dn * dbits(K_PILO);
        xsq = dx * dx;
        r = (f32)((dx * xsq) * poly(xsq) + dx);
        return (n & 1) ? -r : r;
    }
}

/* __cosf @ 0x800088F0 */
float nat_cosf(float x)
{
    u32 ix;
    s32 xpt;
    f32 xa, r;
    f64 dx, dn, xsq;
    s32 n;

    memcpy(&ix, &x, 4);
    xpt = ((s32)ix >> 22) & 0x1FF;
    if (xpt >= 0x136)
        return nan_or_zero(x);
    xa = 0.0f < x ? x : -x;
    dx = xa;
    dn = dx * dbits(K_RPI) + 0.5;
    n = 0.0 <= dn ? (s32)(dn + 0.5) : (s32)(dn - 0.5);
    dn = (f64)n - 0.5;
    dx = dx - dn * dbits(K_PIHI);
    dx = dx - dn * dbits(K_PILO);
    xsq = dx * dx;
    r = (f32)((dx * xsq) * poly(xsq) + dx);
    return (n & 1) ? -r : r;
}

float nat_rom_sinf(float x) { return nat_sinf(x); }
float nat_rom_cosf(float x) { return nat_cosf(x); }

/* sqrtf @ 0x8000E3C0: `jr ra; sqrt.s f0, f12`, one IEEE single-precision square root. */
float nat_sqrtf(float x)
{
    return sqrtf(x);
}

/* modf @ 0x800028A0: the integer part goes to *ip, the fractional part is returned, both with the sign of the input; |input| >= 2^52 is all integer. */
f64 nat_modf(f64 input, f64 *ip)
{
    f64 ax;
    f64 t;
    f64 x = input;

    ax = x > 0.0 ? x : -x;
    if (ax >= 4503599627370496.0) {
        *ip = x;
        return 0.0;
    } else {
        t = ax + 4503599627370496.0;
        t = t - 4503599627370496.0;
        if (ax < t)
            t = t - 1.0;
        if (!(t > 0.0))
            t = -t;
    }
    if (x - t == 1.0)
        t = t + 1.0;
    if (x >= 0.0) {
        *ip = t;
        return x - t;
    } else {
        *ip = -t;
        return x + t;
    }
}

/* modff @ 0x80002A64: the single-precision modf; |input| >= 2^23 is all integer. */
f32 nat_modff(f32 input, f32 *ip)
{
    f32 ax;
    f32 t;
    f32 x = input;

    ax = x > 0.0f ? x : -x;
    if (ax >= 8388608.0f) {
        *ip = x;
        return 0.0f;
    } else {
        t = ax + 8388608.0f;
        t = t - 8388608.0f;
        if (ax < t)
            t = t - 1.0f;
        if (!(t > 0.0f))
            t = -t;
    }
    if (x - t == 1.0f)
        t = t + 1.0f;
    if (x >= 0.0f) {
        *ip = t;
        return x - t;
    } else {
        *ip = -t;
        return x + t;
    }
}

/* The ROM's __isinf and __isnan clear the exponent of an all-ones-exponent double and compare it with 0.0, so their
 * names are swapped relative to their meaning: __isinf is true for a NaN (all-ones exponent, non-zero mantissa), __isnan for +-Inf. */
static int exponent_all_ones(f64 x, u64 *mantissa)
{
    u64 u;

    memcpy(&u, &x, 8);
    *mantissa = u & 0x000FFFFFFFFFFFFFull;
    return ((u >> 52) & 0x7FF) == 0x7FF;
}

s32 nat_dbl_is_nan(f64 x)
{
    u64 m;

    return exponent_all_ones(x, &m) ? m != 0 : 0;
}

s32 nat_dbl_is_inf(f64 x)
{
    u64 m;

    return exponent_all_ones(x, &m) ? m == 0 : 0;
}
