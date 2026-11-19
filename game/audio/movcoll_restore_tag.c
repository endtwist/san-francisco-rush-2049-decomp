/*
 * movcoll_restore_tag — copies stored poly and vertex data back for all
 * moving-collision records with a given tag.
 *
 * The records are 32 bytes each at *0x801525EC (count in the halfword
 * 0x8015267C). For each record whose id (+0) equals the argument, 18 bytes at
 * record +4 are copied to byte 4 of its 24-byte entry in the poly table
 * (g_polys, entry index at +2) and 8 bytes at record +24 to its entry in the
 * vertex table (g_verts, entry index at +22).
 *
 * ROM: 0x800B2D20 (216 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

void pp_movcoll_restore_tag(s32 arg0);

/* The items are heap records behind a pointer word (not an array of the native state): each is made at its N64 address. The poly and
 * vertex tables are road data outside the native model, and the two copies are the libc routine (not converted yet), which takes
 * their addresses. */
void pp_movcoll_restore_tag(s32 arg0)
{
    s32 i;
    u32 items = nat_map_n64(movcoll_items);
    u32 polys = nat_map_n64(g_polys);
    u32 verts = nat_map_n64(g_verts);
    MovcollItem *item;
    for (i = 0; i < movcoll_item_count.unk_0_0; i++) {
        item = (MovcollItem *)nat_obj_at(NAT_SID_MovcollItem, items + (u32)i * 32u);
        if (arg0 == item->id) {
            rom_memcpy(polys + item->poly * 24u + 4u, nat_map_n64(item->poly_data), 18);
            rom_memcpy(item->vertex * 8u + verts, nat_map_n64(item->vertex_data), 8);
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
