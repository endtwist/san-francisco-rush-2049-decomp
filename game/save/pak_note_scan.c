/*
 * pak_note_scan — scans each port's pak notes for the game's own saves.
 *
 * Calls pp_pak_poll(a0, a1), then waits out a frame counter (0x8011742C).
 * For each port that has a usable pak and has not been scanned (flags at
 * 0x80117434), it walks the port's note list, keeping notes whose name
 * at +18 matches the game's note name (string at 0x801211BC). A note
 * whose suffix at +53 matches 0x801211C8 goes to pak_ghost_entry_add.
 * Any other note not yet in the list at 0x80152028 has its 88-byte
 * header loaded, gets a pak entry (pak_entry_alloc) and is checked with
 * pak_block_verify; on success the entry's summary fields are copied
 * from the header, the image is freed, and the entry is inserted into the
 * list at 0x80152020 in ascending order of the float at entry +32.
 *
 * Native: the ports are paks[], the scanned flags arr_80117434[], the port's note list pak_note_lists[port] (a PakNoteHandle chain: a handle's note record
 * is the PakNote whose first word links to the next handle), the ghost entry list the chain of PakEntrySlot -> PakEntry that pak_entry_alloc hands out (the
 * head word ghost_refs_b is declared GhostRefB* for its other users: the thunk makes it the slot it names, as ghost_record_match). An entry's data is the
 * GhostHandle of the note's image, whose header (GhostHeader) the summary fields are copied from. The strings (0x801211BC, 0x801211C8: ROM data), pak_poll,
 * pak_note_load, pak_note_image_free, pak_entry_alloc, pak_block_verify, pak_ghost_entry_add and list_insert_before are registry calls with the N64 addresses of the
 * typed objects until the switch; the memset and the two copies are the C library in the end state. A note handle without a note, or a list link without an
 * entry, is a fault (the original read low memory).
 *
 * ROM: 0x800C813C (900 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_str.h"
#include "native/nat_list.h"
#include "rom_calls.h"
#undef pak_note_load
void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size);
#undef pak_entry_alloc
PakEntrySlot *pp_pak_entry_alloc(void);
#undef pak_block_verify
s32 pp_pak_block_verify(PakEntrySlot *handle, s32 del, s32 both);
#undef pak_note_image_free
void pp_pak_note_image_free(PakNoteHandle *h);
#undef rom_pak_ghost_entry_add
ProfileRef *pak_ghost_entry_add(PakNoteHandle *entry);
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
    if (note->enabled == 0)
        return;
    slot = pp_pak_entry_alloc();
    entry = slot->entry;
    if (entry == NULL)
        pp_fault("pak_note_scan: entry slot without an entry", 0);
    memset(entry, 0, sizeof *entry);
    entry->note = handle;
    note->func = 0x80094C28u;                   /* ghost_entries_drop */
    note_of(entry->note)->func_arg = 0x800949D4u;  /* ghost_ref_replace */
    entry->samples = NULL;
    entry->image = (GhostHandle *)nat_obj_at(NAT_SID_GhostHandle, (u32)note->enabled);
    header = entry->image->header;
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
        s8 *scanned = &NAT_AT(arr_80117434, port);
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
                        pak_ghost_entry_add(handle);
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

PPRet pp_thunk_pak_note_scan(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the harness state keeps the list head as a plain word of the image: make it the slot it names */
    ghost_refs_b.first = (GhostRefB *)nat_map_host(nat_peek_u32(0x80152028u));
    pp_pak_note_scan(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pak_note_scan = { "pak_note_scan", 0x800C813Cu, "ii", 'v', 32, pp_thunk_pak_note_scan, 'o' };
