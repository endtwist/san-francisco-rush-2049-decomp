/*
 * ghost_ref_replace — replaces one pak note in the profile and ghost lists.
 *
 * Searches the profile list (ghost_refs_a) for the profile whose slot holds the note `from` and makes it hold `to`. If it is not
 * there, does the same on the ghost list (ghost_refs_b) with the entries of its slots. Only the first match is changed. A profile
 * without a slot or a ghost slot without an entry is a fault.
 *
 * ROM: 0x800949D4 (112 bytes)
 */
#include "native/types.h"
#include "native/layout.h"

void pp_ghost_ref_replace(PakNoteHandle *from, PakNoteHandle *to);

/* Each list is walked two links at a time: a node points to a record that holds the note and the link to the next node. */
void pp_ghost_ref_replace(PakNoteHandle *from, PakNoteHandle *to)
{
    ProfileRef *ref;
    PakEntrySlot *slot;

    for (ref = ghost_refs_a.first; ref != NULL; ref = ref->slot->link) {
        if (ref->slot == NULL)
            pp_fault("listed profile without a slot", 0);
        if (ref->slot->note == from) {
            ref->slot->note = to;
            return;
        }
    }
    for (slot = ghost_refs_b.first; slot != NULL; slot = slot->entry->next) {
        if (slot->entry == NULL)
            pp_fault("listed ghost slot without an entry", 0);
        if (slot->entry->note == from) {
            slot->entry->note = to;
            return;
        }
    }
}
