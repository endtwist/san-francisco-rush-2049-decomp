/*
 * ghost_entry_images_release — releases the images of a ghost's pak entry.
 *
 * If the entry's `samples` handle is set, takes the heap lock, frees the sample image and clears the handle and the sample pointer of the ghost block; then frees the
 * entry's pak note image when it has one.
 *
 * ROM: 0x800CBE8C (160 bytes)
 *
 * Native: h is a PakEntrySlot of the pak entry pool and o its PakEntry (note handle, `samples`: the handle slot of the inflated samples, `image`: the handle slot of
 * the ghost block). A handle is a slot of a heap handle table: heap_free takes the slot and finds the block, pak_note_image_free frees the note image. No session
 * calls it.
 */
#include "native/nat_host.h"
#include "native/nat_ghost.h"

void heap_free(void *payload, s32 tag);          /* memory/heap_free.c */
void pp_pak_note_image_free(PakNoteHandle *h);   /* save/pak_note_image_free.c */

void pp_ghost_entry_images_release(PakEntrySlot *h)
{
    PakEntry *o = ghost_entry(h);

    if (ghost_samples(o) != NULL) {
        nat_heap_lock_take();
        heap_free(o->samples, 0);                          /* the handle slot of the inflated samples names the block */
        nat_heap_lock_give();
        o->samples = NULL;
        ghost_header(o)->offset = NULL;                   /* the sample pointer of the ghost block */
        if (o->note != NULL) {
            pp_pak_note_image_free(o->note);
            o->image = NULL;
        }
    }
}
