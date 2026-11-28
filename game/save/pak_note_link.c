/*
 * pak_note_link — links an opened note handle onto its port's note list.
 *
 * Inserts the handle `arg1` into the note list of the port its note belongs to, before the list's current head. `arg0` is not used.
 * A port outside the four is a fault.
 *
 * ROM: 0x800A2D0C (56 bytes)
 */
#include "native/array_bounds.h"
#include "native/list.h"

void pp_pak_note_link(s32 arg0, PakNoteHandle *arg1);

HOST_LIST_CHECK(pak_note_lists_t, head, tail);

void pp_pak_note_link(s32 arg0, PakNoteHandle *arg1)
{
    pak_note_lists_t *list = &ARRAY_AT(pak_note_lists, arg1->note->port);

    (void)arg0;
    pp_list_insert_before((HostList *)list, arg1, list->head);
}
