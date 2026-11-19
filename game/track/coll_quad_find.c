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
 * collision data) and a node is a pointer into it. The callee and the caller's
 * cache name a node by its address (grid_base + 20 * index), so the grid's base
 * address comes along only to build that handle for the callee.
 *
 * ROM: 0x800ACA9C (216 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b5.h"
#include "rom_calls.h"

#undef coll_quad_find /* rom_calls.h: the registry call macro of this function */

u32 coll_quad_find(const QNode *grid, s32 grid_count, u32 grid_base, const QNode *n, s16 x, s16 y, u32 out);

u32 coll_quad_find(const QNode *grid, s32 grid_count, u32 grid_base, const QNode *n, s16 x, s16 y, u32 out)
{
    s16 outside;

    if (n == NULL)
        n = &grid[0];
    while (1) {
        outside = (s16)(x >= n->x1 || x < n->x0 || y >= n->y1 || y < n->y0);
        if (!outside)
            break;
        if (n->next == -1)
            return 0;
        n = &grid[nat_idx((s32)n->next, (u32)grid_count)];
    }
    return (u32)trk_grid_descend(grid_base + 20u * (u32)(n - grid), x, y, out);
}

PPRet pp_thunk_coll_quad_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        /* the grid root word is read only when the call starts at the root or follows a sibling link; otherwise the call's own node is the first one gathered */
        u32 base = g_grid_base != 0 ? g_grid_base : a[0].v.i;
        s32 count = nt_grid_count();
        QNode *grid = nt_get_grid(base, count);

        r.i = coll_quad_find(grid, count, base, a[0].v.i != 0 ? &grid[nat_idx((s32)((a[0].v.i - base) / 20u), (u32)count)] : NULL, (s16)a[1].v.i, (s16)a[2].v.i, a[3].v.i);
        free(grid);
    }
    return r;
}
const PPPortInfo pp_info_coll_quad_find = { "coll_quad_find", 0x800ACA9Cu, "iiii", 'i', 32, pp_thunk_coll_quad_find, 'g' };
