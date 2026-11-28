/*
 * trk_grid_descend -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "../tools/native/harness/nat_thunk_b6.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"
#include "native/nat_track_b5.h"          /* QNode, QGRID_MAX, coll_grid_node */
#include "physics/contact_native.h"       /* coll_grid_count */

const QNode * trk_grid_descend(const QNode *grid, s32 grid_count, const QNode *n, s16 x, s16 y, s16 *out);
const QNode *coll_grid_nodes(const u8 *base, s32 count);   /* physics/coll_native.c */

static PPRet dc_thunk_trk_grid_descend(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    if (g_grid_base != NULL) {      /* the loaded road's grid, as the game reads it: the kept decoded view, a node past it decoded where its address names */
        u32 base = nat_map_n64(g_grid_base);
        s32 count = coll_grid_count();
        const QNode *grid, *res;
        s16 q = nt_get_s16(a[3].v.i);

        coll_road_loaded();         /* the case's grid bytes, not an earlier case's */
        grid = coll_grid_nodes(g_grid_base, count);
        res = trk_grid_descend(grid, count, coll_grid_node(grid, count, (s32)(a[0].v.i - base) / 20), (s16)a[1].v.i, (s16)a[2].v.i, &q);
        r.i = res ? base + 20u * (u32)(res - grid) : 0;
        if (res)
            nt_put_s16(a[3].v.i, q);
        return r;
    }
    {
        QNode *grid = (QNode *)calloc(QGRID_MAX, sizeof *grid);
        s16 q = nt_get_s16(a[3].v.i);
        u32 base = g_grid_base != NULL ? nat_map_n64(g_grid_base) : a[0].v.i;     /* the original reads the grid root only when it steps to a child; a call that does not leaves the word out of the case */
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
        res = trk_grid_descend(grid, QGRID_MAX, &grid[(a[0].v.i - base) / 20u], (s16)a[1].v.i, (s16)a[2].v.i, &q);
        r.i = res ? base + 20u * (u32)(res - grid) : 0;
        if (res)
            nt_put_s16(a[3].v.i, q);
        free(grid);
    }
    return r;
}
const PPPortInfo dc_info_trk_grid_descend = { "trk_grid_descend", 0x800AC9BCu, "iiii", 'i', 32, dc_thunk_trk_grid_descend, 'g' };