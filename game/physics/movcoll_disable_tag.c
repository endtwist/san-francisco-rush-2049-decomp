/*
 * movcoll_disable_tag — switches off the moving-collision faces that carry a tag.
 *
 * Walks the moving-collision item table (word at 0x801525EC, 32-byte items, count
 * at 0x8015267C) and, for each item whose id equals the argument, sets the mode
 * halfword of its output record (word at 0x801497F8, 24 bytes per record, +0) to
 * 15.
 *
 * Native: the items are MovcollItem records (movcoll_item) and the polys CollPoly records (coll_face) of the tables behind movcoll_items and g_polys.
 *
 * ROM: 0x800B2CB4 (108 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "movcoll_native.h"
#include "contact_native.h"

void movcoll_disable_tag(u32 id);

/* movcoll_disable_tag @ 0x800B2CB4 */
void movcoll_disable_tag(u32 id)
{
    s32 i;

    for (i = 0; i < movcoll_item_count.unk_0_0; i++) {
        const MovcollItem *item = movcoll_item(i);

        if (item->id == id)
            coll_face(item->poly)->type = 15;
    }
}

PPRet pp_thunk_movcoll_disable_tag(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    movcoll_disable_tag(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_movcoll_disable_tag = { "movcoll_disable_tag", 0x800B2CB4u, "i", 'v', 32, pp_thunk_movcoll_disable_tag, 'g' };
