/*
 * ghost_entry_images_release — releases the image of a profile object.
 *
 * If the object's image pointer (+36) is set, takes the lock 0x80152770, frees the image and clears the pointer and field +76 of the object's slot; then frees the object's pak note image (+4) when it has one.
 *
 * ROM: 0x800CBE8C (160 bytes)
 *
 * Native (round 5, U2-ghost-slots: the record is the ghost's pak entry): h is a PakEntrySlot of the pak entry pool and the object o its PakEntry (+4 the note handle,
 * +36 `samples`, the handle slot of the inflated samples, +40 `image`, the handle slot of the ghost block). The earlier version took h for a
 * PakNoteHandle and o for a PakNote (image / bound at +36 / +40: members that never belonged to a note). A handle is a slot of a heap handle table: heap_free
 * (memory/heap_free.c) takes the slot and finds the block, pak_note_image_free (save/pak_note_image_free.c) frees the note image. No session calls it.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_ghost.h"

void pp_ghost_entry_images_release(PakEntrySlot *h);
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

PPRet pp_thunk_ghost_entry_images_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_ghost_entry_images_release(ghost_slot_arg(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_ghost_entry_images_release = { "ghost_entry_images_release", 0x800CBE8Cu, "i", 'v', 32, pp_thunk_ghost_entry_images_release, 'g' };
