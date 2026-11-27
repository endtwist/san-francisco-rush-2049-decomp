/*
 * pp_ghost_ref_replace -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The case keeps the list heads as plain words of the image: the first entry of each list is made an object so the head points at it.
 * (The registry thunk the production file carried until the bridges of game/save went; it is harness code.)
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "nat_buf.h"

void pp_ghost_ref_replace(PakNoteHandle *from, PakNoteHandle *to);

static PPRet dc_thunk_pp_ghost_ref_replace(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the harness state keeps the list heads as plain words of the image: make the first entry of each list an object so the head points at it */
    u32 first_a = nat_peek_u32(0x8012E6E0u);
    u32 first_b = nat_peek_u32(0x80152028u);

    if (first_a) {
        ghost_refs_a.first = (ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, first_a);
    }
    if (first_b) {
        ghost_refs_b.first = (PakEntrySlot *)nat_obj_at(NAT_SID_PakEntrySlot, first_b);
    }
    /* the notes by the N64 address the case passes (the lists compare the note handles) */
    pp_ghost_ref_replace((PakNoteHandle *)nat_map_host((u32)a[0].v.i), (PakNoteHandle *)nat_map_host((u32)a[1].v.i));
    return r;
}
const PPPortInfo dc_info_pp_ghost_ref_replace = { "ghost_ref_replace", 0x800949D4u, "ii", 'v', 32, dc_thunk_pp_ghost_ref_replace, 'g' };
