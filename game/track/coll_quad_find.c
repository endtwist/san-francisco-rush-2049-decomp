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
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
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

PPRet pp_thunk_coll_quad_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        /* the grid root word is read only when the call starts at the root or follows a sibling link; otherwise the call's own node is the first one gathered */
        u32 base = g_grid_base != 0 ? g_grid_base : a[0].v.i;
        s32 count = nt_grid_count();
        QNode *grid = nt_get_grid(base, QGRID_MAX);          /* trk_grid_descend follows child indices over the whole table */
        s16 quadrant = nt_get_s16(a[3].v.i);
        const QNode *start = a[0].v.i != 0 ? &grid[nat_idx((s32)((a[0].v.i - base) / 20u), (u32)count)] : NULL;
        const QNode *found = coll_quad_find(grid, count, start, (s16)a[1].v.i, (s16)a[2].v.i, &quadrant);

        r.i = found ? base + 20u * (u32)(found - grid) : 0;
        if (found)
            nt_put_s16(a[3].v.i, quadrant);
        free(grid);
    }
    return r;
}
const PPPortInfo pp_info_coll_quad_find = { "coll_quad_find", 0x800ACA9Cu, "iiii", 'i', 32, pp_thunk_coll_quad_find, 'g' };
