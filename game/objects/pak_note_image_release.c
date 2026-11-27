/*
 * pak_note_image_release — frees a controller-pak note image.
 *
 * The argument is a profile reference; its slot's data block (ProfileSlot.next, +0x2C) marks the image as loaded: when it is set and the slot has a note
 * (+8), the note image is freed (pak_note_image_free) and the data block cleared. (The native function took the slot as a PakImageObj, whose native
 * members are not the slot's: image read ProfileSlot.link and linked the low half of .left; the callers passed a reference or a slot.)
 *
 * ROM: 0x800C7308 (68 bytes)
 */
#include "native/types.h"
void pp_pak_note_image_free(PakNoteHandle *h);

void pp_pak_note_image_release(ProfileRef *ref);

void pp_pak_note_image_release(ProfileRef *ref)
{
    ProfileSlot *slot = ref->slot;

    if (slot->next != NULL) {
        if (slot->note != NULL) {
            pp_pak_note_image_free(slot->note);
            slot->next = NULL;
        }
    }
}
