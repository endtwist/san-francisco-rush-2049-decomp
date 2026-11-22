/*
 * profile_progress_erase — erases a profile's saved data and writes it to the pak.
 *
 * Loads the profile (profile_load; returns 0 if that fails), clears six regions of its record (140, 1292, 1548, 1644, 1668 and 1780 bytes in, of 1152, 256, 96, 24, 112 and 76 bytes), marking
 * each as changed for the pak note, then flushes the note. Returns 0 if the flush fails, otherwise raises the audio priority of the handle, flushes the pak port and returns 1.
 *
 * Native: the handle is a ProfileRef -> ProfileSlot (note handle +8, link +44) -> ProfileSlot (data) -> ProfileBlock; the six cleared regions are
 * bytes of the block that no member covers (the block's N64 address + offset, memset through the registry as before), the dirty ranges go to
 * the native pak_note_mark_dirty directly. profile_load and pak_note_flush_locked are direct calls; pak_note_image_release (it takes a view of the profile slot) and the byte clears
 * of the block stay registry calls with the N64 addresses.
 *
 * dc-inline: 0x800A2504, 0x800A1DD4
 *
 * ROM: 0x800CD544 (412 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_records_remove_owner(s32 handle);
s32 pp_pak_port_flush(s32 index, s32 mode);
#undef pak_note_mark_dirty   /* the native function (game/save/pak_note_mark_dirty.c) is called directly */
#undef pak_note_flush_locked
s32 pp_profile_load(ProfileRef *h);
s32 pak_note_flush_locked(PakNoteHandle *h, s32 mode);

s32 pp_profile_progress_erase(ProfileRef *arg0);
void pp_pak_note_mark_dirty(PakNoteHandle *h, u32 addr, u32 size);

s32 pp_profile_progress_erase(ProfileRef *arg0)
{
    static const struct { u32 off, len; } region[6] = {
        { 140, 1152 }, { 1292, 256 }, { 1548, 96 }, { 1644, 24 }, { 1668, 112 }, { 1780, 76 }
    };
    ProfileSlot *obj;
    u32 block;
    int i;

    if (pp_profile_load(arg0) == 0) {
        return 0;
    }
    obj = arg0->slot;
    block = nat_map_n64(obj->next->data);
    for (i = 0; i < 6; i++) {
        rom_memset(block + region[i].off, 0, region[i].len);
        pp_pak_note_mark_dirty(obj->note, block + region[i].off, region[i].len);
    }
    if ((s8)pak_note_flush_locked(obj->note, 0) == 0) {
        pak_note_image_release(nat_map_n64(arg0));
        return 0;
    }
    pp_records_remove_owner((s32)nat_map_n64(arg0));
    pp_pak_port_flush((s32)obj->note->note->port, 1);
    return 1;
}

PPRet pp_thunk_profile_progress_erase(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_profile_progress_erase((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i));
    return r;
}
const PPPortInfo pp_info_profile_progress_erase = { "profile_progress_erase", 0x800CD544u, "i", 'i', 32, pp_thunk_profile_progress_erase, 'g' };
