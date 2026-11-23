/*
 * coll_quad_find — finds the collision grid cell that contains a point.
 *
 * Starts at node n (0 means the root, the first node of the grid table whose
 * base the word g_grid_base holds) and follows the sibling links (-1 ends the
 * chain) until the point (x, y) lies inside the node's rectangle (the upper
 * bounds are exclusive). Returns 0 if no node contains it; otherwise returns
 * trk_grid_descend for that node, with out as the result pointer.
 *
 * The grid is a typed parameter (the registry thunk gathers it from the loaded
 * collision data) and a node is a pointer into it; the callee is trk_grid_descend, called
 * directly with the same grid. The thunk turns the node pointer back into the address
 * the registry callers hold and stores the quadrant through the address they pass.
 *
 * ROM: 0x800ACA9C (216 bytes)
 */
#include "native/types.h"
#include "native/nat_track_b5.h"


const QNode *coll_quad_find(const QNode *grid, s32 grid_count, const QNode *n, s16 x, s16 y, s16 *out);
const QNode *trk_grid_descend(const QNode *grid, const QNode *n, s16 x, s16 y, s16 *out);

const QNode *coll_quad_find(const QNode *grid, s32 grid_count, const QNode *n, s16 x, s16 y, s16 *out)
{
    s16 outside;

    if (n == NULL)
        n = &grid[0];
    while (1) {
        outside = (s16)(x >= n->x1 || x < n->x0 || y >= n->y1 || y < n->y0);
        if (!outside)
            break;
        if (n->next == -1)
            return NULL;
        n = &grid[nat_idx((s32)n->next, (u32)grid_count)];
    }
    return trk_grid_descend(grid, n, x, y, out);
}
