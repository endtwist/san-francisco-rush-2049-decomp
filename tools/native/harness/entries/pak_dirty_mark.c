/*
 * pak_dirty_mark -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The handle argument is a pak note handle: the record at that address (nat_obj_at). The range argument is an address in the note image: the
 * game function takes its offset from the image's payload.
 * (The registry thunk the production file carried until the bridges of game/save went; it is harness code.)
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "nat_buf.h"

void pak_dirty_mark(PakNoteHandle *h, u32 off, u32 len, s32 set);

static PPRet dc_thunk_pak_dirty_mark(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    PakNoteHandle *h = (PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, a[0].v.i);

    pak_dirty_mark(h, a[1].v.i - nat_map_n64(h->note->image_handle->payload), a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo dc_info_pak_dirty_mark = { "pak_dirty_mark", 0x800A1DD4u, "iiii", 'v', 32, dc_thunk_pak_dirty_mark, 'g' };
