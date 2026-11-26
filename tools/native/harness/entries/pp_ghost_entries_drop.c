/*
 * pp_ghost_entries_drop -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The case keeps the list heads as plain words of the image: the first node of each list is made an object, its chain follows.
 * (The registry thunk the production file carried until the bridges of game/save went; it is harness code.)
 */
#include "native/nat_thunk.h"
#include "native/nat_buf.h"

void pp_ghost_entries_drop(u32 identifier);

static PPRet dc_thunk_pp_ghost_entries_drop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the harness state keeps the list heads as plain words of the image: make the first node of each list an object, its chain follows */
    u32 first_a = nat_peek_u32(0x8012E6E0u);
    u32 first_b = nat_peek_u32(0x80152028u);

    if (first_a)
        ghost_refs_a.first = (GhostRefA *)nat_obj_at(NAT_SID_GhostRefA, first_a);
    if (first_b)
        ghost_refs_b.first = (GhostRefB *)nat_obj_at(NAT_SID_GhostRefB, first_b);
    pp_ghost_entries_drop(a[0].v.i);
    return r;
}
const PPPortInfo dc_info_pp_ghost_entries_drop = { "ghost_entries_drop", 0x80094C28u, "i", 'v', 32, dc_thunk_pp_ghost_entries_drop, 'g' };
