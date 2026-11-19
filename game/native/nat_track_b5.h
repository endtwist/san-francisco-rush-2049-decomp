/*
 * nat_track_b5.h -- typed views of the road and collision data that conversion batch B5 (round 2) reads, and the thunk gathers for
 * them. Same idea as nat_track_b6.h: the road resource (the block the header word at 0x801526DC names) is loader-owned data with no
 * typed members in the model; a converted function takes it as typed pointers and the registry thunk gathers the run from the
 * state for the recorded call (explicit big-endian decode). Game code never uses the gathers.
 */
#ifndef NAT_TRACK_B5_H
#define NAT_TRACK_B5_H
#include <stdlib.h>
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_b6.h"
#include "native/nat_args.h"

/* a node of the collision grid (20 bytes in the resource): next sibling index (-1 ends the chain), quadrant mask, rectangle
 * (upper bounds exclusive) and the four child indices */
typedef struct QNode {
    s16 next;                  /* +0 */
    u8 mask;                   /* +3 */
    s16 x0, x1, y0, y1;        /* +4 .. +10 */
    u16 child[4];              /* +12 */
} QNode;

#define QGRID_MAX 8192

/* the number of grid nodes of the loaded road: the table is followed by the polygon table, whose address word the header init stores
 * (road_tables_init); QGRID_MAX when the words say nothing sensible */
static inline s32 nt_grid_count(void)
{
    u32 base = g_grid_base;
    u32 end = g_polys ? nat_map_n64(g_polys) : 0;

    if (base == 0 || end <= base || (end - base) / 20u > QGRID_MAX)
        return QGRID_MAX;
    return (s32)((end - base) / 20u);
}

/* gather `n` grid nodes starting at N64 address `base` */
static inline QNode *nt_get_grid(u32 base, s32 n)
{
    QNode *g = (QNode *)calloc((size_t)(n > 0 ? n : 1), sizeof *g);
    s32 k, j;

    for (k = 0; k < n; k++) {
        u32 p = base + 20u * (u32)k;
        g[k].next = nt_get_s16(p);
        g[k].mask = nt_get_u8(p + 3);
        g[k].x0 = nt_get_s16(p + 4);
        g[k].x1 = nt_get_s16(p + 6);
        g[k].y0 = nt_get_s16(p + 8);
        g[k].y1 = nt_get_s16(p + 10);
        for (j = 0; j < 4; j++)
            g[k].child[j] = nt_get_u16(p + 12 + 2u * (u32)j);
    }
    return g;
}

/* one road segment (132 bytes in the resource, 33 words): origin, 3x3 basis, right vector, left and right forward vectors, the half
 * width and the length / skew / width / height coefficients */
typedef struct RoadSegV {
    f32 pos[3];                /* +0 */
    f32 uvs[9];                /* +12 */
    f32 right[3];              /* +48 */
    f32 fwdL[3];               /* +60 */
    f32 fwdR[3];               /* +72 */
    f32 half_width;            /* +84 */
    f32 len0;                  /* +88 */
    f32 skew0, skew1;          /* +92, +96 */
    f32 w_l0, w_l1;            /* +100, +104 */
    f32 w_r0, w_r1;            /* +108, +112 */
    f32 h_l, h_r;              /* +116, +120 */
    f32 pad[2];                /* +124, +128 */
} RoadSegV;

/* gather `n` segments starting at N64 address `base` */
static inline RoadSegV *nt_get_segs(u32 base, s32 n)
{
    RoadSegV *g = (RoadSegV *)calloc((size_t)(n > 0 ? n : 1), sizeof *g);
    s32 k, j;

    for (k = 0; k < n; k++) {
        u32 p = base + 132u * (u32)k;
        f32 *w = (f32 *)&g[k];
        for (j = 0; j < 33; j++)
            w[j] = nt_get_f32(p + 4u * (u32)j);
    }
    return g;
}

