/*
 * ghost_slot_bind — loads or releases the ghost image bound to a menu item.
 *
 * `h` is the slot of a ghost's pak entry (note handle, sample buffer handle, ghost block handle). If the entry already has a ghost
 * block it either returns 1 (no note; with `back` set it first inflates the ghost) or releases the old binding. Then it loads the
 * note's image with pak_note_load, takes the note's load buffer as the entry's ghost block and returns 0 when none arrived or when
 * the block fails pak_block_verify (checked without and with delete). With `back` set it inflates the ghost; with `select` set it
 * shrinks the ghost block to its 88-byte header, relocates the ghost block and the sample buffer, and points the block's sample
 * pointer at the sample buffer. Returns 1 on success. An entry without a note or, for `select`, without a sample buffer is a fault.
 *
 * ROM: 0x800CBF2C (276 bytes)  ghost_slot_bind
 * ROM: 0x80095F8C  heap_find
 * ROM: 0x80095EF4  heap_block_find
 * ROM: 0x80095FD8  heap_free
 * ROM: 0x800A25C0  pak_note_image_free
 * ROM: 0x800CBE8C  ghost_entry_images_release
 * dc-direct: 0x800CBE8C=frontend/ghost_entry_images_release.c
 */
#include "native/nat_ghost.h"
void pp_ghost_load_inflate(PakEntrySlot *h);
void pp_heap_block_relocate(void *payload);
s32 pp_pak_block_verify(PakEntrySlot *handle, s32 del, s32 both);
void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size);
void pp_heap_block_resize(void *payload, u32 desired);

s32 pp_ghost_slot_bind(PakEntrySlot *h, s32 back, s32 select);
void pp_ghost_entry_images_release(PakEntrySlot *h);

/* the Controller Pak note behind a note handle; a handle without a note (the original read through address 0) is a fault */
static const PakNote *handle_note(const PakNoteHandle *handle)
{
    if (handle == NULL || handle->note == NULL) {
        pp_fault("ghost_slot_bind: entry without a note", 0);
    }
    return handle->note;
}

s32 pp_ghost_slot_bind(PakEntrySlot *h, s32 back, s32 select)
{
    PakEntry *o = ghost_entry(h);
    u32 data;
    GhostHeader *block;

    if (ghost_image(o) != NULL) {
        if (o->note == NULL) {
            if (back) {
                pp_ghost_load_inflate(h);
            }
            return 1;
        }
        pp_ghost_entry_images_release(h);
    }
    pp_pak_note_load(o->note, 0, (s32)handle_note(o->note)->length);
    data = (u32)handle_note(o->note)->enabled;
    if (data == 0) {
        return 0;
    }
    o->image = (GhostHandle *)nat_obj_at(NAT_SID_GhostHandle, data);
    ghost_header(o)->offset = NULL;
    if (pp_pak_block_verify(h, 0, 1) && !pp_pak_block_verify(h, 1, 1)) {
        return 0;
    }
    if (back) {
        pp_ghost_load_inflate(h);
    }
    if (select) {
        pp_heap_block_resize(ghost_image(o), 88);
        pp_heap_block_relocate(ghost_image(o));
        pp_heap_block_relocate(o->samples);
        block = ghost_header(o);
        if (ghost_samples(o) == NULL) {
            pp_fault("ghost_slot_bind: entry without a samples handle", 0);
        }
        block->offset = o->samples->samples;
    }
    return 1;
}
