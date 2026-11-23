/*
 * pak_note_image_free — frees a note's in-RAM image.
 *
 * h -> slot s. When the image pointer (s+72) is set, frees it under the
 * 0x80152770 lock, clears the pointer and clears byte +134 of the file's
 * entry in the port record (the flag pak_note_load sets for a partial
 * read). The free is heap_free (game/memory/heap_free.c).
 *
 * ROM: 0x800A25C0 (176 bytes)  pak_note_image_free
 * Native: the handle is a PakNoteHandle, the slot a PakNote (its word +72 is the image: the N64 address of a heap payload, kept as the member
 * `enabled` of the model), the entry flag paks[port].file_busy[file]. A port outside the four records or a file outside the 16 entries is a
 * fault (NAT_AT). The free of the image under the heap lock is pak_note_image_drop, the one routine the note delete, the close of a port's
 * notes and the failed read of a note share.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bounds.h"

void pp_pak_note_image_free(PakNoteHandle *h);
void pak_note_image_drop(PakNote *note);
void heap_free(void *payload, s32 tag);   /* memory/heap_free.c */

/* frees the heap block of a note's image under the heap lock and clears the member that names it (a note without an image is left as it is) */
void pak_note_image_drop(PakNote *note)
{
    if (note->enabled != 0) {
        nat_heap_lock_take();
        heap_free(nat_map_host((u32)note->enabled), 0);
        nat_heap_lock_give();
        note->enabled = 0;
    }
}

void pp_pak_note_image_free(PakNoteHandle *h)
{
    PakNote *s = h->note;

    if (s->enabled != 0) {
        pak_note_image_drop(s);
        NAT_AT(NAT_AT(paks, s->port).file_busy, s->file) = 0;
    }
}

PPRet pp_thunk_pak_note_image_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_pak_note_image_free((PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_pak_note_image_free = { "pak_note_image_free", 0x800A25C0u, "i", 'v', 32, pp_thunk_pak_note_image_free, 'g' };
