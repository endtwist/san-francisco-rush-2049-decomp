/*
 * profile_progress_erase — erases a profile's saved progress and writes it to the pak.
 *
 * Loads the profile (profile_load; returns 0 if that fails) and clears six byte ranges of its data block that no member covers (listed in `region`),
 * marking each as changed for the pak note, then flushes the note. If the flush fails the note image is released and the result is 0. Otherwise the
 * profile's entries are removed from the score lists, the pak port is flushed and the result is 1.
 *
 * ROM: 0x800CD544 (412 bytes)
 */
#include "native/types.h"
#include "native/nat_profile_blk.h"
void pp_pak_note_image_release(PakImageObj *obj);   /* objects/pak_note_image_release.c */
void pp_records_remove_owner(const void *owner);
s32 pp_pak_port_flush(s32 index, s32 mode);
s32 pp_profile_load(ProfileRef *h);
s32 pak_note_flush_locked(PakNoteHandle *h, s32 mode);

void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);   /* save/pak_note_mark_dirty.c */

s32 pp_profile_progress_erase(ProfileRef *arg0)
{
    static const struct { u32 off, len; } region[6] = {
        { 140, 1152 }, { 1292, 256 }, { 1548, 96 }, { 1644, 24 }, { 1668, 112 }, { 1780, 76 }
    };
    ProfileSlot *obj;
    ProfileBlock *block;
    int i;

    if (pp_profile_load(arg0) == 0) {
        return 0;
    }
    obj = arg0->slot;
    block = obj->next->data;
    for (i = 0; i < 6; i++) {
        u8 *bytes = pb_at(block, region[i].off, region[i].len);

        memset(bytes, 0, region[i].len);
        pp_pak_note_mark_dirty(obj->note, bytes, region[i].len);
    }
    if ((s8)pak_note_flush_locked(obj->note, 0) == 0) {
        pp_pak_note_image_release((PakImageObj *)arg0->slot);
        return 0;
    }
    pp_records_remove_owner(arg0);
    pp_pak_port_flush((s32)obj->note->note->port, 1);
    return 1;
}
