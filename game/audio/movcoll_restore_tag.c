/*
 * movcoll_restore_tag — copies stored poly and vertex data back for all
 * moving-collision records with a given tag.
 *
 * For each moving-collision record (movcoll_item_count of them) whose id equals the argument, the 18 bytes the record stores for its
 * polygon become the body of that polygon in the poly table (g_polys, entry index in the record) and the 8 bytes it stores for its vertex
 * become the vertex in the vertex table (g_verts, entry index in the record). The stored bytes are the big-endian halfwords of the
 * resource.
 *
 * ROM: 0x800B2D20 (216 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_str.h"

void pp_movcoll_restore_tag(s32 arg0);

/* The items are heap records behind a pointer word (not an array of the native state): each is made at its N64 address, as are the polygon
 * and the vertex records they overwrite (road data outside the native model). */
void pp_movcoll_restore_tag(s32 arg0)
{
    s32 i;
    s32 k;
    u32 items = nat_map_n64(movcoll_items);
    u32 polys = nat_map_n64(g_polys);
    u32 verts = nat_map_n64(g_verts);
    const MovcollItem *item;
    CollPoly *poly;
    CollVert *vertex;
    for (i = 0; i < movcoll_item_count.unk_0_0; i++) {
        item = (const MovcollItem *)nat_obj_at(NAT_SID_MovcollItem, items + (u32)i * 32u);
        if (arg0 == item->id) {
            poly = (CollPoly *)nat_obj_at(NAT_SID_CollPoly, polys + item->poly * 24u);
            for (k = 0; k < 9; k++)
                poly->body[k] = (s16)nat_be16(item->poly_data, 2u * (u32)k);
            vertex = (CollVert *)nat_obj_at(NAT_SID_CollVert, verts + item->vertex * 8u);
            for (k = 0; k < 3; k++)
                vertex->pos[k] = (s16)nat_be16(item->vertex_data, 2u * (u32)k);
            vertex->frac = nat_be16(item->vertex_data, 6);
        }
    }
}

PPRet pp_thunk_movcoll_restore_tag(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_movcoll_restore_tag((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_movcoll_restore_tag = { "movcoll_restore_tag", 0x800B2D20u, "i", 'v', 32, pp_thunk_movcoll_restore_tag, 'g' };
