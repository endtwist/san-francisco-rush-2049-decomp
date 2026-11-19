/*
 * ghost_ref_replace — replaces one id in the ghost lists.
 *
 * Searches the list at 0x8012E6E0 for the entry whose id (entry +8) equals
 * arg0 and overwrites that id with arg1. If it is not there, does the same
 * on the list at 0x80152028 (id at entry +4). Only the first match is
 * changed. Lists are linked through the first word of each entry.
 *
 * ROM: 0x800949D4 (112 bytes)
 * Native: the two id lists are ghost_refs_a / ghost_refs_b (typed link records GhostRefA / GhostRefB, heap_types.spec); a null link inside a list is a fault (the original read low memory). The thunk makes the first entry of each list an object (the heads are root members: the importer does not follow them).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_ghost_ref_replace(s32 arg0, s32 arg1);

/* Two lists of ids, each walked two links at a time: a link record's first word points to the next entry, whose id sits at +8 in the first list
 * and at +4 in the second (GhostRefA / GhostRefB, heap_types.spec). Only the first match is changed. An entry link that is null is a fault
 * (the original read low memory). */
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
