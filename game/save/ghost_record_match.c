/*
 * ghost_record_match — matches ghost slot `idx` against the ghost list.
 *
 * Clears the match entry 0x80146198[idx] and sets the status
 * 0x801461C0[idx]: -4 when the s8 at 0x80156CF0[idx * 16] is 0, -1 when the
 * slot (0x80144030 + idx * 772) has byte 1 clear, -2 when its byte 5 is set,
 * -3 when its byte 6 is set. Otherwise the status starts at 0 and, only in
 * mode 2 (0x8014A110), the ghost list at 0x80152028 is scanned for entries
 * whose record has id idx, whose bytes match 0x8014978C and 0x80152570, and
 * whose 14-byte name equals that of the reference reached through
 * **0x8014A160. Each match is stored in 0x80146198[idx] and the status is
 * set to 1 when the position string and the two words also equal the
 * reference's, else 2. The scan does not stop at the first match, so the
 * last matching entry wins.
 *
 * Native: the slot is paks[idx] (enabled, retained_5, rumble_pak), the pad pads[idx].connected, the results arr_80146198[] (the link record of the
 * match, as its N64 address: unconverted readers take it) and arr_801461C0[]. The list at 0x80152028 is the chain of pak_note_scan: the head
 * word and every list word is a PakEntrySlot (a slot of pak_entry_slots whose first word is the entry), the entry's first word the next slot
 * (the head is declared GhostRefB* for the other users of the list; it is the same record). An entry's note word is the handle of the Controller
 * Pak note that holds the ghost (its record's port byte +16 is the id compared with idx, its name +18). The reference is player 0's profile slot
 * (players[0].handle_48 -> slot): its note, its two words (+12, +16) and its name. A null link or note where the original read low memory is a
 * fault. strncmp and strcmp stay registry calls on the addresses of the byte runs. No session calls it: verified on seeds that the reference
 * port records.
 *
 * ROM: 0x800F0F44 (464 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void pp_ghost_record_match(s32 idx);

/* the reference: player 0's profile slot */
static const ProfileSlot *reference_slot(void)
{
    if (players[0].handle_48 == NULL || players[0].handle_48->object == NULL)
        pp_fault("ghost_record_match: player 0 has no profile slot", 0);
    return players[0].handle_48->object;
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

    NAT_AT(arr_80146198, idx) = 0;
    if (NAT_AT(pads, idx).connected == 0) {
        NAT_AT(arr_801461C0, idx) = -4;
        return;
    }
    slot = &NAT_AT(paks, idx);
    if (slot->enabled == 0) {
        NAT_AT(arr_801461C0, idx) = -1;
        return;
    }
    if (slot->retained_5 != 0) {
        NAT_AT(arr_801461C0, idx) = -2;
        return;
    }
    if (slot->rumble_pak != 0) {
        NAT_AT(arr_801461C0, idx) = -3;
        return;
    }
    NAT_AT(arr_801461C0, idx) = 0;
    if (game_mode == 2) {
        for (link = (PakEntrySlot *)ghost_refs_b.first; link != NULL; link = entry->next) {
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
            if (rom_strncmp(nat_map_n64(handle_note(entry->note)->name), nat_map_n64(handle_note(ref->note)->name), 14) != 0)
                continue;
            NAT_AT(arr_80146198, idx) = nat_map_n64(link);
            if (rom_strcmp(nat_map_n64(entry->name), nat_map_n64(ref->name)) == 0 && entry->ident_a == ref->w12 && entry->ident_b == ref->w16)
                NAT_AT(arr_801461C0, idx) = 1;
            else
                NAT_AT(arr_801461C0, idx) = 2;
        }
    }
}

PPRet pp_thunk_ghost_record_match(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the harness state keeps the list head as a plain word of the image: make it the slot it names */
    ghost_refs_b.first = (GhostRefB *)nat_map_host(nat_peek_u32(0x80152028u));
    pp_ghost_record_match((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ghost_record_match = { "ghost_record_match", 0x800F0F44u, "i", 'v', 32, pp_thunk_ghost_record_match, 'g' };
