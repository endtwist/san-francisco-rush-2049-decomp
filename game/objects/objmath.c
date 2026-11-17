/*
 * objmath — math leaves used by the path animator.
 *
 * C versions of four ROM routines, built with single-precision semantics (no
 * fused multiply-add; trunc.w.* is truncation toward zero). The constants are
 * the ROM's own read-only data: the tables g_objmath_f32_addr/bits and
 * g_objmath_f64_addr/bits list each constant's address and bit pattern.
 * rom_sinf is a polynomial sine (double internally). rom_asin_acos is a
 * rational approximation, acos when acos_mode is 1. rom_quat_to_mat3 builds a
 * row-major 3x3 matrix from a quaternion (unit != 0 assumes length 1, else
 * scales by 2 / |q|^2, or 0 when that is not positive). rom_quat_slerp
 * reproduces the ROM's quirks: t < 0.001 gives q0 and t > 0.999 gives q1, the
 * dot product is multiplied by 0.999 before the hemisphere test and the 0.98
 * cut, below 0.98 the blend is sine weighted, otherwise a component lerp with a
 * +/-2 wrap on all four components. g_objmath_counts counts calls of each path.
 *
 * ROM: 0x80008730 (448 bytes)  rom_sinf
 * ROM: 0x8009C3F8 (452 bytes)  rom_asin_acos
 * ROM: 0x800BFBE8 (384 bytes)  rom_quat_to_mat3
 * ROM: 0x800BFD8C (852 bytes)  rom_quat_slerp
 */
#include "objects.h"
#include <math.h>

u32 g_objmath_counts[4]; /* slerp: endpoint, sin-weighted, lerp; quat_to_mat3 */
static inline f32 F(u32 bits) { return gc_f32_from_bits(bits); }
static inline f64 D(u64 bits) { f64 d; memcpy(&d, &bits, 8); return d; }

/* rodata (address -> bits); exported for the constant check in the test */
const u32 g_objmath_f32_addr[] = {
    0x80123ABCu, 0x80123AC0u, 0x80123AC4u, 0x80123AC8u, 0x80123ACCu,
    0x80123AD0u, 0x80123AD4u, 0x80123AD8u, 0x80123ADCu, 0x80123AE0u,
    0x80123AE4u, 0x80123AE8u, 0x8011F010u, 0x8011F014u, 0x8011F018u,
    0x8011F01Cu, 0x80123E78u, 0x80123E7Cu, 0x80123E80u, 0x8002D790u,
    0x8002D880u, 0 };
const u32 g_objmath_f32_bits[] = {
    0x2F7CE33Fu, 0x3FC90FDBu, 0xBF325DEEu, 0x412270BBu, 0xC21EC165u,
    0x4264D53Au, 0xC1DAF2ADu, 0xC1BE9743u, 0x4316F3E5u, 0xC3BEEE78u,
    0x43D09279u, 0xC3243602u, 0x00000000u, 0x3F490FDBu, 0x3FC90FDBu,
    0x3F490FDBu, 0x3A83126Fu, 0x3F7FBE77u, 0x3F7AE148u, 0x00000000u,
    0x7F810000u, 0 };
const u32 g_objmath_f64_addr[] = {
    0x8002D758u, 0x8002D760u, 0x8002D768u, 0x8002D770u, 0x8002D778u,
    0x8002D780u, 0x8002D788u, 0 };
const u64 g_objmath_f64_bits[] = {
    0xBFC55554BC83656Dull, 0x3F8110ED3804C2A0ull, 0xBF29F6FFEEA56814ull,
    0x3EC5DBDF0E314BFEull, 0x3FD45F306DC9C883ull, 0x400921FB50000000ull,
    0x3E6110B4611A6263ull, 0 };

/* ---------------------------------------------------------------------------
 * 0x80008730 sinf (libultra-style polynomial; double internally), 448 B.
 * -------------------------------------------------------------------------*/
