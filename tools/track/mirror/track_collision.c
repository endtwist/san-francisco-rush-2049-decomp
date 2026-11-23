/*
 * track_collision — the per-wheel road and ground query used by the car physics.
 *
 * For a wheel contact point it finds the collision polygon underneath through
 * the quadtree of grid nodes (trk_grid_find, trk_grid_descend), decodes the
 * polygon's run-length vertex and polygon lists (trk_polylist_decode,
 * trk_vidx_decode), tests the point against each polygon (trk_poly_test, with
 * trk_edge_near and trk_poly_mat), smooths the result over the road segments
 * (trk_road_smooth, trk_road_tube) and returns the ground point, surface code
 * and ground frame for the wheel (trk_wheel_ground). Vertices are stored as an
 * s16 with a 5-bit fraction per axis in 1/32 units. Every float operation keeps
 * the order of the MIPS single-precision code, so build with -ffp-contract=off.
 * The small helpers are matrix times vector, vector blend and the segment local
 * frame and its two axis rotations.
 *
 * ROM: 0x800A61B0  trk_mat_mul_vec
 * ROM: 0x800AC9BC  trk_grid_descend
 * ROM: 0x800ACA9C  trk_grid_find
 * ROM: 0x800ADCE0  trk_polylist_decode
 * ROM: 0x800AD5D0  trk_vidx_decode
 * ROM: 0x800AD650  trk_poly_mat
 * ROM: 0x800AD4C8  trk_edge_near
 * ROM: 0x800C3AD0  trk_poly_test
 * ROM: 0x800ACBC4  trk_lerp3
 * ROM: 0x800ACB74  trk_seg_local
 * ROM: 0x800ACFF8  trk_rot12
 * ROM: 0x800AD090  trk_rot01
 * ROM: 0x800ACC18  trk_road_smooth
 * ROM: 0x800AD128  trk_road_tube
 * ROM: 0x800C6AA0  trk_wheel_ground
 */
#include "track_collision.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* ---- small helpers ------------------------------------------------------ */

static void load_mat(f32 m[9], u32 va) { for (int k = 0; k < 9; k++) m[k] = trk_rf(va + 4 * k); }
static void load_v3(f32 v[3], u32 va) { for (int k = 0; k < 3; k++) v[k] = trk_rf(va + 4 * k); }

/* vertex decode used inline throughout 0x800C3AD0:
 *   coord = (s16 * 32 + 5-bit fraction) * (1/32) */
static void vert(u32 idx, f32 v[3])
{
    const f32 k = 0.03125f;                    /* lui 0x3D00 */
    u32 a = trk_r32(TRK_G_VERTS) + idx * 8;
    u16 w = trk_r16(a + 6);
    v[0] = (f32)(trk_rs16(a + 0) * 32 + ((w & 0x7C00) >> 10)) * k;
    v[1] = (f32)(trk_rs16(a + 2) * 32 + ((w & 0x03E0) >> 5)) * k;
    v[2] = (f32)(trk_rs16(a + 4) * 32 + (w & 0x001F)) * k;
}

/* ---- 0x800A61B0 ---------------------------------------------------------- */
void trk_mat_mul_vec(const f32 v[3], f32 out[3], const f32 m[9])
{
    f32 r0 = (v[0] * m[0] + v[1] * m[1]) + m[2] * v[2];
    f32 r1 = (v[0] * m[3] + v[1] * m[4]) + m[5] * v[2];
    f32 r2 = (v[0] * m[6] + v[1] * m[7]) + m[8] * v[2];
    out[0] = r0; out[1] = r1; out[2] = r2;
}

/* ---- 0x800AC9BC ---------------------------------------------------------- */
u32 trk_grid_descend(u32 node, s16 x, s16 z, s16 *quadrant)
{
    u32 base = trk_r32(TRK_G_GRID_BASE);
    for (;;) {
        s32 sx = trk_rs16(node + 4) + trk_rs16(node + 6);
        if (sx < 0) sx += 1;
        s32 sz = trk_rs16(node + 8) + trk_rs16(node + 10);
        if (sz < 0) sz += 1;
        s16 q = 1;
        if (x < (sx >> 1)) q = 0;
        if (z < (sz >> 1)) q = (s16)(q + 2);
        if (trk_r8(node + 3) & (1u << q)) {
            node = base + (u32)trk_r16(node + 0xC + q * 2) * TRK_NODE_SIZE;
            if (node == base) return 0;
            continue;
        }
        *quadrant = q;
        return node;
    }
}