/* The emulated frame of a converted function that still calls a registered callee with its own locals as arguments (the callee takes N64
 * addresses): the words the callee wrote are replayed at the addresses of the original's frame, size bytes below the stack pointer the call
 * started with, and read back from there into the native local. Registry thunks only; vanishes with the callee's native signature. */
static inline u32 nt_frame_base(u32 size)
{
    return (pp_sp - size) & ~7u;
}

/* a vertex of the collision vertex table (8 bytes): three s16 with the fractional bits of the three coordinates packed in the w word
 * (x bits 10..14, y bits 5..9, z bits 0..4) */
typedef struct VertV {
    s16 x, y, z;
    u16 w;
} VertV;

static inline VertV *nt_get_verts(u32 base, s32 n)
{
    VertV *g = (VertV *)calloc((size_t)(n > 0 ? n : 1), sizeof *g);
    s32 k;

    for (k = 0; k < n; k++) {
        u32 p = base + 8u * (u32)k;
        g[k].x = nt_get_s16(p);
        g[k].y = nt_get_s16(p + 2);
        g[k].z = nt_get_s16(p + 4);
        g[k].w = nt_get_u16(p + 6);
    }
    return g;
}

/* the position of a vertex: 27 bit fixed point, 5 fractional bits */
static inline void vert_pos(const VertV *v, f32 out[3])
{
    out[0] = (f32)((v->x << 5) + ((v->w & 31744) >> 10)) * 0.03125f;
    out[1] = (f32)((v->y << 5) + ((v->w & 992) >> 5)) * 0.03125f;
    out[2] = (f32)((v->z << 5) + (v->w & 31)) * 0.03125f;
}

/* a u16 of the emulated frame or of the state, and a window of floats that the callee replay may have changed */
static inline u16 nt_ld_u16(u32 n64)
{
    return (u16)(nat_ld_u32(n64 & ~3u) >> (16 - 8 * (n64 & 2u)));
}

static inline void nt_reload_f32(f32 *p, s32 n)
{
    nat_ld_f32v(nat_map_n64(p), p, n);
}

/* The particles of a car's explosion pool (car_particle_pools[car]): four CarParticle records (the arrays car_particles_<car>, 84 bytes
 * apart in the N64 pool) and their scene-node handles, which the pool holds as handle_0..3 (handle_4 is the glow node). */
static inline CarParticle *car_particles_of(s32 car)
{
    CarParticle *const all[6] = { car_particles_0, car_particles_1, car_particles_2, car_particles_3, car_particles_4, car_particles_5 };

    return all[nat_idx(car, 6)];
}

static inline s32 *car_particle_handle(CarParticlePool *pool, s32 piece)
{
    s32 *const all[5] = { &pool->handle_0, &pool->handle_1, &pool->handle_2, &pool->handle_3, &pool->handle_4 };

    return all[nat_idx(piece, 5)];
}

/* The four tire positions of a game car record (CarData dr_tirepos, 12 bytes apart from +116): the model holds them as members of their own,
 * so this gives the three floats of tire `j` as pointers. */
static inline void car_tirepos(CarData *c, s32 j, f32 *out[3])
{
    f32 *const all[4][3] = {
        { &c->dr_tirepos_0_dr_tirepos[0], &c->dr_tirepos_0_dr_tirepos[1], &c->dr_tirepos_0_dr_tirepos[2] },
        { &c->dr_tirepos_1_x, &c->dr_tirepos_1_y, &c->dr_tirepos_1_z },
        { &c->dr_tirepos_2_x_8C, &c->dr_tirepos_2_y_90, &c->dr_tirepos_2_z_94 },
        { &c->dr_tirepos_3_x, &c->dr_tirepos_3_y, &c->dr_tirepos_3_z },
    };
    s32 k = (s32)nat_idx(j, 4);

    out[0] = all[k][0];
    out[1] = all[k][1];
    out[2] = all[k][2];
}

#endif
