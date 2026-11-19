/*
 * movcoll_disable_tag — switches off the moving-collision faces that carry a tag.
 *
 * Walks the moving-collision item table (word at 0x801525EC, 32-byte items, count
 * at 0x8015267C) and, for each item whose id equals the argument, sets the mode
 * halfword of its output record (word at 0x801497F8, 24 bytes per record, +0) to
 * 15.
 *
 * Native: the items are MovcollItem heap records behind the pointer word movcoll_items and the polys CollPoly records behind g_polys (road data
 * outside the model's blocks): each is made at its N64 address (nat_obj_at), as movcoll_restore_tag does.
 *
 * ROM: 0x800B2CB4 (108 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void movcoll_disable_tag(u32 id);

/* movcoll_disable_tag @ 0x800B2CB4 */
void movcoll_disable_tag(u32 id)
{
    s32 i;
    u32 items = nat_map_n64(movcoll_items);
    u32 polys = nat_map_n64(g_polys);

    for (i = 0; i < movcoll_item_count.unk_0_0; i++) {
        MovcollItem *item = (MovcollItem *)nat_obj_at(NAT_SID_MovcollItem, items + (u32)i * 32u);

        if (item->id == id)
            ((CollPoly *)nat_obj_at(NAT_SID_CollPoly, polys + item->poly * 24u))->type = 15;
    }
}

PPRet pp_thunk_movcoll_disable_tag(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    movcoll_disable_tag(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_movcoll_disable_tag = { "movcoll_disable_tag", 0x800B2CB4u, "i", 'v', 32, pp_thunk_movcoll_disable_tag, 'g' };
