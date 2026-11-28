/*
 * coll_quad_find — finds the collision grid cell that contains a point.
 *
 * Starts at node n (NULL means the root, the first node of the grid) and follows the sibling links
 * (-1 ends the chain) until the point (x, y) lies inside the node's rectangle (the upper bounds are
 * exclusive). Returns NULL if no node contains it; otherwise returns trk_grid_descend for that
 * node, with out as the result pointer. The grid is a typed parameter and a node is a pointer into it; a sibling link past the grid names
 * the original's bytes there (coll_grid_node).
 *
 * ROM: 0x800ACA9C (216 bytes)
 */
#include "native/types.h"
#include "native/nat_track_b5.h"


const QNode *coll_quad_find(const QNode *grid, s32 grid_count, const QNode *n, s16 x, s16 y, s16 *out);
const QNode *trk_grid_descend(const QNode *grid, s32 grid_count, const QNode *n, s16 x, s16 y, s16 *out);

const QNode *coll_quad_find(const QNode *grid, s32 grid_count, const QNode *n, s16 x, s16 y, s16 *out)
{
    if (n == NULL)
        n = &grid[0];
    while (x >= n->x1 || x < n->x0 || y >= n->y1 || y < n->y0) {
        if (n->next == -1)
            return NULL;
        n = coll_grid_node(grid, grid_count, n->next);
    }
    return trk_grid_descend(grid, grid_count, n, x, y, out);
}
