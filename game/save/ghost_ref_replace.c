/*
 * ghost_ref_replace — replaces one id in the ghost lists.
 *
 * Searches the first ghost list (ghost_refs_a) for the entry whose id equals `arg0` and overwrites that id with `arg1`. If it is not
 * there, does the same on the second list (ghost_refs_b). Only the first match is changed. A null link inside a list is a fault.
 *
 * ROM: 0x800949D4 (112 bytes)
 */
#include "native/types.h"
#include "native/nat.h"

void pp_ghost_ref_replace(s32 arg0, s32 arg1);

/* Each list is walked two links at a time: a link record points to an entry that holds the id and the link to the next record. */
void pp_ghost_ref_replace(s32 arg0, s32 arg1)
{
    GhostRefA *a;
    GhostRefB *b;

    for (a = ghost_refs_a.first; a != NULL; a = a->next->next) {
        if (arg0 == a->next->id) {
            a->next->id = arg1;
            return;
        }
    }
    for (b = ghost_refs_b.first; b != NULL; b = b->next->next) {
        if (arg0 == b->next->id) {
            b->next->id = arg1;
            return;
        }
    }
}

PPRet pp_thunk_ghost_ref_replace(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the harness state keeps the list heads as plain words of the image: make the first entry of each list an object so the head points at it */
    u32 first_a = nat_peek_u32(0x8012E6E0u);
    u32 first_b = nat_peek_u32(0x80152028u);

    if (first_a) {
        ghost_refs_a.first = (GhostRefA *)nat_obj_at(NAT_SID_GhostRefA, first_a);
    }
    if (first_b) {
        ghost_refs_b.first = (GhostRefB *)nat_obj_at(NAT_SID_GhostRefB, first_b);
    }
    pp_ghost_ref_replace((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_ghost_ref_replace = { "ghost_ref_replace", 0x800949D4u, "ii", 'v', 32, pp_thunk_ghost_ref_replace, 'g' };
