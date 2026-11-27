/*
 * pak_note_image_free — frees a note's in-RAM image.
 *
 * When the note has an image, frees it under the heap lock (pak_note_image_drop, shared with the note delete, the close of a port's
 * notes and the failed read of a note), clears the note's image handle and the file entry's busy flag (the flag pak_note_load sets
 * for a partial read). A port outside the four records or a file outside the 16 entries is a fault.
 *
 * ROM: 0x800A25C0 (176 bytes)  pak_note_image_free
 */
#include "native/nat_host.h"
#include "native/nat_bounds.h"

void pp_pak_note_image_free(PakNoteHandle *h);
void pak_note_image_drop(PakNote *note);
void heap_free(void *payload, s32 tag);   /* memory/heap_free.c */

/* frees the heap block of a note's image under the heap lock and clears the handle that names it (a note without an image is left as it is) */
void pak_note_image_drop(PakNote *note)
{
    if (note->image_handle != NULL) {
        nat_heap_lock_take();
        heap_free(note->image_handle, 0);
        nat_heap_lock_give();
        note->image_handle = NULL;
    }
}

void pp_pak_note_image_free(PakNoteHandle *h)
{
    PakNote *s = h->note;

    if (s->image_handle != NULL) {
        pak_note_image_drop(s);
        NAT_AT(NAT_AT(paks, s->port).file_busy, s->file) = 0;
    }
}
