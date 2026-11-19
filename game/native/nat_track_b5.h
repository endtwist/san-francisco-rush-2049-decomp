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

#endif
