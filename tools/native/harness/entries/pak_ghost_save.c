/*
 * pak_ghost_save -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The case keeps the head of the pending ghost list as a plain word of the image: the first slot is made an object (the entries' handles are heap objects); the slot argument is the record at its address.
 * (The registry thunk the production file carried until the bridges of game/save went; it is harness code.)
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "nat_buf.h"

s32 pak_ghost_save(s32 port, default_car_t *profile, PakEntrySlot *slot, s32 discard);

static PPRet dc_thunk_pak_ghost_save(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    /* the harness state keeps the list head as a plain word of the image: make the chain objects (the entries' data handles are heap objects) */
    u32 first_b = nat_peek_u32(0x80152028u);

    if (first_b)
        ghost_refs_b.first = (PakEntrySlot *)nat_obj_at(NAT_SID_PakEntrySlot, first_b);
    r.i = (u32)pak_ghost_save((s32)a[0].v.i, (default_car_t *)nat_ptr(a[1].v.i), (PakEntrySlot *)nat_obj_at(NAT_SID_PakEntrySlot, a[2].v.i), (s32)a[3].v.i);
    return r;
}
const PPPortInfo dc_info_pak_ghost_save = { "pak_ghost_save", 0x800CC040u, "iiii", 'i', 32, dc_thunk_pak_ghost_save, 'g' };
