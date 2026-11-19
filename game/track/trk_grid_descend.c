/*
 * trk_grid_descend — walks down the collision quadtree to the leaf under a point.
 *
 * At each 20-byte node of the grid it picks the quadrant of (x, y) relative to
 * the node's rectangle centre (bit 0: right half, bit 1: lower half) and, while
 * the node's mask has that quadrant's bit set, moves to the child (a u16 grid
 * index per quadrant). It stores the last quadrant in *out and returns the leaf
 * node, or NULL when it reaches the root again.
 *
 * The grid is a typed parameter (the registry thunk gathers it from the loaded collision data).
 *
 * ROM: 0x800AC9BC (224 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

typedef struct QNode {
    u8 mask;                   /* +3 */
    s16 x0, x1, y0, y1;        /* +4 .. +10 */
    u16 child[4];              /* +12 */
} QNode;

#define QGRID_MAX 8192

const QNode *trk_grid_descend(const QNode *grid, const QNode *n, s16 x, s16 y, s16 *out);

const QNode *trk_grid_descend(const QNode *grid, const QNode *n, s16 x, s16 y, s16 *out)
{
    s16 q;

    for (;;) {
        q = 1;
        if (x < (n->x0 + n->x1) / 2)
            q = 0;
        if (y < (n->y0 + n->y1) / 2)
            q = (s16)(q + 2);
        if (!(n->mask & (1 << (q & 31))))
            break;
        n = &grid[nat_idx(n->child[q & 3], QGRID_MAX)];
        if (n == grid)
            return NULL;
    }
    *out = q;
    return n;
}

PPRet pp_thunk_trk_grid_descend(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        QNode *grid = (QNode *)calloc(QGRID_MAX, sizeof *grid);
        s16 q = nt_get_s16(a[3].v.i);
        u32 base = g_grid_base != 0 ? g_grid_base : a[0].v.i;     /* the original reads the grid root only when it steps to a child; a call that does not leaves the word out of the case */
        s32 k, j;
        const QNode *res;

        for (k = 0; k < QGRID_MAX; k++) {
            u32 p = base + 20u * (u32)k;
            grid[k].mask = nt_get_u8(p + 3);
            grid[k].x0 = nt_get_s16(p + 4);
            grid[k].x1 = nt_get_s16(p + 6);
            grid[k].y0 = nt_get_s16(p + 8);
            grid[k].y1 = nt_get_s16(p + 10);
            for (j = 0; j < 4; j++)
                grid[k].child[j] = nt_get_u16(p + 12 + 2u * (u32)j);
        }
        res = trk_grid_descend(grid, &grid[(a[0].v.i - base) / 20u], (s16)a[1].v.i, (s16)a[2].v.i, &q);
        r.i = res ? base + 20u * (u32)(res - grid) : 0;
        if (res)
            nt_put_s16(a[3].v.i, q);
        free(grid);
    }
    return r;
}
const PPPortInfo pp_info_trk_grid_descend = { "trk_grid_descend", 0x800AC9BCu, "iiii", 'i', 32, pp_thunk_trk_grid_descend, 'g' };
