/*
 * ghost_record_match — matches ghost slot `idx` against the ghost list.
 *
 * Clears the slot's matched link (pak_port_slots[idx]) and sets ghost_port_status[idx]: -4 when the pad is not connected, -1 when
 * the pak is not enabled, -2 when it is faulted, -3 when it is a rumble pak. Otherwise the status starts at 0 and, only in game
 * mode 2, the list of ghost entries is scanned for entries whose note is on port `idx`, whose track and hhigh match the current
 * ones, and whose note name equals that of player 0's profile note. Each match is stored as the slot's link and the status is set
 * to 1 when the entry's name and both ident words also equal the reference profile's, else 2. The scan does not stop at the first
 * match, so the last matching entry wins. A link without an entry, or a note handle without a note, is a fault.
 *
 * ROM: 0x800F0F44 (464 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

void pp_ghost_record_match(s32 idx);

/* the reference: player 0's profile slot */
static const ProfileSlot *reference_slot(void)
{
    if (players[0].profile == NULL || players[0].profile->slot == NULL)
        pp_fault("ghost_record_match: player 0 has no profile slot", 0);
    return players[0].profile->slot;
}

/* the note record behind a note handle */
static const PakNote *handle_note(const PakNoteHandle *handle)
{
    if (handle == NULL || handle->note == NULL)
        pp_fault("ghost_record_match: note handle without a note", 0);
    return handle->note;
}

void pp_ghost_record_match(s32 idx)
{
    PakEntrySlot *link;
    PakEntry *entry;
    const PakState *slot;
    const ProfileSlot *ref;

    ARRAY_AT(pak_port_slots, idx).slot = NULL;
    if (ARRAY_AT(pads, idx).connected == 0) {
        ARRAY_AT(ghost_port_status, idx) = -4;
        return;
    }
    slot = &ARRAY_AT(paks, idx);
    if (slot->enabled == 0) {
        ARRAY_AT(ghost_port_status, idx) = -1;
        return;
    }
    if (slot->faulted != 0) {
        ARRAY_AT(ghost_port_status, idx) = -2;
        return;
    }
    if (slot->rumble_pak != 0) {
        ARRAY_AT(ghost_port_status, idx) = -3;
        return;
    }
    ARRAY_AT(ghost_port_status, idx) = 0;
    if (game_mode == 2) {
        for (link = ghost_refs_b.first; link != NULL; link = entry->next) {
            entry = link->entry;
            if (entry == NULL)
                pp_fault("ghost_record_match: list link without an entry", 0);
            if (entry->note == NULL)
                continue;
            if (handle_note(entry->note)->port != idx)
                continue;
            if (track_index != entry->track)
                continue;
            if (hhigh != entry->hhigh)
                continue;
            ref = reference_slot();
            if (strncmp((const char *)handle_note(entry->note)->name, (const char *)handle_note(ref->note)->name, 14) != 0)
                continue;
            ARRAY_AT(pak_port_slots, idx).slot = link;
            if (strcmp((const char *)entry->name, (const char *)ref->name) == 0 && entry->ident_a == ref->w12 && entry->ident_b == ref->w16)
                ARRAY_AT(ghost_port_status, idx) = 1;
            else
                ARRAY_AT(ghost_port_status, idx) = 2;
        }
    }
}
