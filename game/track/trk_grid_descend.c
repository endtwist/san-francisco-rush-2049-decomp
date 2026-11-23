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
#include "native/types.h"
#include "native/nat_track_b5.h"          /* QNode, QGRID_MAX */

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
