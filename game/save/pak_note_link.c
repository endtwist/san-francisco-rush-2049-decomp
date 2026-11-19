/*
 * pak_note_link — links an opened note handle onto its port's note list.
 *
 * Inserts node (arg1) into the list at 0x80144D60 + port * 16, where the
 * port is byte +16 of the node's object, before the list's current head
 * (+8). arg0 is not used.
 *
 * ROM: 0x800A2D0C (56 bytes)
 * Native: the note handle is a PakNoteHandle (heap_types.spec); the list insertion is the callee list_insert_before, which still takes N64 addresses (nat_map_n64) until it is converted. A port outside the four is a fault (NAT_AT).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void pp_pak_note_link(s32 arg0, PakNoteHandle *arg1);

/* Links the note handle onto the list of the port its note belongs to, before the list's current head. The list insertion is the callee
 * (list_insert_before), which still takes N64 addresses (nat_map_n64) until it is converted. arg0 is not used. */
void pp_pak_note_link(s32 arg0, PakNoteHandle *arg1)
{
    pak_note_lists_t *list = &NAT_AT(pak_note_lists, arg1->note->port);

    (void)arg0;
    list_insert_before(nat_map_n64(list), nat_map_n64(arg1), nat_map_n64(list->head));
}

PPRet pp_thunk_pak_note_link(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_pak_note_link((s32)a[0].v.i, (PakNoteHandle *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_pak_note_link = { "pak_note_link", 0x800A2D0Cu, "ii", 'v', 32, pp_thunk_pak_note_link, 'g' };
