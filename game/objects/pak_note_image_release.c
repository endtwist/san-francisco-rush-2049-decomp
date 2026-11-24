/*
 * pak_note_image_release — frees a controller-pak note image.
 *
 * When the object is linked and its image pointer is set, the note image is freed (pak_note_image_free) and the link is cleared.
 *
 * ROM: 0x800C7308 (68 bytes)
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
