/*
 * profile_mode_set — sets the mode byte of a pak note record and marks it dirty.
 *
 * Follows the profile handle to its note record. If arg1 differs from the record's mode byte it stores arg1 there and calls pak_note_mark_dirty on
 * that byte (length 1).
 *
 * A null link is a fault.
 *
 *
 * ROM: 0x800CDA90 (80 bytes)
 */
#include "native/types.h"

void pp_profile_mode_set(ProfileRef *arg0, s32 arg1);
void pp_pak_note_mark_dirty(PakNoteHandle *h, const void *range, u32 size);

void pp_profile_mode_set(ProfileRef *arg0, s32 arg1)
{
    ProfileBlock *p = arg0->slot->next->data;

    if (arg1 != p->mode) {
        p->mode = (u8)arg1;
        pp_pak_note_mark_dirty(arg0->slot->note, &p->mode, 1);
    }
}
