/*
 * profile_load_or_init — loads a profile from its pak note or makes a new one.
 *
 * Takes a profile handle. When the handle's slot has a pak note the profile is loaded from it, and on success the note is released
 * with pak_note_delete. When there is no note a fresh profile is built with profile_init.
 *
 * dc-inline: 0x800B466C
 * ROM: 0x800CD058 (156 bytes)
 */
#include "native/types.h"
void pak_note_delete(PakNoteHandle *node);

void pp_profile_init(ProfileRef *h);
s32 pp_profile_load(ProfileRef *h);
void pp_profile_load_or_init(ProfileRef *h);

void pp_profile_load_or_init(ProfileRef *h)
{
    ProfileSlot *slot = h->slot;

    if (slot->note != NULL) {
        if (pp_profile_load(h)) {
            pak_note_delete(slot->note);
        }
    } else {
        pp_profile_init(h);
    }
}