f32 rom_sinf(f32 x)
{
    const f64 P1 = D(0xBFC55554BC83656Dull);   /* 0x8002D758 */
    const f64 P2 = D(0x3F8110ED3804C2A0ull);   /* 0x8002D760 */
    const f64 P3 = D(0xBF29F6FFEEA56814ull);   /* 0x8002D768 */
    const f64 P4 = D(0x3EC5DBDF0E314BFEull);   /* 0x8002D770 */
    const f64 INVPI = D(0x3FD45F306DC9C883ull);/* 0x8002D778 */
    const f64 PIHI  = D(0x400921FB50000000ull);/* 0x8002D780 */
    const f64 PILO  = D(0x3E6110B4611A6263ull);/* 0x8002D788 */
    u32 ix = gc_bits_from_f32(x);
    s32 e = ((s32)ix >> 22) & 0x1FF;
    if (e < 0xFF) {
        if (e < 0xE6) return x;
        f64 dx = x, x2 = dx * dx;
        f64 p = P1 + ((P4 * x2 + P3) * x2 + P2) * x2;
        return (f32)(dx * x2 * p + dx);
    }
    if (e < 0x136) {
        f64 dx = x;
        f64 q = dx * INVPI;
        s32 n = 0.0 <= q ? (s32)(q + 0.5) : (s32)(q - 0.5);
        f64 dn = (f64)n;
        dx = dx - dn * PIHI;
        dx = dx - dn * PILO;
        f64 x2 = dx * dx;
        f64 p = P1 + ((P4 * x2 + P3) * x2 + P2) * x2;
        f32 r = (f32)(dx * x2 * p + dx);
        return (n & 1) ? -r : r;
    }
    if (x == x) return F(0x00000000u);          /* 0x8002D790 */
    return F(0x7F810000u);                      /* 0x8002D880 (NaN) */
}

/* ---------------------------------------------------------------------------
 * 0x8009C3F8 asin/acos core (input in $f16, a0 = 1 -> acos, 0 -> asin),
 * 452 B. Called through 0x800BFD68 (acos) / 0x8009C5BC (asin) wrappers and
 * directly from slerp. Rational approximation; table at 0x8011F010.
 * -------------------------------------------------------------------------*/
f32 rom_asin_acos(f32 x, s32 acos_mode)
{
    const f32 T10[2] = { F(0x00000000u), F(0x3F490FDBu) };   /* 0x8011F010 */
    const f32 T18[2] = { F(0x3FC90FDBu), F(0x3F490FDBu) };   /* 0x8011F018 */
    f32 ax = fabsf(x), f14 = ax, z, r;
    s32 v0 = acos_mode;
    if (ax < F(0x2F7CE33Fu)) {                  /* 0x80123ABC 2.3e-10 */
        r = ax;
    } else if (1.0f <= ax) {
        r = F(0x3FC90FDBu);                     /* 0x80123AC0 pi/2 */
    } else {
        if (0.5f < ax) {
            f32 h = (0.5f - f14) + 0.5f;
            v0 = 1 - acos_mode;
            z = h * 0.5f;
            f32 s = sqrtf(z);
            f14 = s + s;
            f14 = -f14;
        } else {
            z = ax * ax;
        }
        f32 num = F(0xBF325DEEu) * z;           /* 0x80123AC4 */
        num = num + F(0x412270BBu);             /* 0x80123AC8 */
        num = num * z;
        num = num + F(0xC21EC165u);             /* 0x80123ACC */
        num = num * z;
        num = num + F(0x4264D53Au);             /* 0x80123AD0 */
        num = num * z;
        num = num + F(0xC1DAF2ADu);             /* 0x80123AD4 */
        num = num * z;
        f32 den = z + F(0xC1BE9743u);           /* 0x80123AD8 */
        den = den * z;
        den = den + F(0x4316F3E5u);             /* 0x80123ADC */
        den = den * z;
        den = den + F(0xC3BEEE78u);             /* 0x80123AE0 */
        den = den * z;
        den = den + F(0x43D09279u);             /* 0x80123AE4 */
        den = den * z;
        den = den + F(0xC3243602u);             /* 0x80123AE8 */
        f32 q = num / den;
        { f32 t = q * f14; r = t + f14; }   /* mul.s then add.s */
    }
    if (acos_mode) {
        if (x < 0.0f) { f32 c = T18[v0]; f32 t = c + r; return c + t; }
        { f32 c = T10[v0]; f32 t = c - r; return c + t; }
    }
    { f32 c = T10[v0]; f32 t = c + r; r = c + t; }
    if (x < 0.0f) r = -r;
    return r;
}

