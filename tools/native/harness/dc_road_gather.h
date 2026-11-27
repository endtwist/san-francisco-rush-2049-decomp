/*
 * dc_road_gather.h -- harness-only gathers of the loaded road's collision grid and segment table from the recorded case's words.
 *
 * The production code reads the road block's bytes in place (physics/coll_native.c); a recorded call names the grid and the segments by
 * the original's addresses, so the entries coll_quad_find, fPathInterp and trk_road_tube gather them here (big-endian decode, by address).
 * These were nat_track_b5.h's nt_grid_count / nt_get_grid / nt_get_segs before the track headers left the address model.
 */
#ifndef DC_ROAD_GATHER_H
#define DC_ROAD_GATHER_H

#include <stdlib.h>
#include "native/nat.h"
#include "native/nat_thunk_b6.h"

/* the number of grid nodes from `base` on: the grid is followed by the polygon table (g_polys); QGRID_MAX when the words say nothing sensible */
static inline s32 dc_grid_count(u32 base)
{
    u32 end = g_polys ? nat_map_n64(g_polys) : 0;

    if (base == 0 || end <= base || (end - base) / 20u > QGRID_MAX)
        return QGRID_MAX;
    return (s32)((end - base) / 20u);
}

/* `n` grid nodes (20 bytes each) from N64 address `base` */
static inline QNode *dc_get_grid(u32 base, s32 n)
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

/* `n` road segments (132 bytes, 33 floats each) from N64 address `base` */
static inline RoadSegV *dc_get_segs(u32 base, s32 n)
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

#endif
