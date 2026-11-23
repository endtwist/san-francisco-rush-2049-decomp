/*
 * pak_note_image_release — frees a controller-pak note image.
 *
 * arg0 points at an object pointer. When that object's word at +44 is non-zero
 * and the pointer at +8 is set, the note image is freed (pak_note_image_free)
 * and the word at +44 is cleared.
 *
 * ROM: 0x800C7308 (68 bytes)
 * Native: the function takes the object (PakImageObj); the thunk reads the object pointer from the word the registry argument names.
 */
#include "native/types.h"
void pp_pak_note_image_free(PakNoteHandle *h);

void pp_pak_note_image_release(PakImageObj *obj);

void pp_pak_note_image_release(PakImageObj *obj)
{
    if (obj->linked != 0) {
        if (obj->image != NULL) {
            pp_pak_note_image_free(obj->image);
            obj->linked = 0;
        }
    }
}
