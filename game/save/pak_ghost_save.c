/*
 * pak_ghost_save — saves the ghost run of a controller into a Controller Pak note, or drops it.
 *
 * Arguments are the controller (port), the player's profile handle, the ghost entry slot to save and a discard flag; returns 1 / 0.
 * The ghost g is the entry's data handle's block (GhostHeader). With discard set the ghost's buffer is released (ghost_record_insert (g, g + 0x58)),
 * its data handle freed under the lock queue 0x80152770 and the slot's entry cleared; the result is 1.
 * Otherwise an older ghost on the pak of the same track / car / name / mode (the entry list 0x80152028: the entry's note on the port, its name
 * (+10), its two identity words (+24 / +28) and its track and mode bytes against g's name (+22), identity (+40 / +44), player (+6) and mode (+7))
 * is removed first: the ghost bind that holds its slot is cleared (ghost_binds[4]), ghost_slot_bind (slot, 0, 0) is asked to release it and, when it
 * says so, its ghost buffer is released and its note deleted. Then the note "<profile note name> <player + 1><extension>" (sprintf; the extension
 * is one of two strings by the mode byte) is created with pak_note_open (port, name, 0x801211F4, the ghost's size from heap_block_size, 0x3544,
 * 0x4E525545), the callbacks 0x80094C28 / 0x800949D4 installed in it, the ghost copied into the note image, the old data handle freed under the
 * lock, the image range marked dirty and written (pak_note_flush_locked, pak_port_flush), the image released, the entry's data and the word at +36
 * cleared and the slot inserted into the list at 0x80152020 before the first entry whose time (+32) is above this one's. A pak_note_open that fails gives 0.
 *
 * Native: the profile is players[0].handle_48 (default_car_t -> ProfileSlot -> its note handle -> PakNote name), the slot a PakEntrySlot -> PakEntry
 * (image = GhostHandle -> GhostHeader, note, track, hhigh, name, ident_a / ident_b, score, samples), the entry list the ghost_refs_b chain as ghost_record_match
 * reads it (the thunk makes the head word the slot it names). The name buffer is the original's frame slot (frame 0xB8, +0x90: the callees sprintf and
 * pak_note_open take its address). The note name is formatted by the host sprintf (nat_sprintf) from the format and suffix strings of the data (ghost_note_format, ghost_note_suffix_mode_set / _clear) and staged into the frame slot for the callee that still takes its address. Every callee (the heap, the lock queue, ghost_record_insert, ghost_slot_bind, pak_note_*, the lists, strcmp,
 * memcpy, sprintf) is a registry call with N64 addresses of the typed objects until the switch. An entry slot without an entry or a ghost without a
 * block is a fault (the original read low memory).
 *
 * ROM: 0x800CC040 (896 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "native/nat_str.h"
#include "native/nat_host.h"
#include "rom_calls.h"
u32 pp_heap_block_size(u32 address);
s32 pp_pak_port_flush(s32 index, s32 mode);
s32 pp_ghost_slot_bind(PakEntrySlot *h, s32 back, s32 select);
#undef pak_ghost_save   /* rom_calls.h: the registry call macro of this function */

s32 pak_ghost_save(s32 port, default_car_t *profile, PakEntrySlot *slot, s32 discard);

#define LOCK 0x80152770u
#define NOTE_NAME_BYTES 40   /* the name buffer of the original's frame (+0x90 .. +0xB8) */

static PakEntry *entry_of(PakEntrySlot *link)
{
    if (link == NULL || link->entry == NULL)
        pp_fault("pak_ghost_save: entry slot without an entry", 0);
    return link->entry;
}

static GhostHeader *ghost_of(const PakEntry *entry)
{
    if (entry->image == NULL || entry->image->header == NULL)
        pp_fault("pak_ghost_save: ghost entry without a block", 0);
    return entry->image->header;
}

/* the handle freed under the lock queue */
static void free_locked(u32 handle)
{
    rom_osRecvMesg(LOCK, 0, 1);
    heap_free(handle, 0);
    rom_osSendMesg(LOCK, 0, 0);
}

