/* track_collision.h — Rush 2049 per-wheel road/ground query (decompiled).
 *
 * The ground/surface system the car physics uses each frame, decompiled 1:1
 * from main-segment code (RAM image /tmp/m64ctl/rdram_race2_true.bin, which is
 * byte-identical to the inflated main module). See docs/044.
 *
 * NOTE: 0x8009DC50 (named "track_collision" in symbol_addrs.us.txt) is NOT
 * this — it is a scene-node flag walk; see track_render.h. The real ground
 * query is reached from car physics phase A (0x800CF06C) -> 0x800C6AA0.
 *
 * Data (all pointers read from RDRAM globals, set per track at load):
 *   [0x80124EEC] grid node table   (0x14-byte quadtree nodes)
 *   [0x80152460] poly-list bytes    (per-leaf run-length poly index lists)
 *   [0x801497F8] collision polys   (24 bytes: flags, nverts, s16 3x3 mat, vidx off)
 *   [0x80152568] vertex-index bytes (run-length vertex index lists)
 *   [0x8015201C] vertices          (8 bytes: s16 x,y,z + 5:5:5 fractions, 1/32 ft)
 *   [0x80152034] road segments     (0x84 bytes), count u16 at [[0x801526F0]]
 */
#ifndef TRACK_COLLISION_H
#define TRACK_COLLISION_H

#include "track_mem.h"

/* RDRAM globals (addresses of pointers) */
#define TRK_G_GRID_BASE   0x80124EEC
#define TRK_G_POLYLISTS   0x80152460
#define TRK_G_POLYS       0x801497F8
#define TRK_G_VIDX        0x80152568
#define TRK_G_VERTS       0x8015201C
#define TRK_G_SEGS        0x80152034
#define TRK_G_SEGCOUNT_P  0x801526F0
#define TRK_C_IDENTITY    0x8011418C   /* identity 3x3 then a zero Vec3 (ROM rodata) */

#define TRK_POLY_SIZE 24
#define TRK_SEG_SIZE  0x84
#define TRK_NODE_SIZE 0x14

/* car struct offsets written/read by the wheel query (car stride 0x808) */
#define CAR_CONTACTS_W1  0x244  /* Vec3[4] wheel contact points (input)       */
#define CAR_WHEEL_MAT    0x310  /* f32[4][9] ground frame per wheel (output)  */
#define CAR_GRID_CACHE   0x3A0  /* u32[4] last grid leaf per wheel            */
#define CAR_LAST_POLY    0x5A0  /* u16[4] last hit poly index per wheel       */
#define CAR_SURF_HI      0x61C  /* s16[4] poly flags bits 4..7                */
#define CAR_SURF_BANK    0x624  /* s16[4] poly flags bits 8..11 (signed 0x8000) */
#define CAR_SURF_ATTR    0x62C  /* u16[4] poly word +2 (masked 0x7FF if &0x30) */
#define CAR_SURF_POLY    0x648  /* u32   poly ptr if wheel low and attr&0x30   */

/* 0x800A61B0: out = M * v (row-major 3x3) */
void trk_mat_mul_vec(const f32 v[3], f32 out[3], const f32 m[9]);
/* 0x800ACA9C: find grid leaf containing (x,z) starting from node (0 = root) */
u32  trk_grid_find(u32 node, s16 x, s16 z, s16 *quadrant);
/* 0x800AC9BC: descend from node to leaf */
u32  trk_grid_descend(u32 node, s16 x, s16 z, s16 *quadrant);
/* 0x800ADCE0: decode run-length poly-index list; hint index goes first */
void trk_polylist_decode(u32 src, s32 n, u16 *dst, u16 hint);
/* 0x800AD5D0: decode vertex-index list; returns trailing u16 (road segment) */
u16  trk_vidx_decode(u32 src, s32 n, u16 *dst);
/* 0x800AD650: poly s16 matrix * 2^-14 */
void trk_poly_mat(f32 out[9], u32 src);
/* 0x800AD4C8: is local point within sqrt(tol) of edge segment 0->e (xz) */
s32  trk_edge_near(const f32 e[3], const f32 p[3], f32 tmp[3], f32 tol);
/* 0x800C3AD0: point-over-polygon test (non-ABI in ROM: uses caller s-regs).
 * prev == NULL for the wheel path. Returns 0, 1 (inside) or -1 (on edge). */
s32  trk_poly_test(u32 poly, u16 *seg_out, f32 lmat[9], f32 lout[3],
                   const f32 pt[3], const f32 *prev, f32 *best, f32 min_h);
/* 0x800ACBC4: out = b*u + a*(1-u) */
void trk_lerp3(const f32 a[3], const f32 b[3], f32 u, f32 out[3]);
/* 0x800ACB74: out = M * (p - origin) (origin passed in t0 in ROM) */
void trk_seg_local(const f32 origin[3], f32 out[3], const f32 m[9], const f32 p[3]);
/* 0x800ACFF8 / 0x800AD090: rotate matrix rows (1,2) / (0,1) by (s,c) */
void trk_rot12(f32 m[9], f32 s, f32 c);
void trk_rot01(f32 m[9], f32 s, f32 c);
/* 0x800ACC18: smooth road surface (poly flag 0x1000) */
void trk_road_smooth(u32 poly, u16 seg, const f32 pt[3], f32 out[3], f32 mat[9]);
/* 0x800AD128: tube/half-pipe surface (poly flag 0x2000) */
void trk_road_tube(u32 poly, u16 seg, const f32 pt[3], f32 out[3], f32 mat[9], f32 limit);

/* 0x800C6AA0: per-wheel ground query. car = car struct virtual address.
 * Writes out (wheel position in ground frame; out[1] = height above ground),
 * *surf (poly flags & 0xF), mat (ground frame), and the car surface fields.
 * Special surface side-effects (types 3/4/7) are STUBBED (see .c). */
void trk_wheel_ground(u32 car, const f32 pt[3], f32 out[3], s32 *surf,
                      f32 mat[9], s32 wheel);

#endif
