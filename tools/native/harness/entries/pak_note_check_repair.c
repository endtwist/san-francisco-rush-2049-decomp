/*
 * pak_note_check_repair -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The handle argument is a heap object: its pointer members make the slot, the data handle and the block (nat_obj_at).
 * (The registry thunk the production file carried until the bridges of game/save went; it is harness code.)
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "nat_buf.h"

s32 pak_note_check_repair(ProfileRef *handle, s32 repair);

static PPRet dc_thunk_pak_note_check_repair(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    ProfileRef *handle = (ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i);   /* a heap object: its pointer members make the slot, the data handle and the block */

    r.i = (u32)pak_note_check_repair(handle, (s32)a[1].v.i);
    return r;
}
const PPPortInfo dc_info_pak_note_check_repair = { "pak_note_check_repair", 0x800C7818u, "ii", 'i', 32, dc_thunk_pak_note_check_repair, 'g' };
