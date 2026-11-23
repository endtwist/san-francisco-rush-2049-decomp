/*
 * pak_note_link — links an opened note handle onto its port's note list.
 *
 * Inserts the handle `arg1` into the note list of the port its note belongs to, before the list's current head. `arg0` is not used.
 * A port outside the four is a fault.
 *
 * ROM: 0x800A2D0C (56 bytes)
 */
#include "native/nat_bounds.h"
#include "native/nat_list.h"

void pp_pak_note_link(s32 arg0, PakNoteHandle *arg1);

NAT_LIST_CHECK(pak_note_lists_t, head, tail);

void pp_pak_note_link(s32 arg0, PakNoteHandle *arg1)
{
    pak_note_lists_t *list = &NAT_AT(pak_note_lists, arg1->note->port);

    (void)arg0;
    pp_list_insert_before((NatList *)list, arg1, list->head);
}
