/*
 * ghost_slot_bind — loads or releases the ghost image bound to a menu item.
 *
 * h points to the menu object o (o+4 the note slot, o+36 and o+40 two
 * ghost image blocks). If o+40 is already set it either returns 1 (no
 * slot; with back set it first calls ghost_load_inflate) or releases the
 * old binding. Then it loads the slot's note with pak_note_load, takes
 * the slot's image (+72) as o+40 and returns 0 when none arrived or when
 * the block fails pak_block_verify (checked without and with delete).
 * With back set it calls ghost_load_inflate; with select set it calls
 * pp_heap_block_resize(o+40, 88), relocates both blocks and stores the word
 * at *(o+36) into the slot's field +76 (one dereference: *(o->h36)).
 * Returns 1 on success.
 *
 * File-local copies in the original: heap_find, heap_block_find and heap_free (the heap
 * routines), pak_note_image_free and ghost_entry_images_release (frees o+36, clears
 * the slot's field +76 and releases the slot image).
 *
 * ROM: 0x800CBF2C (276 bytes)  ghost_slot_bind
 * ROM: 0x80095F8C  heap_find
 * ROM: 0x80095EF4  heap_block_find
 * ROM: 0x80095FD8  heap_free
 * ROM: 0x800A25C0  pak_note_image_free
 * ROM: 0x800CBE8C  ghost_entry_images_release
 *
 * Native: h is the PakEntrySlot of the ghost's pak entry (PakEntry: +4 `note`, the handle of the Controller Pak note the ghost lives in; +36
 * `samples` and +40 `image`, the heap handle slots of the inflated samples and of the ghost block, see nat_ghost.h). The note's load buffer
 * is its `enabled` word, the handle slot pak_note_load leaves (made an object where the entry takes it); `length` is the size of the note
 * image. The original's private copies of the heap routines and of ghost_entry_images_release are the native ghost_entry_images_release
 * (frontend/ghost_entry_images_release.c, called directly). pak_note_load, pak_block_verify, ghost_load_inflate, heap_block_resize and
 * heap_block_relocate stay registry calls on N64 addresses; the words they change come back into the state, so the handles the entry
 * names afterwards are made objects again (nat_ghost.h). The block's sample pointer after the relocations is the word of the samples handle:
 * an entry without a samples handle there (the original read address 0) is a fault.
 *
 * dc-direct: 0x800CBE8C=frontend/ghost_entry_images_release.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_ghost.h"
#include "rom_calls.h"
void pp_ghost_load_inflate(PakEntrySlot *h);
void pp_heap_block_relocate(u32 addr);
s32 pp_pak_block_verify(PakEntrySlot *handle, s32 del, s32 both);
void pp_pak_note_load(PakNoteHandle *node, s32 offset, s32 size);
void pp_heap_block_resize(u32 address, u32 desired);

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
        pp_heap_block_resize(nat_map_n64(ghost_image(o)), 88);
        pp_heap_block_relocate(nat_map_n64(ghost_image(o)));
        pp_heap_block_relocate(nat_map_n64(o->samples));
        block = ghost_header(o);
        if (ghost_samples(o) == NULL) {
            pp_fault("ghost_slot_bind: entry without a samples handle", 0);
        }
        block->offset = o->samples->samples;      /* one dereference: the word of the samples handle (ROM 0x800CC018..28) */
    }
    return 1;
}

PPRet pp_thunk_ghost_slot_bind(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_ghost_slot_bind(ghost_slot_arg(a[0].v.i), (s32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_ghost_slot_bind = { "ghost_slot_bind", 0x800CBF2Cu, "iii", 'i', 32, pp_thunk_ghost_slot_bind, 'o' };