/* ---- 0x800ACA9C ---------------------------------------------------------- */
u32 trk_grid_find(u32 node, s16 x, s16 z, s16 *quadrant)
{
    u32 base;
    if (node == 0) node = trk_r32(TRK_G_GRID_BASE);
    base = trk_r32(TRK_G_GRID_BASE);
    for (;;) {
        int outside = x >= trk_rs16(node + 6);
        if (!outside) outside = x < trk_rs16(node + 4);
        if (!outside) outside = z >= trk_rs16(node + 10);
        if (!outside) outside = z < trk_rs16(node + 8);
        if (!outside) return trk_grid_descend(node, x, z, quadrant);
        s16 parent = trk_rs16(node + 0);
        if (parent == -1) return 0;
        node = base + (u32)parent * TRK_NODE_SIZE;
    }
}

/* ---- 0x800ADCE0 ---------------------------------------------------------- */
void trk_polylist_decode(u32 src, s32 n, u16 *dst, u16 hint)
{
    u16 *back = dst + n - 1;
    if (n <= 0) return;
    do {
            u32 v = ((u32)trk_r8(src) << 8) + trk_r8(src + 1);
            src += 2;
            s32 cnt = (s32)(v >> 13);
            u32 idx = v & 0x1FFF;
            n -= cnt;
            n -= 1;
            do {
                if (idx == hint) *dst++ = (u16)idx;
                else *back-- = (u16)idx;
                idx++;
            } while (--cnt >= 0);
        } while (n > 0);
    }

    /* ---- 0x800AD5D0 ---------------------------------------------------------- */
    u16 trk_vidx_decode(u32 p, s32 n, u16 *out)
    {
        if (n > 0) {
            do {
                u32 v = ((u32)trk_r8(p) << 8) + trk_r8(p + 1);
                p += 2;
                s32 run = 0;
                if (n >= 2) {
                    u8 b = trk_r8(p);
                    if (b >= 0xE0) { run = b & 0x1F; p += 1; }
                }
                n -= run;
                n -= 1;
                do { *out++ = (u16)v; v++; } while (--run >= 0);
            } while (n > 0);
        }
        return (u16)(((u32)trk_r8(p) << 8) + trk_r8(p + 1));
    }

    /* ---- 0x800AD650 ---------------------------------------------------------- */
    void trk_poly_mat(f32 out[9], u32 src)
    {
        const f32 k = 6.1035156e-05f;              /* lui 0x3880 = 2^-14 */
        for (int i = 0; i < 9; i++) out[i] = (f32)trk_rs16(src + 2 * i) * k;
    }

    /* ---- 0x800AD4C8 (float tolerance arrives in f18 in the ROM): the emulated-memory copy, named trk_edge_near_mem so that
     * the native port game/race/trk_edge_near.c can carry the registry name ------------- */
    s32 trk_edge_near_mem(const f32 e[3], const f32 p[3], f32 tmp[3], f32 tol)
    {
        f32 ex = e[0], ez = e[2];
        f32 len2 = ez * ez + ex * ex;
        f32 t = (ez * p[2] + p[0] * ex) / len2;
        if (t < 0.0f) {
            tmp[1] = 0.0f;
            tmp[0] = trk_rf(TRK_C_IDENTITY + 0x24) - p[0];
            tmp[2] = trk_rf(TRK_C_IDENTITY + 0x2C) - p[2];
        } else if (1.0f < t) {
            tmp[1] = 0.0f;
            tmp[0] = ex - p[0];
            tmp[2] = e[2] - p[2];
        } else {
            tmp[1] = 0.0f;
            tmp[0] = ex * t - p[0];
            tmp[2] = e[2] * t - p[2];
        }
        f32 d2 = tmp[2] * tmp[2] + tmp[0] * tmp[0];
        return tol <= d2 ? 0 : 1;
    }

    /* ---- 0x800C3AD0 ----------------------------------------------------------
     * ROM register contract (caller-owned s-regs): s4=poly s5=seg_out s7=lmat
     * s0=lout s2=pt s6=prev fp=best f20=min_h. Clobbers caller s1/s3/s5 (both
     * ROM callers reload them). Vertex 0 is world-space; vertices 1..n-1 are
     * stored in the polygon's local plane frame (y = 0) relative to vertex 0. */
    s32 trk_poly_test(u32 poly, u16 *seg_out, f32 lmat[9], f32 lout[3],
                      const f32 pt[3], const f32 *prev, f32 *best, f32 min_h)
    {
        u16 idx[16];
        f32 v[3], d[3], tmp[3];
        s32 n = trk_r16(poly + 2) & 0xF;
        s32 res = 1;

        *seg_out = trk_vidx_decode(trk_r32(TRK_G_VIDX) + trk_r16(poly + 0x16), n, idx);
        trk_poly_mat(lmat, poly + 4);
        vert(idx[0], v);
        d[0] = pt[0] - v[0]; d[1] = pt[1] - v[1]; d[2] = pt[2] - v[2];
        trk_mat_mul_vec(d, lout, lmat);
        if (lout[1] <= min_h) return 0;
        if (*best < lout[1]) return 0;

        /* the edges in order (v[n-1] -> v0, v0 -> v1, then v[k-1] -> v[k]); the first one the point lies outside decides, the rest are skipped */
        do {
        vert(idx[n - 1], v);
        {
            f32 f0 = (v[2] - lout[2]) * v[0] - v[2] * (v[0] - lout[0]);
            if (f0 < 0.0f) {
                if (!trk_edge_near_mem(v, lout, tmp, trk_rf(0x80123F70))) return 0;
                res = -1;
                break;
            }
        }
        /* edge v0 -> v1 */
        vert(idx[1], v);
        {
            f32 f0 = lout[2] * v[0] - v[2] * lout[0];
            if (f0 < 0.0f) {
                if (!trk_edge_near_mem(v, lout, tmp, trk_rf(0x80123F74))) return 0;
                res = -1;
                break;
            }
        }
        /* edges v[k-1] -> v[k], k = 2..n-1 */
        for (s32 k = 2; k < n; k++) {
            f32 px = v[0], pz = v[2];
            f32 e[3], q[3];
            vert(idx[k], v);
            e[0] = v[0] - px; e[1] = 0.0f; e[2] = v[2] - pz;
            q[0] = lout[0] - px; q[1] = 0.0f; q[2] = lout[2] - pz;
            f32 f0 = q[2] * e[0] - e[2] * q[0];
            if (f0 < 0.0f) {
                if (!trk_edge_near_mem(e, q, tmp, trk_rf(0x80123F78))) return 0;
                res = -1;
                break;
            }
        }
    } while (0);
    *best = lout[1];
    if (prev == NULL) return res;
    {
        s32 type = trk_r16(poly) & 0xF;
        if (type != 5 && type != 6) return res;
        f32 l2[3];
        vert(idx[0], v);
        d[0] = prev[0] - v[0]; d[1] = prev[1] - v[1]; d[2] = prev[2] - v[2];
        trk_mat_mul_vec(d, l2, lmat);
        if (l2[1] <= *best) return 0;
        if (l2[1] < trk_rf(0x80123F7C)) return 0;
        return res;
    }
}

