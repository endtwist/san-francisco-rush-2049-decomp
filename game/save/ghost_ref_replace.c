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