s32 pak_ghost_save(s32 port, default_car_t *profile, PakEntrySlot *slot, s32 discard)
{
    GhostHeader *ghost = ghost_of(entry_of(slot));
    PakEntrySlot *link;
    PakEntry *entry;
    PakNoteHandle *note_handle;
    PakNote *note;
    GhostHandle *image;
    s32 size;
    s32 i;
    u32 ext;
    u32 opened;
    u32 name_n64 = NAT_FRAME_ADDR(0xB8, 0x90);

    if (discard != 0) {
        ghost_record_insert(nat_map_n64(ghost), nat_map_n64(ghost) + 0x58);
        free_locked(nat_map_n64(entry_of(slot)->image));
        slot->entry = NULL;
        return 1;
    }
    entry = entry_of(slot);
    link = (PakEntrySlot *)ghost_refs_b.first;
    if (link != NULL) {
        do {
            PakEntry *old = entry_of(link);
            PakNote *old_note;

            if (old->note == NULL || old->note->note == NULL)
                pp_fault("pak_ghost_save: listed entry without a note", 0);
            old_note = old->note->note;
            if (port == (s32)old_note->port) {
                if (rom_strcmp(nat_map_n64(&old->name[0]), nat_map_n64(&ghost->name[0])) == 0 &&
                    old->ident_a == ghost->ident_a && old->ident_b == ghost->ident_b &&
                    ghost->player == old->track && ghost->mode == old->hhigh) {
                    for (i = 0; i < 4; i++) {
                        if (nat_map_n64(NAT_AT(ghost_binds, i).slot) == nat_map_n64(link)) {
                            NAT_AT(ghost_binds, i).slot = NULL;
                            break;
                        }
                    }
                    if (pp_ghost_slot_bind(link, 0, 0) != 0) {
                        GhostHeader *older = ghost_of(old);

                        ghost_record_insert(nat_map_n64(older), nat_map_n64(older) + 0x58);
                        if (link->entry->note != NULL)
                            pak_note_delete(nat_map_n64(link->entry->note));
                    }
                    break;
                }
            }
            link = old->next;
        } while (link != NULL);
    }
    /* the entry the note is made for is the slot's entry in every case */
    entry = entry_of(slot);
    size = pp_heap_block_size(nat_map_n64(entry->image));
    ext = ghost->mode != 0 ? nat_map_n64(ghost_note_suffix_mode_set) : nat_map_n64(ghost_note_suffix_mode_clear);
    if (profile == NULL || profile->object == NULL || profile->object->note == NULL || profile->object->note->note == NULL)
        pp_fault("pak_ghost_save: profile without a note", 0);
    {
        char note_name[NOTE_NAME_BYTES];

        memset(note_name, 0, sizeof note_name);
        NAT_LOAD_BYTES(name_n64, (u8 *)note_name, NOTE_NAME_BYTES);
        NAT_CALL(pp_call_i(0x80004990u, "iiiii", "sprintf", 5, pp_ai(name_n64), pp_ai(nat_map_n64(ghost_note_format)), pp_ai(nat_map_n64(&profile->object->note->note->name[0])),
                           pp_ai((u32)(ghost->player + 1)), pp_ai(ext)),
                 nat_sprintf(note_name, (const char *)ghost_note_format, (const char *)&profile->object->note->note->name[0], ghost->player + 1,
                             ghost->mode != 0 ? (const char *)ghost_note_suffix_mode_set : (const char *)ghost_note_suffix_mode_clear));
        NAT_STAGE_BYTES(name_n64, (const u8 *)note_name, NOTE_NAME_BYTES);
    }
    opened = (u32)pak_note_open((u32)port, name_n64, 0x801211F4u, (u32)size, 0x3544u, 0x4E525545u);
    if (opened == 0)
        return 0;
    note_handle = (PakNoteHandle *)nat_ptr(opened);
    entry->note = note_handle;
    note = note_handle->note;
    note->func = 0x80094C28u;                   /* ghost_entries_drop */
    note->func_arg = 0x800949D4u;                  /* ghost_ref_replace */
    image = (GhostHandle *)nat_obj_at(NAT_SID_GhostHandle, (u32)note->enabled);
    rom_memcpy(nat_map_n64(image->header), nat_map_n64(ghost_of(entry)), (u32)size);
    free_locked(nat_map_n64(entry->image));
    entry->image = image;
    pak_note_mark_dirty(opened, nat_map_n64(image->header), (u32)size);
    pak_note_flush_locked(opened, 0);
    pp_pak_port_flush((u32)port, 1);
    pak_note_image_free(opened);
    entry->image = NULL;
    entry->samples = NULL;
    for (link = (PakEntrySlot *)ghost_refs_b.first; link != NULL; link = entry_of(link)->next) {
        if (entry->score < entry_of(link)->score)
            break;
    }
    list_insert_before(0x80152020u, nat_map_n64(slot), nat_map_n64(link));
    return 1;
}

PPRet pp_thunk_pak_ghost_save(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the harness state keeps the list head as a plain word of the image: make the chain objects (the entries' data handles are heap objects) */
    u32 first_b = nat_peek_u32(0x80152028u);

    if (first_b)
        ghost_refs_b.first = (GhostRefB *)nat_obj_at(NAT_SID_PakEntrySlot, first_b);
    r.i = (u32)pak_ghost_save((s32)a[0].v.i, (default_car_t *)nat_ptr(a[1].v.i), (PakEntrySlot *)nat_obj_at(NAT_SID_PakEntrySlot, a[2].v.i), (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_pak_ghost_save = { "pak_ghost_save", 0x800CC040u, "iiii", 'i', 32, pp_thunk_pak_ghost_save, 'h' };