/* ---- 0x800ACBC4 / 0x800ACB74 / 0x800ACFF8 / 0x800AD090 ------------------ */
void trk_lerp3(const f32 a[3], const f32 b[3], f32 u, f32 out[3])
{
    f32 iu = 1.0f - u;
    for (int k = 0; k < 3; k++) out[k] = b[k] * u + a[k] * iu;
}

void trk_seg_local(const f32 origin[3], f32 out[3], const f32 m[9], const f32 p[3])
{
    f32 d[3] = { p[0] - origin[0], p[1] - origin[1], p[2] - origin[2] };
    trk_mat_mul_vec(d, out, m);
}

void trk_rot12(f32 m[9], f32 s, f32 c)
{
    f32 a, b;
    a = m[3]; b = m[6]; m[3] = a * c - b * s; m[6] = a * s + b * c;
    a = m[4]; b = m[7]; m[4] = a * c - b * s; m[7] = a * s + b * c;
    a = m[5]; b = m[8]; m[5] = a * c - b * s; m[8] = a * s + b * c;
}

void trk_rot01(f32 m[9], f32 s, f32 c)
{
    f32 a, b;
    a = m[0]; b = m[3]; m[0] = a * c - b * s; m[3] = a * s + b * c;
    a = m[1]; b = m[4]; m[1] = a * c - b * s; m[4] = a * s + b * c;
    a = m[2]; b = m[5]; m[2] = a * c - b * s; m[5] = a * s + b * c;
}