/* ---------------------------------------------------------------------------
 * 0x800BFBE8 quaternion -> 3x3 matrix (row-major, 9 floats), 384 B.
 * unit != 0: assume |q| = 1 (s = 2); else s = 2/|q|^2 (0 if |q|^2 <= 0).
 * -------------------------------------------------------------------------*/
void rom_quat_to_mat3(f32 m[9], const f32 q[4], s32 unit)
{
    f32 x = q[0], y = q[1], z = q[2], s;
    g_objmath_counts[3]++;
    if (unit == 0) {
        f32 w = q[3];
        f32 n = (x * x + y * y) + z * z;
        n = w * w + n;
        s = 0.0f < n ? 2.0f / n : 0.0f;
    } else {
        s = 2.0f;
    }
    f32 xs = x * s, ys = y * s, zs = z * s;
    f32 xx = x * xs, yy = y * ys, zz = z * zs;
    m[0] = 1.0f - (yy + zz);
    m[4] = 1.0f - (xx + zz);
    m[8] = 1.0f - (xx + yy);
    f32 a = q[0] * ys, b = q[3] * zs;
    m[1] = -(a + b);
    m[3] = -(a - b);
    a = q[1] * zs; b = q[3] * xs;
    m[5] = -(a + b);
    m[7] = -(a - b);
    a = q[0] * zs; b = q[3] * ys;
    m[2] = a - b;
    m[6] = a + b;
}

/* ---------------------------------------------------------------------------
 * 0x800BFD8C quaternion slerp, 852 B. Quirks reproduced exactly:
 *  - t < 0.001 -> q0; t > 0.999 -> q1 (thresholds 0x80123E78/7C)
 *  - the dot product is multiplied by 0.999 (the $f2 register still holds
 *    the upper threshold) before the hemisphere test and the 0.98 cut
 *  - below 0.98: sin-weighted blend; otherwise component lerp with +/-2
 *    wrap (applied to all four components).
 * -------------------------------------------------------------------------*/
void rom_quat_slerp(f32 t, const f32 q0[4], const f32 q1[4], f32 out[4])
{
    const f32 TLO = F(0x3A83126Fu), THI = F(0x3F7FBE77u), CUT = F(0x3F7AE148u);
    int i;
    if (t < TLO) { g_objmath_counts[0]++; for (i = 0; i < 4; i++) out[i] = q0[i]; return; }
    if (THI < t) { g_objmath_counts[0]++; for (i = 0; i < 4; i++) out[i] = q1[i]; return; }
    f32 dot = q0[0] * q1[0] + q0[1] * q1[1];
    dot = dot + q0[2] * q1[2];
    dot = q1[3] * q0[3] + dot;
    f32 c = dot * THI;
    if (c < 0.0f) {
        for (i = 0; i < 4; i++) out[i] = -q1[i];
        c = -c;
    } else {
        for (i = 0; i < 4; i++) out[i] = q1[i];
    }
    if (c < CUT) {
        g_objmath_counts[1]++;
        f32 th = rom_asin_acos(c, 1);
        f32 inv = 1.0f / rom_sinf(th);
        f32 a = rom_sinf((1.0f - t) * th) * inv;
        f32 b = rom_sinf(t * th) * inv;
        for (i = 0; i < 4; i++) {
            f32 u = out[i] * b;
            f32 v = q0[i] * a;
            out[i] = u + v;
        }
        return;
    }
    g_objmath_counts[2]++;
    for (i = 0; i < 4; i++) {
        f32 d = out[i] - q0[i];
        if (1.0f < d) d = d - 2.0f;
        if (d < -1.0f) d = d + 2.0f;
        f32 r = q0[i] + t * d;
        if (1.0f < r) r = r - 2.0f;
        else if (r < -1.0f) r = r + 2.0f;
        out[i] = r;
    }
}
