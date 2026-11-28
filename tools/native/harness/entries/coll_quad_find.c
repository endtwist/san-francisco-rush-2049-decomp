/*
 * coll_quad_find -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "../tools/native/harness/nat_thunk_b6.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b5.h"
#include "../tools/native/harness/dc_road_gather.h"
#include "physics/contact_native.h"       /* coll_grid_count */
const QNode *coll_grid_nodes(const u8 *base, s32 count);   /* physics/coll_native.c */

const QNode * coll_quad_find(const QNode *grid, s32 grid_count, const QNode *n, s16 x, s16 y, s16 *out);

static PPRet dc_thunk_coll_quad_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    if (g_grid_base != NULL) {      /* the loaded road's grid, as the game reads it: the kept decoded view, a node past it decoded where its address names */
        u32 base = nat_map_n64(g_grid_base);
        s32 count = coll_grid_count();
        const QNode *grid, *start, *found;
        s16 quadrant = nt_get_s16(a[3].v.i);

        coll_road_loaded();         /* the case's grid bytes, not an earlier case's */
        grid = coll_grid_nodes(g_grid_base, count);
        start = a[0].v.i != 0 ? coll_grid_node(grid, count, (s32)(a[0].v.i - base) / 20) : NULL;
        found = coll_quad_find(grid, count, start, (s16)a[1].v.i, (s16)a[2].v.i, &quadrant);
        r.i = found ? base + 20u * (u32)(found - grid) : 0;
        if (found)
            nt_put_s16(a[3].v.i, quadrant);
        return r;
    }
    {
        /* the grid root word is read only when the call starts at the root or follows a sibling link; otherwise the call's own node is the first one gathered */
        u32 base = g_grid_base != NULL ? nat_map_n64(g_grid_base) : a[0].v.i;
        s32 count = dc_grid_count(base);
        QNode *grid = dc_get_grid(base, QGRID_MAX);          /* trk_grid_descend follows child indices over the whole table */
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
const PPPortInfo dc_info_coll_quad_find = { "coll_quad_find", 0x800ACA9Cu, "iiii", 'i', 32, dc_thunk_coll_quad_find, 'g' };