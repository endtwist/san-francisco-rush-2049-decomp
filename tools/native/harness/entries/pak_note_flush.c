/*
 * pak_note_flush -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The handle argument is a pak note handle: the record at that address (nat_obj_at), NULL for 0.
 * (The registry thunk the production file carried until the bridges of game/save went; it is harness code.)
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "nat_buf.h"

s32 pak_note_flush(PakNoteHandle *h, s32 mode);

static PPRet dc_thunk_pak_note_flush(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pak_note_flush(a[0].v.i ? (PakNoteHandle *)nat_obj_at(NAT_SID_PakNoteHandle, a[0].v.i) : NULL, (s32)a[1].v.i);
    return r;
}
const PPPortInfo dc_info_pak_note_flush = { "pak_note_flush", 0x800A1F18u, "ii", 'i', 32, dc_thunk_pak_note_flush, 'g' };
