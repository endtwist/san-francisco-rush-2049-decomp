/*
 * pak_note_scan — scans each port's pak notes for the game's own saves.
 *
 * Calls pak_poll(a0, a1), then waits out a frame counter (pak_scan.wait_frames). For each port that has a usable pak and has not been
 * scanned (pak_ports_scanned), it walks the port's note list, keeping the notes whose name begins with the game's note name. A note
 * whose extension marks a ghost profile goes to pak_ghost_entry_add. Any other note not yet in the ghost entry list (ghost_refs_b)
 * has its 88-byte header loaded, gets a pak entry (pak_entry_alloc) and is checked with pak_block_verify; on success the entry's
 * summary fields (track, mode, name, ident, score) are copied from the header, the image is freed and the entry is inserted into the
 * list in ascending order of its score. A note handle without a note, or a list link without an entry, is a fault.
 *
 * ROM: 0x800C813C (900 bytes)
 */
#include "save/pak_note_cb.h"
#include "native/nat_bounds.h"
#include "native/nat_list.h"
#include "native/nat_heap.h"
void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size);
PakEntrySlot *pp_pak_entry_alloc(void);
s32 pp_pak_block_verify(PakEntrySlot *handle, s32 del, s32 both);
void pp_pak_note_image_free(PakNoteHandle *h);
ProfileRef *pp_pak_ghost_entry_add(PakNoteHandle *entry);
void pp_pak_poll(s32 unused, s32 quiet);

void pp_pak_note_scan(u32 a0, u32 a1);

static PakNote *note_of(PakNoteHandle *handle)
{
    if (handle == NULL || handle->note == NULL)
        pp_fault("pak_note_scan: note handle without a note", 0);
    return handle->note;
}

static PakEntry *entry_of(PakEntrySlot *link)
{
    if (link == NULL || link->entry == NULL)
        pp_fault("pak_note_scan: list link without an entry", 0);
    return link->entry;
}

/* the summary of a note that holds a ghost: a new entry in the list, ascending by best time */
NAT_LIST_CHECK(GhostRefHeadB, first, last);

static void entry_add(PakNoteHandle *handle, PakNote *note)
{
    PakEntrySlot *slot;
    PakEntry *entry;
    GhostHeader *header;
    PakEntrySlot *before;

    pp_pak_note_load(handle, 0, 88);
    if (note->image_handle == NULL)
        return;
    slot = pp_pak_entry_alloc();
    entry = slot->entry;
    if (entry == NULL)
        pp_fault("pak_note_scan: entry slot without an entry", 0);
    memset(entry, 0, sizeof *entry);
    entry->note = handle;
    note->func = PAK_NOTE_FUNC_GHOST_ENTRIES_DROP;
    note_of(entry->note)->func_arg = PAK_NOTE_FUNC_ARG_GHOST_REF_REPLACE;
    entry->samples = NULL;
    entry->image = (GhostHandle *)note->image_handle;
    header = (GhostHeader *)nat_heap_handle_record(note->image_handle, NAT_SID_GhostHeader);   /* the image read as the ghost block's header */
    header->offset = 0;
    if (pp_pak_block_verify(slot, 0, 0) != 0 && pp_pak_block_verify(slot, 1, 0) == 0) {
        slot->entry = NULL;
        return;
    }
    entry->track = header->player;
    entry->hhigh = header->mode;
    memcpy(entry->name, header->name, 13);
    entry->ident_a = header->ident_a;
    entry->ident_b = header->ident_b;
    entry->score = header->score;
    pp_pak_note_image_free(handle);
    entry->image = NULL;
    for (before = (PakEntrySlot *)ghost_refs_b.first; before != NULL; before = entry_of(before)->next) {
        if (entry->score < entry_of(before)->score)
            break;
    }
    pp_list_insert_before((NatList *)&ghost_refs_b, slot, before);
}

void pp_pak_note_scan(u32 a0, u32 a1)
{
    s32 port;
    s8 current;

    pp_pak_poll(a0, a1);
    if (pak_scan.wait_frames >= 2) {
        pak_scan.wait_frames = (s8)(pak_scan.wait_frames - 1);
        return;
    }
    current = pak_scan.port;
    for (port = 0; port < 4; port++) {
        PakState *pak = &NAT_AT(paks, port);
        s8 *scanned = &NAT_AT(pak_ports_scanned, port);
        PakNoteHandle *handle;

        if (!(pak_scan.wait_frames != 0 || *scanned != 0 || (pak->has_pak != 0 && pak->enabled != 0 && pak->rumble_pak == 0)))
            continue;
        *scanned = 1;
        if (current == port)
            continue;
        handle = pak_note_lists[port].head;
        if (handle != NULL) {
            pak_scan.port = (s8)port;
            while (handle != NULL && pak->enabled != 0) {
                PakNote *note = note_of(handle);
                PakNoteHandle *next = note->next;

                if (strncmp((const char *)pak_note_game_name, (const char *)&note->name[0], 8) == 0) {
                    if (strncmp((const char *)pak_ghost_ext_name, (const char *)&note->ext_name[1], 1) == 0) {
                        pp_pak_ghost_entry_add(handle);
                    } else {
                        PakEntrySlot *link;

                        for (link = (PakEntrySlot *)ghost_refs_b.first; link != NULL; link = entry_of(link)->next) {
                            if (entry_of(link)->note == handle)
                                break;
                        }
                        if (link == NULL)
                            entry_add(handle, note);
                    }
                }
                handle = next;
            }
        }
        current = -1;
        *scanned = 0;
    }
    pak_scan.port = current;
    pak_scan.wait_frames = 0;
}
