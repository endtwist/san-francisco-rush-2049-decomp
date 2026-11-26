/*
 * pak_dirty_next -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The handle argument is a pak note handle (nat_obj_at); the three outputs are words of the caller (nat_ptr: a cell of its frame or a member).
 * (The registry thunk the production file carried until the bridges of game/save went; it is harness code.)
 */
#include "native/nat_thunk.h"
#include "native/nat_buf.h"

s32 pak_dirty_next(PakNoteHandle *h, u32 *len, u32 *off, u32 *ptr);

static PPRet dc_thunk_pak_dirty_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pak_dirty_next((PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, a[0].v.i), (u32 *)nat_ptr(a[1].v.i),
                              (u32 *)nat_ptr(a[2].v.i), (u32 *)nat_ptr(a[3].v.i));
    return r;
}
const PPPortInfo dc_info_pak_dirty_next = { "pak_dirty_next", 0x800A1C6Cu, "iiii", 'i', 32, dc_thunk_pak_dirty_next, 'g' };