/* segment helpers: road segment record (0x84 bytes)
 *   +0x00 Vec3 origin   +0x0C f32[9] frame   +0x30 Vec3 lateral axis
 *   +0x3C/+0x48 Vec3 edge normals (left/right)   +0x54 width  +0x58 length
 *   +0x5C/+0x60 lateral shear  +0x64..+0x70 side taper  +0x74/+0x78 crown
 * (field roles inferred from use in 0x800ACC18/0x800AD128; values from ROM) */
static u32 seg_addr(u16 seg, u32 *next)
{
    u32 base = trk_r32(TRK_G_SEGS);
    u16 count = trk_r16(trk_r32(TRK_G_SEGCOUNT_P));
    u32 nx = seg + 1 < count ? (u32)seg + 1 : 0;
    *next = base + nx * TRK_SEG_SIZE;
    return base + (u32)seg * TRK_SEG_SIZE;
}

/* ---- 0x800ACC18 ---------------------------------------------------------- */
void trk_road_smooth(u32 poly, u16 seg, const f32 pt[3], f32 out[3], f32 mat[9])
{
    (void)poly;
    u32 s1;
    u32 s0 = seg_addr(seg, &s1);
    f32 o0[3], m0[9], L[3];
    load_v3(o0, s0);
    load_mat(m0, s0 + 0xC);
    trk_seg_local(o0, L, m0, pt);

    f32 sh = trk_rf(s0 + 0x5C);
    f32 len = L[0] * (trk_rf(s0 + 0x60) - sh) + trk_rf(s0 + 0x58);
    f32 t = (L[2] - L[0] * sh) / len;
    f32 u;
    if (0.0f < L[0]) u = (L[0] / (L[2] * trk_rf(s0 + 0x70) + trk_rf(s0 + 0x6C))) * 0.5f + 0.5f;
    else             u = (L[0] / (L[2] * trk_rf(s0 + 0x68) + trk_rf(s0 + 0x64))) * -0.5f + 0.5f;

    f32 a0[3], b0[3], a1[3], b1[3], A[3], B[3], N1[3], N2[3], C[3];
    load_v3(a0, s0 + 0x3C); load_v3(b0, s0 + 0x48);
    load_v3(a1, s1 + 0x3C); load_v3(b1, s1 + 0x48);
    trk_lerp3(a0, b0, u, A);
    trk_lerp3(a1, b1, u, B);
    trk_lerp3(A, B, t, N1);
    load_v3(a0, s0 + 0x30); load_v3(a1, s1 + 0x30);
    trk_lerp3(a0, a1, t, N2);
    C[0] = N1[1] * N2[2] - N2[1] * N1[2];
    C[1] = N1[2] * N2[0] - N2[2] * N1[0];
    C[2] = N1[0] * N2[1] - N2[0] * N1[1];
    for (int k = 0; k < 3; k++) { mat[k] = N2[k]; mat[3 + k] = C[k]; mat[6 + k] = N1[k]; }

    f32 hu = u - 0.5f, P0[3], P1[3], P[3];
    for (int k = 0; k < 3; k++) {
        P0[k] = trk_rf(s0 + 0x30 + 4 * k) * (hu * trk_rf(s0 + 0x54)) + trk_rf(s0 + 4 * k);
        P1[k] = trk_rf(s1 + 0x30 + 4 * k) * (hu * trk_rf(s1 + 0x54)) + trk_rf(s1 + 4 * k);
    }
    trk_lerp3(P0, P1, t, P);

    f32 c00 = trk_rf(s0 + 0x74), c10 = trk_rf(s1 + 0x74);
    f32 h0 = c00 + (trk_rf(s0 + 0x78) - c00) * u;
    f32 h1 = c10 + (trk_rf(s1 + 0x78) - c10) * u;
    f32 t2 = t * t, nh1 = -h1;
    f32 bump = (((t * t2) * (h0 + nh1) - t2 * ((h0 + h0) + nh1)) + t * h0) * len;
    for (int k = 0; k < 3; k++) P[k] = P[k] - bump * mat[3 + k];
    trk_seg_local(P, out, mat, pt);
}

