/*
 * ghost_entries_drop — drops the profile or ghost entry that belongs to a pak note.
 *
 * Looks first in the profile list (ghost_refs_a) for the profile whose slot holds the note. If found, every player whose profile it
 * is loses it, the profile's records are released (records_remove_owner) and the profile is removed with list_remove. Otherwise the
 * ghost list (ghost_refs_b) is searched for an entry with that note; its slot is removed with list_remove and its entry cleared. A
 * profile without a slot or a ghost slot without an entry is a fault. This is the completion callback of a pak note (PakNote.func).
 *
 * ROM: 0x80094C28 (248 bytes)
 */
#include "native/array_bounds.h"
#include "native/list.h"
void records_remove_owner(const void *owner);

void pp_ghost_entries_drop(PakNoteHandle *note);

HOST_LIST_CHECK(GhostRefHeadA, first, last);
HOST_LIST_CHECK(GhostRefHeadB, first, last);

/* the slot of a profile of the list (it holds the note and the link to the next profile) */
static ProfileSlot *profile_slot(const ProfileRef *ref)
{
    if (ref->slot == NULL)
        pp_fault("listed profile without a slot", 0);
    return ref->slot;
}

/* the entry of a slot of the ghost list (it holds the note and the link to the next slot) */
static PakEntry *ghost_list_entry(const PakEntrySlot *slot)
{
    if (slot->entry == NULL)
        pp_fault("listed ghost slot without an entry", 0);
    return slot->entry;
}

void pp_ghost_entries_drop(PakNoteHandle *note)
{
    ProfileRef *ref;
    PakEntrySlot *slot;
    s32 i;

    for (ref = ghost_refs_a.first; ref != NULL; ref = profile_slot(ref)->link) {
        if (profile_slot(ref)->note == note) {
            for (i = 0; i < num_humans; i++) {
                if ((const void *)ARRAY_AT(players, i).profile == (const void *)ref)   /* a player's profile is the list's node (boot_players.c car_set) */
                    ARRAY_AT(players, i).profile = NULL;
            }
            records_remove_owner(ref);
            pp_list_remove((HostList *)&ghost_refs_a, ref);
            return;
        }
    }
    for (slot = ghost_refs_b.first; slot != NULL; slot = ghost_list_entry(slot)->next) {
        if (ghost_list_entry(slot)->note == note) {
            pp_list_remove((HostList *)&ghost_refs_b, slot);
            slot->entry = NULL;
            return;
        }
    }
}
