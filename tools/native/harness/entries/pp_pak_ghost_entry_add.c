/*
 * pp_pak_ghost_entry_add -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The case keeps the head of the ghost profile list as a plain word of the image: it is read again as the cell it names (the cells and the records are roots).
 * (The registry thunk the production file carried until the bridges of game/save went; it is harness code.)
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "nat_buf.h"

ProfileRef *pp_pak_ghost_entry_add(PakNoteHandle *entry);

static PPRet dc_thunk_pp_pak_ghost_entry_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the harness state keeps the list head as a plain word of the image: make it the cell it names (the cells and the records are roots) */
    ghost_refs_a.first = (ProfileRef *)nat_map_host(nat_peek_u32(0x8012E6E0u));
    r.i = nat_map_n64(pp_pak_ghost_entry_add((PakNoteHandle *)nat_ptr(a[0].v.i)));
    return r;
}
const PPPortInfo dc_info_pp_pak_ghost_entry_add = { "pak_ghost_entry_add", 0x800C7EC8u, "i", 'i', 32, dc_thunk_pp_pak_ghost_entry_add, 'g' };