/* ---- 0x800AD128 ---------------------------------------------------------- */
void trk_road_tube(u32 poly, u16 seg, const f32 pt[3], f32 out[3], f32 mat[9], f32 limit)
{
    (void)poly;
    u32 v1;
    u32 s0 = seg_addr(seg, &v1);
    f32 o0[3], L[3];
    load_mat(mat, s0 + 0xC);                   /* 0x8008D6B0 copy */
    load_v3(o0, s0);
    trk_seg_local(o0, L, mat, pt);

    f32 l60 = trk_rf(s0 + 0x60);
    f32 cl = L[2];
    if (L[2] < 0.0f) cl = 0.0f;
    else if (l60 < L[2]) cl = l60;
    f32 t = cl / l60;
    f32 r0 = trk_rf(s0 + 0x58), w0 = trk_rf(s0 + 0x54);
    f32 r = r0 + (trk_rf(v1 + 0x58) - r0) * t;
    f32 w = w0 + (trk_rf(v1 + 0x54) - w0) * t;
    f32 x = L[0] + trk_rf(s0 + 0x5C);
    f32 y;
    w = (w - r) - 2.5f;
    if (mat[4] < 0.0f) {
        trk_rot01(mat, 0.0f, -1.0f);
        y = (w - L[1]) + 5.0f;
        x = -x;
    } else {
        y = L[1] - w;
    }
    if (x < -r) x = x + r;
    else if (r < x) x = x - r;
    else {
        if (0.0f < y) { out[1] = w - y; trk_rot01(mat, 0.0f, -1.0f); }
        else out[1] = w + y;
        return;
    }
    f32 d = sqrtf(x * x + y * y);
    if (d < trk_rf(0x80123BFC)) { out[1] = out[1] + w; return; }
    out[1] = w - d;
    if (!(out[1] < limit)) return;

    f32 r1 = trk_rf(v1 + 0x58);
    f32 dr = r1 - r0;
    f32 q = ((trk_rf(v1 + 0x54) - r1) - w0) + r0;
    f32 aq = fabsf(q), e = 0.0f;
    if (1.0f < aq) {
        e = sqrtf(q * q + l60 * l60);
        trk_rot12(mat, -q / e, l60 / e);
    }
    trk_rot01(mat, -x / d, -y / d);
    if (1.0f < fabsf(dr)) {
        f32 k = (fabsf(x) * dr) / d;
        f32 e2 = sqrtf(k * k + l60 * l60);
        trk_rot12(mat, -k / e2, l60 / e2);
    }
    if (1.0f < aq) trk_rot12(mat, q / e, l60 / e);
}

/* ---- 0x800C6AA0 ---------------------------------------------------------- */
static f32 floor_trunc(f32 v)       /* the ROM's inline floor via trunc.w.s */
{
    if (v < 0.0f) {
        f32 tv = (f32)(s32)v;
        if (tv != v) return v - 1.0f;
    }
    return v;
}

static void wheel_no_ground(u32 car, const f32 pt[3], f32 out[3], s32 *surf, f32 mat[9], s32 wheel)
{
    *surf = 0;
    trk_w16(car + CAR_SURF_HI + wheel * 2, 0);
    trk_w16(car + CAR_SURF_BANK + wheel * 2, 0);
    trk_w16(car + CAR_SURF_ATTR + wheel * 2, 0);
    out[0] = pt[0];
    out[1] = pt[1] - -200.0f;                  /* lui 0xC348 */
    out[2] = pt[2];
    load_mat(mat, TRK_C_IDENTITY);
}

