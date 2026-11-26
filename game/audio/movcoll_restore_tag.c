/*
 * movcoll_restore_tag — copies stored poly and vertex data back for all moving-collision records with a given tag.
 *
 * For each moving-collision item (movcoll_item_count of them) whose id equals the argument, the poly_data the item stores for its polygon
 * becomes the body of that polygon in the poly table (g_polys, entry item->poly) and the vertex_data it stores for its vertex becomes the
 * vertex in the vertex table (g_verts, entry item->vertex). The stored values are big-endian halfwords of the resource.
 *
 * ROM: 0x800B2D20 (216 bytes)
 */
#include "native/types.h"
#include "native/nat_str.h"
#include "native/nat_table.h"

/* The items, polygons and vertices are tables of records behind pointers (road data the loaders hand out), reached by index (nat_table.h). */
void pp_movcoll_restore_tag(s32 arg0)
{
    s32 i;
    s32 k;
    const MovcollItem *item;
    CollPoly *poly;
    CollVert *vertex;
    for (i = 0; i < movcoll_item_count.count; i++) {
        item = NAT_TABLE_RECORD(MovcollItem, movcoll_items, i, 32u);
        if (arg0 == item->id) {
            poly = NAT_TABLE_RECORD(CollPoly, g_polys, item->poly, 24u);
            for (k = 0; k < 9; k++)
                poly->body[k] = (s16)nat_be16(item->poly_data, 2u * (u32)k);
            vertex = NAT_TABLE_RECORD(CollVert, g_verts, item->vertex, 8u);
            for (k = 0; k < 3; k++)
                vertex->pos[k] = (s16)nat_be16(item->vertex_data, 2u * (u32)k);
            vertex->frac = nat_be16(item->vertex_data, 6);
        }
    }
}
