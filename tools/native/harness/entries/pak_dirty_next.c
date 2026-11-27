/*
 * pak_dirty_next -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The handle argument is a pak note handle (nat_obj_at); the three outputs are words of the caller (nat_ptr: a cell of its frame or a member). The
 * game function gives the run's offset; the original's third output, the run's address in the image, is the offset plus the image payload's
 * address, written when the offset is (a run start: offsets are multiples of 32, so the start value below is never one).
 * (The registry thunk the production file carried until the bridges of game/save went; it is harness code.)
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "nat_buf.h"

s32 pak_dirty_next(PakNoteHandle *h, u32 *len, u32 *off);

static PPRet dc_thunk_pak_dirty_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    PakNoteHandle *h = (PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, a[0].v.i);
    u32 *len = (u32 *)nat_ptr(a[1].v.i);
    u32 *off_cell = (u32 *)nat_ptr(a[2].v.i);
    u32 *ptr_cell = (u32 *)nat_ptr(a[3].v.i);
    u32 off = 1u;

    r.i = (u32)pak_dirty_next(h, len, &off);
    if (off != 1u) {
        *off_cell = off;
        *ptr_cell = off + nat_map_n64(h->note->image_handle->payload);
    }
    return r;
}
const PPPortInfo dc_info_pak_dirty_next = { "pak_dirty_next", 0x800A1C6Cu, "iiii", 'i', 32, dc_thunk_pak_dirty_next, 'g' };