void trk_wheel_ground(u32 car, const f32 pt[3], f32 out[3], s32 *surf, f32 mat[9], s32 wheel)
{
    s16 quad = 0;
    s32 ix = (s32)floor_trunc(pt[0]);
    s32 iz = (s32)floor_trunc(pt[2]);
    u32 cell = trk_grid_find(trk_r32(car + CAR_GRID_CACHE + wheel * 4), (s16)ix, (s16)iz, &quad);
    if (!cell) { wheel_no_ground(car, pt, out, surf, mat, wheel); return; }
    trk_w32(car + CAR_GRID_CACHE + wheel * 4, cell);

    u32 off = trk_r16(cell + 0xC + quad * 2);
    if (trk_r8(cell + 3) & (0x10u << quad)) off |= 0x10000;
    if (off == 0) { wheel_no_ground(car, pt, out, surf, mat, wheel); return; }

    u32 lst = trk_r32(TRK_G_POLYLISTS) + off;
    s32 n = trk_r8(lst);
    u16 list[256];
    trk_polylist_decode(lst + 1, n, list, trk_r16(car + CAR_LAST_POLY + wheel * 2));

    f32 best = 250.0f;                         /* lui 0x437A */
    u32 best_poly = 0;
    u16 best_seg = 0;
    u32 polys = trk_r32(TRK_G_POLYS);
    for (s32 j = 0; j < n; j++) {
        u32 poly = polys + (u32)list[j] * TRK_POLY_SIZE;
        s32 type = trk_r16(poly) & 0xF;
        if (type == 5 || type == 6 || type == 15) continue;
        f32 cand = best, lmat[9], lout[3];
        u16 seg = 0;
        s32 r = trk_poly_test(poly, &seg, lmat, lout, pt, NULL, &cand, -5.0f);
        if (r == 0) continue;
        if (!(-5.0f < cand)) continue;
        if (!(cand < best)) continue;
        best_poly = poly;
        best_seg = seg;
        out[0] = lout[0]; out[1] = lout[1]; out[2] = lout[2];
        best = cand;
        memcpy(mat, lmat, sizeof lmat);        /* 0x8008D6B0 */
        trk_w16(car + CAR_LAST_POLY + wheel * 2, list[j]);
    }
    if (best == 250.0f) { wheel_no_ground(car, pt, out, surf, mat, wheel); return; }

    if (out[1] < 1.0f && (trk_r16(best_poly + 2) & 0x30))
        trk_w32(car + CAR_SURF_POLY, best_poly);
    u16 flags = trk_r16(best_poly);
    if (flags & 0x2000) {
        trk_road_tube(best_poly, best_seg, pt, out, mat, 250.0f);
        if (out[1] < -5.0f) { wheel_no_ground(car, pt, out, surf, mat, wheel); return; }
        flags = trk_r16(best_poly);
    } else if (flags & 0x1000) {
        trk_road_smooth(best_poly, best_seg, pt, out, mat);
        flags = trk_r16(best_poly);
    }
    *surf = flags & 0xF;
    trk_w16(car + CAR_SURF_HI + wheel * 2, (u16)((flags & 0xF0) >> 4));
    {
        s16 bank = (s16)((flags & 0xF00) >> 8);
        if (flags & 0x8000) bank = (s16)-bank;
        trk_w16(car + CAR_SURF_BANK + wheel * 2, (u16)bank);
    }
    {
        u16 attr = trk_r16(best_poly + 2);
        trk_w16(car + CAR_SURF_ATTR + wheel * 2, (attr & 0x30) ? (u16)(attr & 0x7FF) : attr);
    }
    if ((*surf == 3 || *surf == 4 || *surf == 7) && out[1] < 0.25f) {
        /* STUB: special-surface side effects at 0x800C6F20..0x800C7018 —
         * gated on race slot table 0x80152818 (+0x358/+0x359), car+0x6C4 == -1,
         * game mode [0x8014A110]; calls ovl 0x803914B4, 0x800C54F0 (car reset /
         * splash) and sound 0x80092360(0x15,..). Not decompiled yet. */
        static int warned;
        if (!warned) { warned = 1; fprintf(stderr, "STUB: track wheel special surface %d (0x800C6F20) not decompiled\n", *surf); }
    }
}
