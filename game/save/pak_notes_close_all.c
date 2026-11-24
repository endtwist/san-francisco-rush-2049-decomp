/*
 * pak_notes_close_all — closes every open note of a port.
 *
 * For each handle on the port's note list: runs the note's completion callback (ghost_entries_drop) with the handle when one is set,
 * frees the image under the heap lock, removes the handle from the list and puts it on the free list. The next handle is read before
 * the callback runs. A port outside the four lists is a fault.
 *
 * ROM: 0x800A3640 (204 bytes)
 */
#include "native/nat_list.h"
#include "native/nat_bounds.h"
void pak_note_image_drop(PakNote *note);   /* save/pak_note_image_free.c */

extern void pp_ghost_entries_drop(u32 identifier);   /* save/ghost_entries_drop.c: the only target of PakNote.func (nat_dispatch.h NAT_PAK_NOTE_TARGETS) */

void pp_pak_notes_close_all(s32 index);

NAT_LIST_CHECK(pak_note_lists_t, head, tail);
NAT_LIST_CHECK(pak_note_free_list_t, head, tail);

void pp_pak_notes_close_all(s32 index)
{
    PakNoteHandle *handle = NAT_AT(pak_note_lists, index).head;

    while (handle != NULL) {
        PakNote *object = handle->note;
        PakNoteHandle *next = object->next;

        if (object->func != 0) {
            pp_ghost_entries_drop(nat_map_n64(handle));
        }
        pak_note_image_drop(object);
        pp_list_remove((NatList *)&NAT_AT(pak_note_lists, handle->note->port), handle);
        pp_list_insert_before((NatList *)&pak_note_free_list, handle, pak_note_free_list.head);
        handle = next;
    }
}
