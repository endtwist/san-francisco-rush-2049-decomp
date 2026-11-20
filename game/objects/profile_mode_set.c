/*
 * profile_mode_set — sets byte 71 of a pak note record and marks it dirty.
 *
 * Follows arg0 -> +44 -> first word to a record. If arg1 differs from the
 * byte at +71 it stores arg1 there and calls pak_note_mark_dirty on that byte
 * (length 1).
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, link +44) -> ProfileSlot (data) -> ProfileBlock (mode +71); the dirty range is
 * given as the N64 address of the mode byte (nat_map_n64 of the member). A null link is a fault.
 *
 * dc-inline: 0x800A2504, 0x800A1DD4   (pak_note_mark_dirty and its callee pak_dirty_mark are native functions called directly)
 *
 * ROM: 0x800CDA90 (80 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef pak_note_mark_dirty   /* the native function (game/save/pak_note_mark_dirty.c) is called directly */

void pp_profile_mode_set(ProfileRef *arg0, s32 arg1);
void pp_pak_note_mark_dirty(PakNoteHandle *h, u32 addr, u32 size);

void pp_profile_mode_set(ProfileRef *arg0, s32 arg1)
{
    ProfileBlock *p = arg0->slot->next->data;

    if (arg1 != p->mode) {
        p->mode = (u8)arg1;
        pp_pak_note_mark_dirty(arg0->slot->note, nat_map_n64(&p->mode), 1);
    }
}

PPRet pp_thunk_profile_mode_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_mode_set((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_mode_set = { "profile_mode_set", 0x800CDA90u, "ii", 'v', 32, pp_thunk_profile_mode_set, 'g' };
